#include "win32/process_terminator.hpp"

#include <windows.h>
#include <dwmapi.h>
#include <shobjidl.h>
#include <tlhelp32.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "core/process_selector.hpp"
#include "core/protected_processes.hpp"
#include "win32/raii_handles.hpp"
#include "win32/tray_refresh.hpp"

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

std::wstring queryProcessExecutablePath(DWORD pid) {
    if (pid == 0 || pid == 4) {
        return {};
    }

    UniqueHandle procHandle(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid));
    if (!procHandle.valid()) {
        return {};
    }

    std::wstring buffer(512, L'\0');
    for (int attempt = 0; attempt < 3; ++attempt) {
        DWORD size = static_cast<DWORD>(buffer.size());
        if (QueryFullProcessImageNameW(procHandle.get(), 0, buffer.data(), &size) != FALSE) {
            buffer.resize(size);
            return buffer;
        }
        if (GetLastError() != ERROR_INSUFFICIENT_BUFFER) {
            break;
        }
        buffer.resize(buffer.size() * 2);
    }
    return {};
}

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
        desc.executablePath = queryProcessExecutablePath(entry.th32ProcessID);
        result.push_back(std::move(desc));
    } while (Process32NextW(snapshot.get(), &entry) != FALSE);

    return result;
}

WindowCloakStatus inspectWindowCloakStatus(
    HWND hwnd,
    IVirtualDesktopManager* vdm,
    bool isUwpFrameOrCoreWindow) noexcept {
    DWORD cloaked = 0;
    const HRESULT hr = DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked));
    if (FAILED(hr) || cloaked == 0) {
        return {false, false};
    }

    if (cloaked != DWM_CLOAKED_SHELL) {
        return {true, false};
    }

    if (vdm != nullptr) {
        BOOL onCurrentDesktop = TRUE;
        if (SUCCEEDED(vdm->IsWindowOnCurrentVirtualDesktop(hwnd, &onCurrentDesktop))) {
            if (onCurrentDesktop != FALSE) {
                return {true, false};
            }
            GUID desktopId = GUID_NULL;
            const bool validDesktop =
                SUCCEEDED(vdm->GetWindowDesktopId(hwnd, &desktopId)) &&
                IsEqualGUID(desktopId, GUID_NULL) == FALSE;
            return {true, validDesktop};
        }
    }
    return {true, !isUwpFrameOrCoreWindow};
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
    bool includeHiddenWindows = false;
    std::vector<core::WindowDescriptor> windows;
};

BOOL CALLBACK enumTopLevelWindowsProc(HWND hwnd, LPARAM lParam) {
    auto* ctx = reinterpret_cast<WindowEnumContext*>(lParam);

    const bool visible = IsWindowVisible(hwnd) != FALSE;
    if (!visible && !ctx->includeHiddenWindows) {
        return TRUE;
    }

    DWORD ownerPid = 0;
    GetWindowThreadProcessId(hwnd, &ownerPid);
    if (ownerPid == 0) {
        return TRUE;
    }

    wchar_t classBuf[256] = {};
    const int classLen = GetClassNameW(hwnd, classBuf, 256);
    const std::wstring className =
        classLen > 0 ? std::wstring(classBuf, static_cast<size_t>(classLen)) : std::wstring{};

    bool isUwpHost = false;
    if (ctx->imageByPid != nullptr) {
        const auto it = ctx->imageByPid->find(ownerPid);
        isUwpHost = (it != ctx->imageByPid->end() && core::isUwpFrameHostProcess(it->second));
    }

    WindowCloakStatus cloakStatus{};
    if (visible) {
        const bool isCoreWindow = core::toLowerAscii(className) == L"windows.ui.core.corewindow";
        cloakStatus = inspectWindowCloakStatus(hwnd, ctx->virtualDesktopManager, isUwpHost || isCoreWindow);
    }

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

    if (visible && isUwpHost && (!desc.isCloaked || desc.isOnOtherVirtualDesktop)) {
        ChildPidCollector collector{};
        collector.framePid = ownerPid;
        EnumChildWindows(hwnd, &collectChildPidsProc, reinterpret_cast<LPARAM>(&collector));
        desc.hostedChildPids = std::move(collector.pids);
    }

    ctx->windows.push_back(std::move(desc));
    return TRUE;
}

void executeTerminationSweep(core::TerminationScope scope) noexcept {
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

        const bool includeTrayAndHidden = (scope == core::TerminationScope::OpenAndSystemTray);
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
        CoCreateInstance(CLSID_VirtualDesktopManager, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(vdm.put()));

        WindowEnumContext enumCtx{&imageByPid, vdm.get(), includeTrayAndHidden, {}};
        EnumWindows(&enumTopLevelWindowsProc, reinterpret_cast<LPARAM>(&enumCtx));

        if (includeTrayAndHidden) {
            auto msgWindows = enumerateMessageOnlyWindows();
            enumCtx.windows.insert(
                enumCtx.windows.end(),
                std::make_move_iterator(msgWindows.begin()),
                std::make_move_iterator(msgWindows.end()));
        }

        const core::KillPlan plan =
            core::buildKillPlan(enumCtx.windows, processes, currentPid, currentSessionId, scope);

        for (uint64_t rawHandle : plan.explorerWindowsToClose) {
            HWND hwnd = reinterpret_cast<HWND>(static_cast<uintptr_t>(rawHandle));
            if (IsWindow(hwnd) != FALSE) {
                PostMessageW(hwnd, WM_CLOSE, 0, 0);
            }
        }

        for (uint32_t pid : plan.pidsToTerminate) {
            UniqueHandle procHandle(OpenProcess(PROCESS_TERMINATE, FALSE, pid));
            if (procHandle.valid()) {
                TerminateProcess(procHandle.get(), 1);
            }
        }

        if (includeTrayAndHidden && !plan.pidsToTerminate.empty()) {
            // Allow asynchronous kernel process/HWND teardown before sweeping stale tray icons.
            Sleep(120);
            refreshNotificationAreaGhostIcons();
        }
    } catch (...) {
        // Silent operation: never display error UI or crash the background utility.
    }
}

}  // namespace

void forceTerminateOpenApps() noexcept {
    executeTerminationSweep(core::TerminationScope::OpenWindowsOnly);
}

void forceTerminateOpenAndTrayApps() noexcept {
    executeTerminationSweep(core::TerminationScope::OpenAndSystemTray);
}

}  // namespace win32
