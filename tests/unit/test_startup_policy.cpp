#include "test_runner.hpp"

#include "core/startup_policy.hpp"

using core::StartupContext;
using core::StartupDecision;
using core::decideAfterElevationAttempt;
using core::decideInitialStartup;

TEST_CASE(StartupPolicy_ExitsSilentlyWhenAlreadyRunning) {
    StartupContext context{};
    context.alreadyRunning = true;
    context.isElevated = false;
    context.noElevateFlag = false;
    EXPECT_EQ(decideInitialStartup(context), StartupDecision::ExitSilent);

    context.isElevated = true;
    EXPECT_EQ(decideInitialStartup(context), StartupDecision::ExitSilent);
}

TEST_CASE(StartupPolicy_RunsElevatedWhenAlreadyAdmin) {
    StartupContext context{};
    context.alreadyRunning = false;
    context.isElevated = true;
    context.noElevateFlag = false;
    EXPECT_EQ(decideInitialStartup(context), StartupDecision::RunElevated);

    // Elevated relaunch also carries --no-elevate guard flag.
    context.noElevateFlag = true;
    EXPECT_EQ(decideInitialStartup(context), StartupDecision::RunElevated);
}

TEST_CASE(StartupPolicy_RequestsElevationByDefaultForStandardUser) {
    StartupContext context{};
    context.alreadyRunning = false;
    context.isElevated = false;
    context.noElevateFlag = false;
    EXPECT_EQ(decideInitialStartup(context), StartupDecision::RequestElevation);
}

TEST_CASE(StartupPolicy_FallsBackToStandardWhenNoElevateFlagPresent) {
    StartupContext context{};
    context.alreadyRunning = false;
    context.isElevated = false;
    context.noElevateFlag = true;
    EXPECT_EQ(decideInitialStartup(context), StartupDecision::RunStandardFallback);
}

TEST_CASE(StartupPolicy_AfterElevationAttemptExitsOnSuccessAndFallsBackOnDecline) {
    EXPECT_EQ(decideAfterElevationAttempt(true), StartupDecision::ExitSilent);
    EXPECT_EQ(decideAfterElevationAttempt(false), StartupDecision::RunStandardFallback);
}
