#include "core/startup_policy.hpp"

namespace core {

StartupDecision decideInitialStartup(const StartupContext& context) noexcept {
    if (context.alreadyRunning) {
        return StartupDecision::ExitSilent;
    }

    if (context.isElevated) {
        return StartupDecision::RunElevated;
    }

    if (context.noElevateFlag) {
        return StartupDecision::RunStandardFallback;
    }

    return StartupDecision::RequestElevation;
}

StartupDecision decideAfterElevationAttempt(bool elevationSucceeded) noexcept {
    if (elevationSucceeded) {
        return StartupDecision::ExitSilent;
    }

    return StartupDecision::RunStandardFallback;
}

}  // namespace core
