#pragma once

namespace core {

struct StartupContext {
    bool alreadyRunning = false;
    bool isElevated = false;
    bool noElevateFlag = false;
};

enum class StartupDecision {
    ExitSilent,
    RequestElevation,
    RunElevated,
    RunStandardFallback
};

StartupDecision decideInitialStartup(const StartupContext& context) noexcept;
StartupDecision decideAfterElevationAttempt(bool elevationSucceeded) noexcept;

}  // namespace core
