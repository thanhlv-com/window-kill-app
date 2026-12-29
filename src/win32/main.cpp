#include <windows.h>

#include "core/startup_policy.hpp"
#include "win32/elevation.hpp"
#include "win32/hotkey_listener.hpp"
#include "win32/process_terminator.hpp"
#include "win32/raii_handles.hpp"
#include "win32/screenshot_capture.hpp"
#include "win32/single_instance.hpp"

namespace {

void configurePerMonitorDpiAwareness() noexcept {
    // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 is defined as ((HANDLE)-4) on Windows 10 1703+.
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
    SetProcessDPIAware();
}

}  // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int) {
    // Suppress Windows system error popups (silent operation guarantee FR-009).
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    configurePerMonitorDpiAwareness();

    // Initialize COM on the main STA thread (used by ShellExecuteExW and WIC PNG encoder).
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
        const bool launchedElevated = win32::requestSelfElevation();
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

    win32::HotkeyListener listener;
    if (!listener.initialize(
            hInstance,
            []() { win32::captureScreenshotToDesktopImage(); },
            []() { win32::forceTerminateOpenApps(); })) {
        return 0;
    }

    return listener.runMessageLoop();
}
