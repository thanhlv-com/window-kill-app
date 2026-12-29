#include "test_runner.hpp"

#include <vector>

#include "core/process_selector.hpp"
#include "test_process_helpers.hpp"

using core::KillPlan;
using core::KillPlanRequest;
using core::ProcessDescriptor;
using core::WindowDescriptor;
using core::buildKillPlan;
using test_helpers::containsHandle;
using test_helpers::containsPid;
using test_helpers::kDefaultSelfPid;
using test_helpers::kDefaultSessionId;
using test_helpers::runKillPlan;

namespace {

std::vector<ProcessDescriptor> makeOpenAppsProcesses() {
    return {
        {4, 0, 0, L"System", L""},
        {100, 4, 0, L"svchost.exe", L""},
        {200, 100, kDefaultSessionId, L"explorer.exe", L""},
        {kDefaultSelfPid, 200, kDefaultSessionId, L"window-kill-app.exe", L""},
        {300, 200, kDefaultSessionId, L"chrome.exe", L""},
        {301, 300, kDefaultSessionId, L"chrome.exe", L""},
        {302, 300, kDefaultSessionId, L"chrome.exe", L""},
        {400, 200, kDefaultSessionId, L"notepad.exe", L""},
        {500, 200, kDefaultSessionId, L"unikey.exe", L""},
        {600, 200, kDefaultSessionId, L"zalo.exe", L""},
        {700, 200, 2, L"notepad.exe", L""}
    };
}

std::vector<WindowDescriptor> makeOpenAppsWindows() {
    return {
        {10, 200, {}, L"Progman", true, false, false, false, false, false, false},
        {11, 200, {}, L"Shell_TrayWnd", true, false, false, false, false, false, false},
        {12, 200, {}, L"CabinetWClass", true, false, false, false, false, false, false},
        {20, 301, {}, L"Chrome_WidgetWin_1", true, false, false, false, false, false, false},
        {21, 400, {}, L"Notepad", true, false, false, false, false, false, false},
        {22, 500, {}, L"UniKeyHidden", false, false, false, false, false, false, false},
        {23, 600, {}, L"ZaloMain", true, false, false, false, false, false, false},
        {24, 700, {}, L"Notepad", true, false, false, false, false, false, false}
    };
}

std::vector<ProcessDescriptor> makeVirtualDesktopProcesses() {
    return {
        {200, 4, kDefaultSessionId, L"explorer.exe", L""},
        {kDefaultSelfPid, 200, kDefaultSessionId, L"window-kill-app.exe", L""},
        {800, 200, kDefaultSessionId, L"ApplicationFrameHost.exe", L""},
        {1200, 200, kDefaultSessionId, L"code.exe", L""},
        {1201, 1200, kDefaultSessionId, L"code.exe", L""},
        {1210, 200, kDefaultSessionId, L"PhotosApp.exe", L""},
        {1220, 200, kDefaultSessionId, L"SuspendedStoreApp.exe", L""},
        {1230, 200, kDefaultSessionId, L"background_helper.exe", L""},
        {1240, 200, kDefaultSessionId, L"ShellHost.exe", L""}
    };
}

std::vector<WindowDescriptor> makeVirtualDesktopWindows() {
    return {
        {60, 1201, {}, L"Chrome_WidgetWin_1", true, true, false, false, false, true, false},
        {61, 800, {1210}, L"ApplicationFrameWindow", true, true, false, false, false, true, false},
        {62, 200, {}, L"CabinetWClass", true, true, false, false, false, true, false},
        {63, 800, {1220}, L"ApplicationFrameWindow", true, true, false, false, false, false, false},
        {64, 1230, {}, L"HelperWnd", true, true, false, false, false, false, false},
        {65, 1240, {}, L"XamlExplorerHostIslandWindow", true, false, false, false, false, false, false}
    };
}

}  // namespace

TEST_CASE(ProcessSelector_ReturnsEmptyPlanWhenInputsMissing) {
    const KillPlan emptyPlan = buildKillPlan(KillPlanRequest{});
    EXPECT_TRUE(emptyPlan.pidsToTerminate.empty());
    EXPECT_TRUE(emptyPlan.explorerWindowsToClose.empty());
}

