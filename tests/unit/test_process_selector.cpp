#include "test_runner.hpp"

#include <algorithm>
#include <vector>

#include "core/process_selector.hpp"

using core::KillPlan;
using core::ProcessDescriptor;
using core::WindowDescriptor;
using core::buildKillPlan;

namespace {

bool containsPid(const std::vector<uint32_t>& pids, uint32_t target) {
    return std::find(pids.begin(), pids.end(), target) != pids.end();
}

bool containsHandle(const std::vector<uint64_t>& handles, uint64_t target) {
    return std::find(handles.begin(), handles.end(), target) != handles.end();
}

}  // namespace

TEST_CASE(ProcessSelector_KillsOpenAppsAndMultiProcessTreesOnly) {
    const uint32_t kSelfPid = 900;
    const uint32_t kSession = 1;

    std::vector<ProcessDescriptor> procs = {
        {4, 0, 0, L"System"},
        {100, 4, 0, L"svchost.exe"},
        {200, 100, kSession, L"explorer.exe"},
        {kSelfPid, 200, kSession, L"window-kill-app.exe"},
        // Multi-process browser: root (300), renderer (301), gpu (302)
        {300, 200, kSession, L"chrome.exe"},
        {301, 300, kSession, L"chrome.exe"},
        {302, 300, kSession, L"chrome.exe"},
        // Standard editor (400)
        {400, 200, kSession, L"notepad.exe"},
        // Tray-only app (500) with hidden window only
        {500, 200, kSession, L"unikey.exe"},
        // Minimized chat app (600) on Taskbar (still IsWindowVisible == true)
        {600, 200, kSession, L"zalo.exe"},
        // App in another user session (700)
        {700, 200, 2, L"notepad.exe"}
    };

    std::vector<WindowDescriptor> windows = {
        // Desktop & Taskbar
        {10, 200, {}, L"Progman", true, false, false, false, false},
        {11, 200, {}, L"Shell_TrayWnd", true, false, false, false, false},
        // Open File Explorer folder window
        {12, 200, {}, L"CabinetWClass", true, false, false, false, false},
        // Chrome window owned by child/main process 301
        {20, 301, {}, L"Chrome_WidgetWin_1", true, false, false, false, false},
        // Notepad window
        {21, 400, {}, L"Notepad", true, false, false, false, false},
        // Tray-only UniKey hidden window (isVisible = false)
        {22, 500, {}, L"UniKeyHidden", false, false, false, false, false},
        // Minimized Taskbar window (isVisible = true)
        {23, 600, {}, L"ZaloMain", true, false, false, false, false},
        // Another session window
        {24, 700, {}, L"Notepad", true, false, false, false, false}
    };

    const KillPlan plan = buildKillPlan(windows, procs, kSelfPid, kSession);

    // Chrome entire tree + Notepad + Minimized Zalo must be killed
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 300));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 301));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 302));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 400));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 600));
    EXPECT_EQ(plan.pidsToTerminate.size(), static_cast<size_t>(5));

    // Protected OS, explorer.exe, self, tray-only, and other-session apps must NOT be killed
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 4));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 100));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 200));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, kSelfPid));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 500));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 700));

    // File Explorer folder window closed via handle without killing explorer.exe
    EXPECT_EQ(plan.explorerWindowsToClose.size(), static_cast<size_t>(1));
    EXPECT_TRUE(containsHandle(plan.explorerWindowsToClose, 12));
}

TEST_CASE(ProcessSelector_ExtractsRealUwpPidFromApplicationFrameHost) {
    const uint32_t kSelfPid = 900;
    const uint32_t kSession = 1;

    std::vector<ProcessDescriptor> procs = {
        {200, 4, kSession, L"explorer.exe"},
        {kSelfPid, 200, kSession, L"window-kill-app.exe"},
        {800, 200, kSession, L"ApplicationFrameHost.exe"},
        {810, 200, kSession, L"CalculatorApp.exe"},
        {811, 810, kSession, L"CalculatorWorker.exe"}
    };

    std::vector<WindowDescriptor> windows = {
        // Active UWP Calculator hosted inside ApplicationFrameHost
        {30, 800, {810}, L"ApplicationFrameWindow", true, false, false, false, false},
        // Cloaked suspended UWP host (must be ignored)
        {31, 800, {820}, L"ApplicationFrameWindow", true, true, false, false, false}
    };

    const KillPlan plan = buildKillPlan(windows, procs, kSelfPid, kSession);

    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 810));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 811));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 800));
    EXPECT_EQ(plan.pidsToTerminate.size(), static_cast<size_t>(2));
}

