#include <windows.h>

#include <string>
#include <utility>

#include "core/startup_policy.hpp"
#include "win32/capture/desktop_resolver.hpp"
#include "win32/capture/screenshot_capture.hpp"
#include "win32/lifecycle/elevation.hpp"
#include "win32/lifecycle/hotkey_listener.hpp"
#include "win32/lifecycle/readme_writer.hpp"
#include "win32/lifecycle/single_instance.hpp"
#include "win32/system/raii_handles.hpp"
#include "win32/termination/process_terminator.hpp"

namespace {

constexpr wchar_t kUser32LibraryName[] = L"user32.dll";
constexpr char kSetProcessDpiAwarenessContextProc[] = "SetProcessDpiAwarenessContext";
constexpr INT_PTR kPerMonitorAwareV2Context = -4;

constexpr wchar_t kShcoreLibraryName[] = L"shcore.dll";
constexpr char kSetProcessDpiAwarenessProc[] = "SetProcessDpiAwareness";
constexpr int kProcessPerMonitorDpiAware = 2;

bool tryEnablePerMonitorV2Dpi() noexcept {
    // Windows 10 1703+ & Windows 11: Per-Monitor V2 DPI Awareness.
    using SetDpiContextFn = BOOL(WINAPI*)(HANDLE);
    HMODULE user32Module = GetModuleHandleW(kUser32LibraryName);
    if (user32Module == nullptr) {
        return false;
    }

    auto setDpiContext = reinterpret_cast<SetDpiContextFn>(
        GetProcAddress(user32Module, kSetProcessDpiAwarenessContextProc));
    if (setDpiContext == nullptr) {
        return false;
    }

    setDpiContext(reinterpret_cast<HANDLE>(kPerMonitorAwareV2Context));
    return true;
}

bool tryEnablePerMonitorV1Dpi() noexcept {
    // Windows 8.1 & Windows 10 1507-1607: Per-Monitor V1 DPI Awareness via shcore.dll.
    using SetProcessDpiAwarenessFn = HRESULT(WINAPI*)(int);
    win32::UniqueModule shcoreModule(LoadLibraryW(kShcoreLibraryName));
    if (!shcoreModule.valid()) {
        return false;
    }

    auto setDpiAwareness = reinterpret_cast<SetProcessDpiAwarenessFn>(
        GetProcAddress(shcoreModule.get(), kSetProcessDpiAwarenessProc));
    if (setDpiAwareness == nullptr) {
        return false;
    }

    const HRESULT result = setDpiAwareness(kProcessPerMonitorDpiAware);
    return SUCCEEDED(result) || result == E_ACCESSDENIED;
}

void configurePerMonitorDpiAwareness() noexcept {
    if (tryEnablePerMonitorV2Dpi()) {
        return;
    }

    if (tryEnablePerMonitorV1Dpi()) {
        return;
    }

    SetProcessDPIAware();
}

core::StartupDecision evaluateStartupFlow() {
    core::StartupContext startupContext{};
    startupContext.alreadyRunning = win32::SingleInstance::isAlreadyRunning();
    startupContext.isElevated = win32::isProcessElevated();
    startupContext.noElevateFlag = win32::hasNoElevateArg();

    core::StartupDecision decision = core::decideInitialStartup(startupContext);
    if (decision != core::StartupDecision::RequestElevation) {
        return decision;
    }

    // Capture the interactive user Desktop BEFORE UAC elevation (Over-the-Shoulder UAC).
    const std::wstring interactiveDesktopDir = win32::resolveCurrentUserDesktopDirectory();
    const bool launchedElevated = win32::requestSelfElevation(interactiveDesktopDir);
    return core::decideAfterElevationAttempt(launchedElevated);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    // Suppress Windows system error popups (Constitution III silent operation guarantee).
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    configurePerMonitorDpiAwareness();

    // Initialize STA COM for ShellExecuteExW, WIC PNG encoder, and IVirtualDesktopManager.
    win32::ComInitializer comInitializer(COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

    const core::StartupDecision decision = evaluateStartupFlow();
    if (decision == core::StartupDecision::ExitSilent) {
        return 0;
    }

    win32::SingleInstance singleInstance;
    if (!singleInstance.tryAcquire()) {
        return 0;
    }

    if (decision == core::StartupDecision::RunElevated) {
        win32::enableDebugPrivilege();
    }

    win32::writeBilingualReadmeNextToExe();

    const std::wstring forwardedDesktopDir = win32::getDesktopDirArg();
    win32::HotkeyCallbacks callbacks{};
    callbacks.onF1 = [forwardedDesktopDir]() {
        win32::captureScreenshotToDesktopImage(forwardedDesktopDir);
    };
    callbacks.onF2 = []() {
        win32::forceTerminateOpenApps();
    };
    callbacks.onF11 = []() {
        win32::forceTerminateOpenAndTrayApps();
    };

    win32::HotkeyListener listener;
    if (!listener.initialize(instance, std::move(callbacks))) {
        return 0;
    }

    return listener.runMessageLoop();
}
