#include "test_runner.hpp"

#include <algorithm>
#include <vector>

#include "core/process_selector.hpp"

using core::KillPlan;
using core::ProcessDescriptor;
using core::TerminationScope;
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
        {4, 0, 0, L"System", L""},
        {100, 4, 0, L"svchost.exe", L""},
        {200, 100, kSession, L"explorer.exe", L""},
        {kSelfPid, 200, kSession, L"window-kill-app.exe", L""},
        // Multi-process browser: root (300), renderer (301), gpu (302)
        {300, 200, kSession, L"chrome.exe", L""},
        {301, 300, kSession, L"chrome.exe", L""},
        {302, 300, kSession, L"chrome.exe", L""},
        // Standard editor (400)
        {400, 200, kSession, L"notepad.exe", L""},
        // Tray-only app (500) with hidden window only
        {500, 200, kSession, L"unikey.exe", L""},
        // Minimized chat app (600) on Taskbar (still IsWindowVisible == true)
        {600, 200, kSession, L"zalo.exe", L""},
        // App in another user session (700)
        {700, 200, 2, L"notepad.exe", L""}
    };

    std::vector<WindowDescriptor> windows = {
        // Desktop & Taskbar
        {10, 200, {}, L"Progman", true, false, false, false, false, false, false},
        {11, 200, {}, L"Shell_TrayWnd", true, false, false, false, false, false, false},
        // Open File Explorer folder window
        {12, 200, {}, L"CabinetWClass", true, false, false, false, false, false, false},
        // Chrome window owned by child/main process 301
        {20, 301, {}, L"Chrome_WidgetWin_1", true, false, false, false, false, false, false},
        // Notepad window
        {21, 400, {}, L"Notepad", true, false, false, false, false, false, false},
        // Tray-only UniKey hidden window (isVisible = false)
        {22, 500, {}, L"UniKeyHidden", false, false, false, false, false, false, false},
        // Minimized Taskbar window (isVisible = true)
        {23, 600, {}, L"ZaloMain", true, false, false, false, false, false, false},
        // Another session window
        {24, 700, {}, L"Notepad", true, false, false, false, false, false, false}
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
        {200, 4, kSession, L"explorer.exe", L""},
        {kSelfPid, 200, kSession, L"window-kill-app.exe", L""},
        {800, 200, kSession, L"ApplicationFrameHost.exe", L""},
        {810, 200, kSession, L"CalculatorApp.exe", L""},
        {811, 810, kSession, L"CalculatorWorker.exe", L""}
    };

    std::vector<WindowDescriptor> windows = {
        // Active UWP Calculator hosted inside ApplicationFrameHost
        {30, 800, {810}, L"ApplicationFrameWindow", true, false, false, false, false, false, false},
        // Cloaked suspended UWP host (must be ignored)
        {31, 800, {820}, L"ApplicationFrameWindow", true, true, false, false, false, false, false}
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
        {kSelfPid, 10, kSession, L"window-kill-app.exe", L""},
        {1000, 10, kSession, L"cmd.exe", L""},
        {1001, 1000, kSession, L"cmd.exe", L""},
        {1002, 1001, kSession, L"ping.exe", L""}
    };

    std::vector<WindowDescriptor> windows = {
        {40, 1001, {}, L"ConsoleWindowClass", true, false, false, false, false, false, false}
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
        {kSelfPid, 10, kSession, L"window-kill-app.exe", L""},
        {1100, 10, kSession, L"widget_overlay.exe", L""},
        {1101, 10, kSession, L"floating_app.exe", L""}
    };

    std::vector<WindowDescriptor> windows = {
        {50, 1100, {}, L"OverlayClass", true, false, true, false, false, false, false},
        {51, 1101, {}, L"FloatingAppClass", true, false, true, true, false, false, false}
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
        {200, 4, kSession, L"explorer.exe", L""},
        {kSelfPid, 200, kSession, L"window-kill-app.exe", L""},
        {800, 200, kSession, L"ApplicationFrameHost.exe", L""},
        // Win32 app open on Virtual Desktop 2
        {1200, 200, kSession, L"code.exe", L""},
        {1201, 1200, kSession, L"code.exe", L""},
        // UWP app open on Virtual Desktop 2
        {1210, 200, kSession, L"PhotosApp.exe", L""},
        // Suspended UWP ghost cloaked on current desktop (isOnOtherVirtualDesktop == false)
        {1220, 200, kSession, L"SuspendedStoreApp.exe", L""},
        // Hidden app-cloaked window (isCloaked == true, isOnOtherVirtualDesktop == false)
        {1230, 200, kSession, L"background_helper.exe", L""},
        // Win11 ShellHost (protected even if visible)
        {1240, 200, kSession, L"ShellHost.exe", L""}
    };

    std::vector<WindowDescriptor> windows = {
        // Win32 app on Virtual Desktop 2 (shell-cloaked + isOnOtherVirtualDesktop = true)
        {60, 1201, {}, L"Chrome_WidgetWin_1", true, true, false, false, false, true, false},
        // UWP app on Virtual Desktop 2
        {61, 800, {1210}, L"ApplicationFrameWindow", true, true, false, false, false, true, false},
        // File Explorer window on Virtual Desktop 2
        {62, 200, {}, L"CabinetWClass", true, true, false, false, false, true, false},
        // Suspended UWP ghost on current desktop
        {63, 800, {1220}, L"ApplicationFrameWindow", true, true, false, false, false, false, false},
        // App-cloaked background window
        {64, 1230, {}, L"HelperWnd", true, true, false, false, false, false, false},
        // Win11 ShellHost window
        {65, 1240, {}, L"XamlExplorerHostIslandWindow", true, false, false, false, false, false, false}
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

TEST_CASE(ProcessSelector_F11KillsOpenAppsSystemTrayAndHiddenUserAppsWhileProtectingWindows) {
    const uint32_t kSelfPid = 900;
    const uint32_t kSession = 1;

    std::vector<ProcessDescriptor> procs = {
        {4, 0, 0, L"System", L""},
        {100, 4, 0, L"svchost.exe", L"C:\\Windows\\System32\\svchost.exe"},
        {200, 100, kSession, L"explorer.exe", L"C:\\Windows\\explorer.exe"},
        {kSelfPid, 200, kSession, L"window-kill-app.exe", L"D:\\Tools\\window-kill-app.exe"},
        // Visible open app in System32 (notepad.exe) - MUST still be killed by F11
        {300, 200, kSession, L"notepad.exe", L"C:\\Windows\\System32\\notepad.exe"},
        // Tray-only IME (hidden top-level window) - killed by F11, preserved by F2
        {310, 200, kSession, L"UniKeyNT.exe", L"D:\\Tools\\UniKey\\UniKeyNT.exe"},
        // Tray-only chat app using HWND_MESSAGE window + child worker
        {320, 200, kSession, L"Telegram.exe", L"C:\\Users\\U\\AppData\\Roaming\\Telegram\\Telegram.exe"},
        {321, 320, kSession, L"TelegramUpdater.exe", L"C:\\Users\\U\\AppData\\Roaming\\Telegram\\TelegramUpdater.exe"},
        // Floating tool-window tray widget (e.g., IDM drop box)
        {330, 200, kSession, L"IDMan.exe", L"C:\\Program Files (x86)\\IDM\\IDMan.exe"},
        // Third-party driver / AV tray app (per Q1 Option A: targeted by F11)
        {340, 200, kSession, L"nvtray.exe", L"C:\\Program Files\\NVIDIA\\nvtray.exe"},
        {350, 200, kSession, L"avpui.exe", L"C:\\Program Files\\Kaspersky\\avpui.exe"},
        // Headless non-window background process in Session 1 (no window -> untouched)
        {360, 100, kSession, L"headless_agent.exe", L"C:\\Program Files\\Vendor\\headless_agent.exe"},
        // Hidden Windows System32 internal helper (must be protected by system-path guard)
        {370, 100, kSession, L"UnknownWinHelper.exe", L"C:\\Windows\\System32\\UnknownWinHelper.exe"},
        // Hidden conhost.exe (must be protected when no visible console window)
        {371, 100, kSession, L"conhost.exe", L""},
        // Windows Security tray icon (protected system process)
        {380, 200, kSession, L"SecurityHealthSystray.exe", L"C:\\Windows\\System32\\SecurityHealthSystray.exe"},
        // Suspended cloaked UWP ghost (must NOT be killed even on F11)
        {800, 200, kSession, L"ApplicationFrameHost.exe", L"C:\\Windows\\System32\\ApplicationFrameHost.exe"},
        {810, 200, kSession, L"SuspendedUwp.exe", L"C:\\Program Files\\WindowsApps\\SuspendedUwp.exe"},
        // Other user session tray app (must NOT be killed)
        {950, 200, 2, L"Zalo.exe", L"C:\\Users\\Other\\Zalo.exe"}
    };

    std::vector<WindowDescriptor> windows = {
        {10, 200, {}, L"Progman", true, false, false, false, false, false, false},
        {11, 200, {}, L"Shell_TrayWnd", true, false, false, false, false, false, false},
        {12, 200, {}, L"CabinetWClass", true, false, false, false, false, false, false},
        // Self HWND_MESSAGE window (must never kill self)
        {13, kSelfPid, {}, L"WindowKillApp_MsgHost_v1", false, false, false, false, false, false, true},
        // Open Notepad
        {20, 300, {}, L"Notepad", true, false, false, false, false, false, false},
        // Hidden tray UniKey
        {21, 310, {}, L"UniKeyHidden", false, false, false, false, false, false, false},
        // Message-only tray Telegram
        {22, 320, {}, L"TelegramTrayMsg", false, false, false, false, false, false, true},
        // Tool-window tray widget IDM
        {23, 330, {}, L"IDMDropTarget", true, false, true, false, false, false, false},
        // Hidden NVIDIA & Kaspersky tray windows
        {24, 340, {}, L"NvTrayWnd", false, false, false, false, false, false, false},
        {25, 350, {}, L"KasperskyTray", false, false, false, false, false, false, false},
        // Hidden Windows internal helpers
        {26, 370, {}, L"WinInternalHidden", false, false, false, false, false, false, false},
        {27, 371, {}, L"ConsoleHidden", false, false, false, false, false, false, true},
        {28, 380, {}, L"SecurityHealthTray", false, false, false, false, false, false, false},
        // Suspended cloaked UWP ghost
        {29, 800, {810}, L"ApplicationFrameWindow", true, true, false, false, false, false, false},
        // Other session hidden tray app
        {30, 950, {}, L"ZaloTray", false, false, false, false, false, false, false}
    };

    // F2 must still kill ONLY open Notepad + Explorer folder, preserving all tray/hidden apps
    const KillPlan f2Plan = buildKillPlan(windows, procs, kSelfPid, kSession, TerminationScope::OpenWindowsOnly);
    EXPECT_EQ(f2Plan.pidsToTerminate.size(), static_cast<size_t>(1));
    EXPECT_TRUE(containsPid(f2Plan.pidsToTerminate, 300));
    EXPECT_FALSE(containsPid(f2Plan.pidsToTerminate, 310));
    EXPECT_FALSE(containsPid(f2Plan.pidsToTerminate, 320));
    EXPECT_EQ(f2Plan.explorerWindowsToClose.size(), static_cast<size_t>(1));

    // F11 must kill Notepad + UniKey + Telegram tree + IDM + NVIDIA tray + Kaspersky tray
    const KillPlan f11Plan = buildKillPlan(windows, procs, kSelfPid, kSession, TerminationScope::OpenAndSystemTray);
    EXPECT_TRUE(containsPid(f11Plan.pidsToTerminate, 300));
    EXPECT_TRUE(containsPid(f11Plan.pidsToTerminate, 310));
    EXPECT_TRUE(containsPid(f11Plan.pidsToTerminate, 320));
    EXPECT_TRUE(containsPid(f11Plan.pidsToTerminate, 321));
    EXPECT_TRUE(containsPid(f11Plan.pidsToTerminate, 330));
    EXPECT_TRUE(containsPid(f11Plan.pidsToTerminate, 340));
    EXPECT_TRUE(containsPid(f11Plan.pidsToTerminate, 350));
    EXPECT_EQ(f11Plan.pidsToTerminate.size(), static_cast<size_t>(7));

    // Protected OS, self, headless process, hidden System32 helpers, suspended UWP, other session preserved
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 4));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 100));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 200));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, kSelfPid));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 360));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 370));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 371));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 380));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 800));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 810));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 950));
    EXPECT_EQ(f11Plan.explorerWindowsToClose.size(), static_cast<size_t>(1));
}

