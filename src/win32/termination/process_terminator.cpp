#include "win32/termination/process_terminator.hpp"

#include <windows.h>
#include <shobjidl.h>
#include <tlhelp32.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "core/process_selector.hpp"
#include "win32/system/raii_handles.hpp"
#include "win32/termination/tray_refresh.hpp"
#include "win32/termination/window_enumerator.hpp"

namespace win32 {

namespace {

constexpr DWORD kIdleProcessId = 0;
constexpr DWORD kSystemProcessId = 4;
constexpr size_t kInitialPathBufferLength = 512;
constexpr int kMaxPathQueryAttempts = 3;
constexpr DWORD kGhostIconSweepDelayMs = 120;
constexpr UINT kForcedExitCode = 1;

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

std::wstring queryProcessExecutablePath(DWORD pid) {
    if (pid == kIdleProcessId || pid == kSystemProcessId) {
        return {};
    }

    UniqueHandle processHandle(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid));
    if (!processHandle.valid()) {
        return {};
    }

    std::wstring buffer(kInitialPathBufferLength, L'\0');

    for (int attempt = 0; attempt < kMaxPathQueryAttempts; ++attempt) {
        DWORD bufferSize = static_cast<DWORD>(buffer.size());
        if (QueryFullProcessImageNameW(processHandle.get(), 0, buffer.data(), &bufferSize) != FALSE) {
            buffer.resize(bufferSize);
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

        core::ProcessDescriptor descriptor{};
        descriptor.pid = entry.th32ProcessID;
        descriptor.parentPid = entry.th32ParentProcessID;
        descriptor.sessionId = sessionId;
        descriptor.imageName = entry.szExeFile;
        descriptor.executablePath = queryProcessExecutablePath(entry.th32ProcessID);
        result.push_back(std::move(descriptor));
    } while (Process32NextW(snapshot.get(), &entry) != FALSE);

    return result;
}

std::unordered_map<uint32_t, std::wstring> buildImageByPidMap(
    const std::vector<core::ProcessDescriptor>& processes) {
    std::unordered_map<uint32_t, std::wstring> imageByPid;
    imageByPid.reserve(processes.size());

    for (const auto& process : processes) {
        imageByPid[process.pid] = process.imageName;
    }

    return imageByPid;
}

void closeExplorerWindows(const std::vector<uint64_t>& handles) noexcept {
    for (uint64_t rawHandle : handles) {
        HWND windowHandle = reinterpret_cast<HWND>(static_cast<uintptr_t>(rawHandle));
        if (IsWindow(windowHandle) != FALSE) {
            PostMessageW(windowHandle, WM_CLOSE, 0, 0);
        }
    }
}

void terminateTargetProcesses(const std::vector<uint32_t>& pids) noexcept {
    for (uint32_t pid : pids) {
        UniqueHandle processHandle(OpenProcess(PROCESS_TERMINATE, FALSE, pid));
        if (processHandle.valid()) {
            TerminateProcess(processHandle.get(), kForcedExitCode);
        }
    }
}

std::vector<core::WindowDescriptor> collectAllSessionWindows(
    const std::unordered_map<uint32_t, std::wstring>& imageByPid,
    bool includeTrayAndHidden) {
    ComPtr<IVirtualDesktopManager> virtualDesktopManager;
    CoCreateInstance(
        CLSID_VirtualDesktopManager,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(virtualDesktopManager.put()));

    std::vector<core::WindowDescriptor> windows = collectTopLevelWindows(
        imageByPid,
        virtualDesktopManager.get(),
        includeTrayAndHidden);

    if (includeTrayAndHidden) {
        std::vector<core::WindowDescriptor> messageWindows = enumerateMessageOnlyWindows();
        windows.insert(
            windows.end(),
            std::make_move_iterator(messageWindows.begin()),
            std::make_move_iterator(messageWindows.end()));
    }

    return windows;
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

        const std::vector<core::ProcessDescriptor> processes = snapshotProcesses();
        if (processes.empty()) {
            return;
        }

        const bool includeTrayAndHidden = (scope == core::TerminationScope::OpenAndSystemTray);
        const std::unordered_map<uint32_t, std::wstring> imageByPid = buildImageByPidMap(processes);
        const std::vector<core::WindowDescriptor> windows =
            collectAllSessionWindows(imageByPid, includeTrayAndHidden);

        const core::KillPlanRequest request{
            &windows,
            &processes,
            currentPid,
            currentSessionId,
            scope
        };
        const core::KillPlan plan = core::buildKillPlan(request);

        closeExplorerWindows(plan.explorerWindowsToClose);
        terminateTargetProcesses(plan.pidsToTerminate);

        if (includeTrayAndHidden && !plan.pidsToTerminate.empty()) {
            // Allow asynchronous kernel process/HWND teardown before sweeping stale tray icons.
            Sleep(kGhostIconSweepDelayMs);
            refreshNotificationAreaGhostIcons();
        }
    } catch (...) {
        // Constitution III: Stealth utility must never display error UI or crash.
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
