#include "core/startup_policy.hpp"

namespace core {

StartupDecision decideInitialStartup(const StartupContext& ctx) noexcept {
    if (ctx.alreadyRunning) {
        return StartupDecision::ExitSilent;
    }

    if (ctx.isElevated) {
        return StartupDecision::RunElevated;
    }

    if (ctx.noElevateFlag) {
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
