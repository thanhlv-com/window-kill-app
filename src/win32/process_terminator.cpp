#include "win32/process_terminator.hpp"

#include <windows.h>
#include <dwmapi.h>
#include <shobjidl.h>
#include <tlhelp32.h>

#include <atomic>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "core/process_selector.hpp"
#include "core/protected_processes.hpp"
#include "win32/raii_handles.hpp"

namespace win32 {

namespace {

std::atomic<bool> gSweepInProgress{false};

struct SweepGuard {
    bool acquired = false;
    SweepGuard() noexcept {
        bool expected = false;
        acquired = gSweepInProgress.compare_exchange_strong(expected, true);
    }
    ~SweepGuard() noexcept {
        if (acquired) {
            gSweepInProgress.store(false);
        }
    }
};

struct WindowCloakStatus {
    bool isCloaked = false;
    bool isOnOtherVirtualDesktop = false;
};

std::vector<core::ProcessDescriptor> snapshotProcesses() {
    std::vector<core::ProcessDescriptor> result;
    UniqueHandle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
    if (!snapshot.valid()) {
        return result;
    }

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(PROCESSENTRY32W);

    if (Process32FirstW(snapshot.get(), &entry) == FALSE) {
        return result;
    }

    do {
        DWORD sessionId = 0;
        ProcessIdToSessionId(entry.th32ProcessID, &sessionId);

        core::ProcessDescriptor desc{};
        desc.pid = entry.th32ProcessID;
        desc.parentPid = entry.th32ParentProcessID;
        desc.sessionId = sessionId;
        desc.imageName = entry.szExeFile;
        result.push_back(std::move(desc));
    } while (Process32NextW(snapshot.get(), &entry) != FALSE);

    return result;
}

WindowCloakStatus inspectWindowCloakStatus(
    HWND hwnd,
    IVirtualDesktopManager* vdm,
    bool isUwpFrameOrCoreWindow) noexcept {
    DWORD cloaked = 0;
    const HRESULT hr = DwmGetWindowAttribute(
        hwnd,
        DWMWA_CLOAKED,
        &cloaked,
        sizeof(cloaked));
    if (FAILED(hr) || cloaked == 0) {
        return {false, false};
    }

    // Only pure shell cloaking (DWM_CLOAKED_SHELL) can represent an open window on another Virtual Desktop.
    if (cloaked != DWM_CLOAKED_SHELL) {
        return {true, false};
    }

    if (vdm != nullptr) {
        BOOL onCurrentDesktop = TRUE;
        if (SUCCEEDED(vdm->IsWindowOnCurrentVirtualDesktop(hwnd, &onCurrentDesktop))) {
            if (onCurrentDesktop != FALSE) {
                // Cloaked by shell on the current desktop (e.g., suspended UWP host or hidden shell UI).
                return {true, false};
            }

            GUID desktopId = GUID_NULL;
            if (SUCCEEDED(vdm->GetWindowDesktopId(hwnd, &desktopId)) &&
                IsEqualGUID(desktopId, GUID_NULL) == FALSE) {
                return {true, true};
            }
            return {true, false};
        }
    }

    // Fallback when IVirtualDesktopManager is unavailable (e.g., cross-account OTS elevation):
    // classic Win32 windows receive pure DWM_CLOAKED_SHELL solely when hosted on another Virtual Desktop.
    if (!isUwpFrameOrCoreWindow) {
        return {true, true};
    }

    return {true, false};
}

struct ChildPidCollector {
    uint32_t framePid = 0;
    std::unordered_set<uint32_t> uniquePids;
    std::vector<uint32_t> pids;
};

BOOL CALLBACK collectChildPidsProc(HWND childHwnd, LPARAM lParam) {
    auto* collector = reinterpret_cast<ChildPidCollector*>(lParam);
    DWORD childPid = 0;
    GetWindowThreadProcessId(childHwnd, &childPid);
    if (childPid != 0 &&
        childPid != collector->framePid &&
        collector->uniquePids.insert(childPid).second) {
        collector->pids.push_back(childPid);
    }
    return TRUE;
}

struct WindowEnumContext {
    const std::unordered_map<uint32_t, std::wstring>* imageByPid = nullptr;
    IVirtualDesktopManager* virtualDesktopManager = nullptr;
    std::vector<core::WindowDescriptor> windows;
};

BOOL CALLBACK enumTopLevelWindowsProc(HWND hwnd, LPARAM lParam) {
    auto* ctx = reinterpret_cast<WindowEnumContext*>(lParam);

    const bool visible = IsWindowVisible(hwnd) != FALSE;
    if (!visible) {
        return TRUE;
    }

    DWORD ownerPid = 0;
    GetWindowThreadProcessId(hwnd, &ownerPid);
    if (ownerPid == 0) {
        return TRUE;
    }

    wchar_t classBuf[256] = {};
    const int classLen = GetClassNameW(
        hwnd,
        classBuf,
        static_cast<int>(sizeof(classBuf) / sizeof(wchar_t)));
    const std::wstring className =
        classLen > 0 ? std::wstring(classBuf, static_cast<size_t>(classLen)) : std::wstring{};

    bool isUwpHost = false;
    if (ctx->imageByPid != nullptr) {
        const auto it = ctx->imageByPid->find(ownerPid);
        if (it != ctx->imageByPid->end() && core::isUwpFrameHostProcess(it->second)) {
            isUwpHost = true;
        }
    }

    const bool isCoreWindow =
        core::toLowerAscii(className) == L"windows.ui.core.corewindow";
    const WindowCloakStatus cloakStatus = inspectWindowCloakStatus(
        hwnd,
        ctx->virtualDesktopManager,
        isUwpHost || isCoreWindow);

    const LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);