TEST_CASE(ProcessSelector_ProtectsDiskFreezeSoftwareAndChildrenInBothF2AndF11) {
    const uint32_t kSelfPid = 900;
    const uint32_t kSession = 1;

    std::vector<ProcessDescriptor> procs = {
        {200, 4, kSession, L"explorer.exe", L"C:\\Windows\\explorer.exe"},
        {kSelfPid, 200, kSession, L"window-kill-app.exe", L"D:\\Tools\\window-kill-app.exe"},
        // Deep Freeze Session 0 service spawning a Session 1 UI helper with generic image name
        {150, 4, 0, L"CustomVendorSvc.exe", L"C:\\Program Files\\Faronics\\Deep Freeze\\CustomVendorSvc.exe"},
        {402, 150, kSession, L"tray_bridge.exe", L"C:\\Temp\\tray_bridge.exe"},
        // Deep Freeze tray & arbitrary child helper spawned by it
        {400, 200, kSession, L"FrzState2k.exe", L"C:\\Program Files (x86)\\Faronics\\Deep Freeze\\FrzState2k.exe"},
        {401, 400, kSession, L"worker_ui.exe", L"C:\\Temp\\worker_ui.exe"},
        // Shadow Defender visible console & tray daemon
        {410, 200, kSession, L"ShadowDefender.exe", L"C:\\Program Files\\Shadow Defender\\ShadowDefender.exe"},
        // Toolwiz Time Freeze tray & visible UI
        {420, 200, kSession, L"ToolwizTimeFreeze.exe", L"C:\\Program Files\\Toolwiz Time Freeze\\ToolwizTimeFreeze.exe"},
        // Reboot Restore Rx peer tray
        {430, 200, kSession, L"ShdTray.exe", L"C:\\Program Files\\Horizon DataSys\\ShdTray.exe"},
        // Normal user tray app (MUST be killed by F11)
        {500, 200, kSession, L"Zalo.exe", L"C:\\Users\\U\\AppData\\Local\\Zalo\\Zalo.exe"}
    };

    std::vector<WindowDescriptor> windows = {
        // Deep Freeze hidden tray, child hidden window & Session 0 service child tray window
        {40, 400, {}, L"DFTrayWnd", false, false, false, false, false, false, false},
        {41, 401, {}, L"DFChildWnd", false, false, false, false, false, false, false},
        {46, 402, {}, L"DFBridgeWnd", false, false, false, false, false, false, true},
        // Shadow Defender open management window (must be protected in BOTH F2 & F11)
        {42, 410, {}, L"ShadowDefenderWnd", true, false, false, false, false, false, false},
        // Toolwiz Time Freeze open window & tray
        {43, 420, {}, L"ToolwizWnd", true, false, false, false, false, false, false},
        // Reboot Restore Rx tray
        {44, 430, {}, L"ShdTrayWnd", false, false, false, false, false, false, false},
        // Normal user tray app
        {45, 500, {}, L"ZaloTrayWnd", false, false, false, false, false, false, false}
    };

    // F2 protects visible Shadow Defender & Toolwiz Time Freeze windows
    const KillPlan f2Plan = buildKillPlan(windows, procs, kSelfPid, kSession, TerminationScope::OpenWindowsOnly);
    EXPECT_TRUE(f2Plan.pidsToTerminate.empty());

    // F11 kills Zalo tray app ONLY; all disk-freeze software and children remain untouched
    const KillPlan f11Plan = buildKillPlan(windows, procs, kSelfPid, kSession, TerminationScope::OpenAndSystemTray);
    EXPECT_EQ(f11Plan.pidsToTerminate.size(), static_cast<size_t>(1));
    EXPECT_TRUE(containsPid(f11Plan.pidsToTerminate, 500));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 400));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 401));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 402));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 410));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 420));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 430));
}