TEST_CASE(ProcessSelector_KillsOpenAppsAndMultiProcessTreesOnly) {
    const auto processes = makeOpenAppsProcesses();
    const auto windows = makeOpenAppsWindows();
    const KillPlan plan = runKillPlan(windows, processes);

    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 300));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 301));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 302));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 400));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 600));
    EXPECT_EQ(plan.pidsToTerminate.size(), static_cast<size_t>(5));

    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 4));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 100));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 200));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, kDefaultSelfPid));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 500));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 700));

    EXPECT_EQ(plan.explorerWindowsToClose.size(), static_cast<size_t>(1));
    EXPECT_TRUE(containsHandle(plan.explorerWindowsToClose, 12));
}

TEST_CASE(ProcessSelector_ExtractsRealUwpPidFromApplicationFrameHost) {
    const std::vector<ProcessDescriptor> processes = {
        {200, 4, kDefaultSessionId, L"explorer.exe", L""},
        {kDefaultSelfPid, 200, kDefaultSessionId, L"window-kill-app.exe", L""},
        {800, 200, kDefaultSessionId, L"ApplicationFrameHost.exe", L""},
        {810, 200, kDefaultSessionId, L"CalculatorApp.exe", L""},
        {811, 810, kDefaultSessionId, L"CalculatorWorker.exe", L""}
    };

    const std::vector<WindowDescriptor> windows = {
        {30, 800, {810}, L"ApplicationFrameWindow", true, false, false, false, false, false, false},
        {31, 800, {820}, L"ApplicationFrameWindow", true, true, false, false, false, false, false}
    };

    const KillPlan plan = runKillPlan(windows, processes);

    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 810));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 811));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 800));
    EXPECT_EQ(plan.pidsToTerminate.size(), static_cast<size_t>(2));
}

TEST_CASE(ProcessSelector_DoesNotWalkUpGenericHostSiblings) {
    const std::vector<ProcessDescriptor> processes = {
        {kDefaultSelfPid, 10, kDefaultSessionId, L"window-kill-app.exe", L""},
        {1000, 10, kDefaultSessionId, L"cmd.exe", L""},
        {1001, 1000, kDefaultSessionId, L"cmd.exe", L""},
        {1002, 1001, kDefaultSessionId, L"ping.exe", L""}
    };

    const std::vector<WindowDescriptor> windows = {
        {40, 1001, {}, L"ConsoleWindowClass", true, false, false, false, false, false, false}
    };

    const KillPlan plan = runKillPlan(windows, processes);

    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 1001));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 1002));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 1000));
    EXPECT_EQ(plan.pidsToTerminate.size(), static_cast<size_t>(2));
}

TEST_CASE(ProcessSelector_IgnoresToolWindowsUnlessMarkedAppWindow) {
    const std::vector<ProcessDescriptor> processes = {
        {kDefaultSelfPid, 10, kDefaultSessionId, L"window-kill-app.exe", L""},
        {1100, 10, kDefaultSessionId, L"widget_overlay.exe", L""},
        {1101, 10, kDefaultSessionId, L"floating_app.exe", L""}
    };

    const std::vector<WindowDescriptor> windows = {
        {50, 1100, {}, L"OverlayClass", true, false, true, false, false, false, false},
        {51, 1101, {}, L"FloatingAppClass", true, false, true, true, false, false, false}
    };

    const KillPlan plan = runKillPlan(windows, processes);

    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 1100));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 1101));
    EXPECT_EQ(plan.pidsToTerminate.size(), static_cast<size_t>(1));
}

TEST_CASE(ProcessSelector_ClosesAppsAcrossVirtualDesktopsWhileSkippingGhosts) {
    const auto processes = makeVirtualDesktopProcesses();
    const auto windows = makeVirtualDesktopWindows();
    const KillPlan plan = runKillPlan(windows, processes);

    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 1200));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 1201));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 1210));
    EXPECT_EQ(plan.pidsToTerminate.size(), static_cast<size_t>(3));

    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 800));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 1220));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 1230));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 1240));

    EXPECT_EQ(plan.explorerWindowsToClose.size(), static_cast<size_t>(1));
    EXPECT_TRUE(containsHandle(plan.explorerWindowsToClose, 62));
}