    core::WindowDescriptor desc{};
    desc.handleId = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(hwnd));
    desc.ownerPid = ownerPid;
    desc.className = className;
    desc.isVisible = visible;
    desc.isCloaked = cloakStatus.isCloaked;
    desc.isToolWindow = (exStyle & WS_EX_TOOLWINDOW) != 0;
    desc.isAppWindow = (exStyle & WS_EX_APPWINDOW) != 0;
    desc.hasOwnerWindow = GetWindow(hwnd, GW_OWNER) != nullptr;
    desc.isOnOtherVirtualDesktop = cloakStatus.isOnOtherVirtualDesktop;

    if (isUwpHost && (!desc.isCloaked || desc.isOnOtherVirtualDesktop)) {
        ChildPidCollector collector{};
        collector.framePid = ownerPid;
        EnumChildWindows(hwnd, &collectChildPidsProc, reinterpret_cast<LPARAM>(&collector));
        desc.hostedChildPids = std::move(collector.pids);
    }

    ctx->windows.push_back(std::move(desc));
    return TRUE;
}

}  // namespace

void forceTerminateOpenApps() noexcept {
    SweepGuard guard;
    if (!guard.acquired) {
        return;
    }

    try {
        const DWORD currentPid = GetCurrentProcessId();
        DWORD currentSessionId = 0;
        if (ProcessIdToSessionId(currentPid, &currentSessionId) == FALSE) {
            return;
        }

        const std::vector<core::ProcessDescriptor> processes = snapshotProcesses();
        if (processes.empty()) {
            return;
        }

        std::unordered_map<uint32_t, std::wstring> imageByPid;
        imageByPid.reserve(processes.size());
        for (const auto& proc : processes) {
            imageByPid[proc.pid] = proc.imageName;
        }

        ComPtr<IVirtualDesktopManager> vdm;
        CoCreateInstance(
            CLSID_VirtualDesktopManager,
            nullptr,
            CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(vdm.put()));

        WindowEnumContext enumCtx{};
        enumCtx.imageByPid = &imageByPid;
        enumCtx.virtualDesktopManager = vdm.get();
        EnumWindows(&enumTopLevelWindowsProc, reinterpret_cast<LPARAM>(&enumCtx));

        const core::KillPlan plan = core::buildKillPlan(
            enumCtx.windows,
            processes,
            currentPid,
            currentSessionId);

        // Close File Explorer folder windows without terminating explorer.exe (Desktop/Taskbar).
        for (uint64_t rawHandle : plan.explorerWindowsToClose) {
            HWND hwnd = reinterpret_cast<HWND>(static_cast<uintptr_t>(rawHandle));
            if (IsWindow(hwnd) != FALSE) {
                PostMessageW(hwnd, WM_CLOSE, 0, 0);
            }
        }

        // Force-terminate every targeted application process directly (bypasses dialogs & hung UI).
        for (uint32_t pid : plan.pidsToTerminate) {
            UniqueHandle procHandle(OpenProcess(PROCESS_TERMINATE, FALSE, pid));
            if (procHandle.valid()) {
                TerminateProcess(procHandle.get(), 1);
            }
        }
    } catch (...) {
        // Silent operation: never display error UI or crash the background utility.
    }
}

}  // namespace win32
