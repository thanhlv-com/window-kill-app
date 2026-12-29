#include <windows.h>

#include <string>

#include "core/startup_policy.hpp"
#include "win32/elevation.hpp"
#include "win32/hotkey_listener.hpp"
#include "win32/process_terminator.hpp"
#include "win32/raii_handles.hpp"
#include "win32/readme_writer.hpp"
#include "win32/screenshot_capture.hpp"
#include "win32/single_instance.hpp"

namespace {

void configurePerMonitorDpiAwareness() noexcept {
    // 1. Windows 10 1703+ & Windows 11: Per-Monitor V2 DPI Awareness ((HANDLE)-4).
    using SetDpiCtxFn = BOOL(WINAPI*)(HANDLE);
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32 != nullptr) {
        auto fn = reinterpret_cast<SetDpiCtxFn>(
            GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
        if (fn != nullptr) {
            fn(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(-4)));
            return;
        }
    }

    // 2. Windows 8.1 & Windows 10 1507-1607: Per-Monitor V1 DPI Awareness (PROCESS_PER_MONITOR_DPI_AWARE = 2).
    using SetProcessDpiAwarenessFn = HRESULT(WINAPI*)(int);
    HMODULE shcore = LoadLibraryW(L"shcore.dll");
    if (shcore != nullptr) {
        auto fn = reinterpret_cast<SetProcessDpiAwarenessFn>(
            GetProcAddress(shcore, "SetProcessDpiAwareness"));
        bool applied = false;
        if (fn != nullptr) {
            const HRESULT hr = fn(2);
            applied = SUCCEEDED(hr) || hr == E_ACCESSDENIED;
        }
        FreeLibrary(shcore);
        if (applied) {
            return;
        }
    }

    // 3. Last-resort fallback: System DPI Awareness.
    SetProcessDPIAware();
}

}  // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int) {
    // Suppress Windows system error popups (silent operation guarantee FR-009).
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    configurePerMonitorDpiAwareness();

    // Initialize COM on the main STA thread (used by ShellExecuteExW, WIC PNG encoder, IVirtualDesktopManager).
    win32::ComInitializer comInit(COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

    // Evaluate startup policy: single-instance check BEFORE prompting UAC.
    core::StartupContext startupCtx{};
    startupCtx.alreadyRunning = win32::SingleInstance::isAlreadyRunning();
    startupCtx.isElevated = win32::isProcessElevated();
    startupCtx.noElevateFlag = win32::hasNoElevateArg();

    core::StartupDecision decision = core::decideInitialStartup(startupCtx);
    if (decision == core::StartupDecision::ExitSilent) {
        return 0;
    }

    if (decision == core::StartupDecision::RequestElevation) {
        // Capture the interactive user's Desktop BEFORE UAC elevation (supports Over-the-Shoulder UAC).
        const std::wstring interactiveDesktopDir = win32::resolveCurrentUserDesktopDirectory();
        const bool launchedElevated = win32::requestSelfElevation(interactiveDesktopDir);
        decision = core::decideAfterElevationAttempt(launchedElevated);
        if (decision == core::StartupDecision::ExitSilent) {
            return 0;
        }
    }

    // Acquire per-session single-instance ownership; exit silently if another instance won the race.
    win32::SingleInstance singleInstance;
    if (!singleInstance.tryAcquire()) {
        return 0;
    }

    if (decision == core::StartupDecision::RunElevated) {
        win32::enableDebugPrivilege();
    }

    // Silently create or overwrite bilingual readme.txt next to the running .exe.
    win32::writeBilingualReadmeNextToExe();

    const std::wstring forwardedDesktopDir = win32::getDesktopDirArg();

    win32::HotkeyListener listener;
    if (!listener.initialize(
            hInstance,
            [forwardedDesktopDir]() { win32::captureScreenshotToDesktopImage(forwardedDesktopDir); },
            []() { win32::forceTerminateOpenApps(); },
            []() { win32::forceTerminateOpenAndTrayApps(); })) {
        return 0;
    }

    return listener.runMessageLoop();
}