TEST_CASE(ProcessSelector_DoesNotWalkUpGenericHostSiblings) {
    const uint32_t kSelfPid = 900;
    const uint32_t kSession = 1;

    // Parent cmd.exe (1000, background/hidden) spawned visible cmd.exe (1001) and child tool (1002)
    std::vector<ProcessDescriptor> procs = {
        {kSelfPid, 10, kSession, L"window-kill-app.exe"},
        {1000, 10, kSession, L"cmd.exe"},
        {1001, 1000, kSession, L"cmd.exe"},
        {1002, 1001, kSession, L"ping.exe"}
    };

    std::vector<WindowDescriptor> windows = {
        {40, 1001, {}, L"ConsoleWindowClass", true, false, false, false, false}
    };

    const KillPlan plan = buildKillPlan(windows, procs, kSelfPid, kSession);

    // Kills open cmd.exe (1001) and its child (1002), but does NOT climb up generic host to hidden 1000
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 1001));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 1002));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 1000));
    EXPECT_EQ(plan.pidsToTerminate.size(), static_cast<size_t>(2));
}

TEST_CASE(ProcessSelector_IgnoresToolWindowsUnlessMarkedAppWindow) {
    const uint32_t kSelfPid = 900;
    const uint32_t kSession = 1;

    std::vector<ProcessDescriptor> procs = {
        {kSelfPid, 10, kSession, L"window-kill-app.exe"},
        {1100, 10, kSession, L"widget_overlay.exe"},
        {1101, 10, kSession, L"floating_app.exe"}
    };

    std::vector<WindowDescriptor> windows = {
        {50, 1100, {}, L"OverlayClass", true, false, true, false, false},
        {51, 1101, {}, L"FloatingAppClass", true, false, true, true, false}
    };

    const KillPlan plan = buildKillPlan(windows, procs, kSelfPid, kSession);

    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 1100));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 1101));
    EXPECT_EQ(plan.pidsToTerminate.size(), static_cast<size_t>(1));
}

TEST_CASE(ProcessSelector_ClosesAppsAcrossOtherVirtualDesktopsWhileSkippingSuspendedGhosts) {
    const uint32_t kSelfPid = 900;
    const uint32_t kSession = 1;

    std::vector<ProcessDescriptor> procs = {
        {200, 4, kSession, L"explorer.exe"},
        {kSelfPid, 200, kSession, L"window-kill-app.exe"},
        {800, 200, kSession, L"ApplicationFrameHost.exe"},
        // Win32 app open on Virtual Desktop 2
        {1200, 200, kSession, L"code.exe"},
        {1201, 1200, kSession, L"code.exe"},
        // UWP app open on Virtual Desktop 2
        {1210, 200, kSession, L"PhotosApp.exe"},
        // Suspended UWP ghost cloaked on current desktop (isOnOtherVirtualDesktop == false)
        {1220, 200, kSession, L"SuspendedStoreApp.exe"},
        // Hidden app-cloaked window (isCloaked == true, isOnOtherVirtualDesktop == false)
        {1230, 200, kSession, L"background_helper.exe"},
        // Win11 ShellHost (protected even if visible)
        {1240, 200, kSession, L"ShellHost.exe"}
    };

    std::vector<WindowDescriptor> windows = {
        // Win32 app on Virtual Desktop 2 (shell-cloaked + isOnOtherVirtualDesktop = true)
        {60, 1201, {}, L"Chrome_WidgetWin_1", true, true, false, false, false, true},
        // UWP app on Virtual Desktop 2
        {61, 800, {1210}, L"ApplicationFrameWindow", true, true, false, false, false, true},
        // File Explorer window on Virtual Desktop 2
        {62, 200, {}, L"CabinetWClass", true, true, false, false, false, true},
        // Suspended UWP ghost on current desktop
        {63, 800, {1220}, L"ApplicationFrameWindow", true, true, false, false, false, false},
        // App-cloaked background window
        {64, 1230, {}, L"HelperWnd", true, true, false, false, false, false},
        // Win11 ShellHost window
        {65, 1240, {}, L"XamlExplorerHostIslandWindow", true, false, false, false, false, false}
    };

    const KillPlan plan = buildKillPlan(windows, procs, kSelfPid, kSession);

    // Win32 app tree + UWP app on Virtual Desktop 2 must be killed
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 1200));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 1201));
    EXPECT_TRUE(containsPid(plan.pidsToTerminate, 1210));
    EXPECT_EQ(plan.pidsToTerminate.size(), static_cast<size_t>(3));

    // Suspended UWP ghost, app-cloaked helper, ApplicationFrameHost, explorer, and ShellHost preserved
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 800));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 1220));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 1230));
    EXPECT_FALSE(containsPid(plan.pidsToTerminate, 1240));

    // File Explorer folder on Virtual Desktop 2 closed via WM_CLOSE
    EXPECT_EQ(plan.explorerWindowsToClose.size(), static_cast<size_t>(1));
    EXPECT_TRUE(containsHandle(plan.explorerWindowsToClose, 62));
}
