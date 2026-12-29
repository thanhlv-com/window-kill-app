#include "test_runner.hpp"

#include "core/startup_policy.hpp"

using core::StartupContext;
using core::StartupDecision;
using core::decideAfterElevationAttempt;
using core::decideInitialStartup;

TEST_CASE(StartupPolicy_ExitsSilentlyWhenAlreadyRunning) {
    StartupContext ctx{};
    ctx.alreadyRunning = true;
    ctx.isElevated = false;
    ctx.noElevateFlag = false;
    EXPECT_EQ(decideInitialStartup(ctx), StartupDecision::ExitSilent);

    ctx.isElevated = true;
    EXPECT_EQ(decideInitialStartup(ctx), StartupDecision::ExitSilent);
}

TEST_CASE(StartupPolicy_RunsElevatedWhenAlreadyAdmin) {
    StartupContext ctx{};
    ctx.alreadyRunning = false;
    ctx.isElevated = true;
    ctx.noElevateFlag = false;
    EXPECT_EQ(decideInitialStartup(ctx), StartupDecision::RunElevated);

    // Elevated relaunch also carries --no-elevate guard flag
    ctx.noElevateFlag = true;
    EXPECT_EQ(decideInitialStartup(ctx), StartupDecision::RunElevated);
}

TEST_CASE(StartupPolicy_RequestsElevationByDefaultForStandardUser) {
    StartupContext ctx{};
    ctx.alreadyRunning = false;
    ctx.isElevated = false;
    ctx.noElevateFlag = false;
    EXPECT_EQ(decideInitialStartup(ctx), StartupDecision::RequestElevation);
}

TEST_CASE(StartupPolicy_FallsBackToStandardWhenNoElevateFlagPresent) {
    StartupContext ctx{};
    ctx.alreadyRunning = false;
    ctx.isElevated = false;
    ctx.noElevateFlag = true;
    EXPECT_EQ(decideInitialStartup(ctx), StartupDecision::RunStandardFallback);
}

TEST_CASE(StartupPolicy_AfterElevationAttemptExitsOnSuccessAndFallsBackOnDecline) {
    EXPECT_EQ(decideAfterElevationAttempt(true), StartupDecision::ExitSilent);
    EXPECT_EQ(decideAfterElevationAttempt(false), StartupDecision::RunStandardFallback);
}
