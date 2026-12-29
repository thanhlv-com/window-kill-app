#include "test_runner.hpp"

#include <vector>

#include "core/process_selector.hpp"
#include "core/process_tree.hpp"
#include "test_process_helpers.hpp"

using core::KillPlan;
using core::ProcessDescriptor;
using core::ProcessIndex;
using core::TerminationScope;
using core::WindowDescriptor;
using core::buildProcessIndex;
using core::hasProtectedDiskFreezeAncestor;
using test_helpers::containsPid;
using test_helpers::kDefaultSelfPid;
using test_helpers::kDefaultSessionId;
using test_helpers::runKillPlan;

namespace {

std::vector<ProcessDescriptor> makeTrayScenarioProcesses() {
    return {
        {4, 0, 0, L"System", L""},
        {100, 4, 0, L"svchost.exe", L"C:\\Windows\\System32\\svchost.exe"},
        {200, 100, kDefaultSessionId, L"explorer.exe", L"C:\\Windows\\explorer.exe"},
        {kDefaultSelfPid, 200, kDefaultSessionId, L"window-kill-app.exe", L"D:\\Tools\\window-kill-app.exe"},
        {300, 200, kDefaultSessionId, L"notepad.exe", L"C:\\Windows\\System32\\notepad.exe"},
        {310, 200, kDefaultSessionId, L"UniKeyNT.exe", L"D:\\Tools\\UniKey\\UniKeyNT.exe"},
        {320, 200, kDefaultSessionId, L"Telegram.exe", L"C:\\Users\\U\\Telegram\\Telegram.exe"},
        {321, 320, kDefaultSessionId, L"TelegramUpdater.exe", L"C:\\Users\\U\\Telegram\\TelegramUpdater.exe"},
        {330, 200, kDefaultSessionId, L"IDMan.exe", L"C:\\Program Files (x86)\\IDM\\IDMan.exe"},
        {340, 200, kDefaultSessionId, L"nvtray.exe", L"C:\\Program Files\\NVIDIA\\nvtray.exe"},
        {350, 200, kDefaultSessionId, L"avpui.exe", L"C:\\Program Files\\Kaspersky\\avpui.exe"},
        {360, 100, kDefaultSessionId, L"headless_agent.exe", L"C:\\Program Files\\Vendor\\headless_agent.exe"},
        {370, 100, kDefaultSessionId, L"UnknownWinHelper.exe", L"C:\\Windows\\System32\\UnknownWinHelper.exe"},
        {371, 100, kDefaultSessionId, L"conhost.exe", L""},
        {
            380,
            200,
            kDefaultSessionId,
            L"SecurityHealthSystray.exe",
            L"C:\\Windows\\System32\\SecurityHealthSystray.exe"
        },
        {800, 200, kDefaultSessionId, L"ApplicationFrameHost.exe", L"C:\\Windows\\System32\\ApplicationFrameHost.exe"},
        {810, 200, kDefaultSessionId, L"SuspendedUwp.exe", L"C:\\Program Files\\WindowsApps\\SuspendedUwp.exe"},
        {950, 200, 2, L"Zalo.exe", L"C:\\Users\\Other\\Zalo.exe"}
    };
}

std::vector<WindowDescriptor> makeTrayScenarioWindows() {
    return {
        {10, 200, {}, L"Progman", true, false, false, false, false, false, false},
        {11, 200, {}, L"Shell_TrayWnd", true, false, false, false, false, false, false},
        {12, 200, {}, L"CabinetWClass", true, false, false, false, false, false, false},
        {13, kDefaultSelfPid, {}, L"WindowKillApp_MsgHost_v1", false, false, false, false, false, false, true},
        {20, 300, {}, L"Notepad", true, false, false, false, false, false, false},
        {21, 310, {}, L"UniKeyHidden", false, false, false, false, false, false, false},
        {22, 320, {}, L"TelegramTrayMsg", false, false, false, false, false, false, true},
        {23, 330, {}, L"IDMDropTarget", true, false, true, false, false, false, false},
        {24, 340, {}, L"NvTrayWnd", false, false, false, false, false, false, false},
        {25, 350, {}, L"KasperskyTray", false, false, false, false, false, false, false},
        {26, 370, {}, L"WinInternalHidden", false, false, false, false, false, false, false},
        {27, 371, {}, L"ConsoleHidden", false, false, false, false, false, false, true},
        {28, 380, {}, L"SecurityHealthTray", false, false, false, false, false, false, false},
        {29, 800, {810}, L"ApplicationFrameWindow", true, true, false, false, false, false, false},
        {30, 950, {}, L"ZaloTray", false, false, false, false, false, false, false}
    };
}

std::vector<ProcessDescriptor> makeDiskFreezeProcesses() {
    return {
        {200, 4, kDefaultSessionId, L"explorer.exe", L"C:\\Windows\\explorer.exe"},
        {kDefaultSelfPid, 200, kDefaultSessionId, L"window-kill-app.exe", L"D:\\Tools\\window-kill-app.exe"},
        {150, 4, 0, L"CustomVendorSvc.exe", L"C:\\Program Files\\Faronics\\Deep Freeze\\CustomVendorSvc.exe"},
        {402, 150, kDefaultSessionId, L"tray_bridge.exe", L"C:\\Temp\\tray_bridge.exe"},
        {
            400,
            200,
            kDefaultSessionId,
            L"FrzState2k.exe",
            L"C:\\Program Files (x86)\\Faronics\\Deep Freeze\\FrzState2k.exe"
        },
        {401, 400, kDefaultSessionId, L"worker_ui.exe", L"C:\\Temp\\worker_ui.exe"},
        {410, 200, kDefaultSessionId, L"ShadowDefender.exe", L"C:\\Program Files\\Shadow Defender\\ShadowDefender.exe"},
        {
            420,
            200,
            kDefaultSessionId,
            L"ToolwizTimeFreeze.exe",
            L"C:\\Program Files\\Toolwiz Time Freeze\\ToolwizTimeFreeze.exe"
        },
        {430, 200, kDefaultSessionId, L"ShdTray.exe", L"C:\\Program Files\\Horizon DataSys\\ShdTray.exe"},
        {500, 200, kDefaultSessionId, L"Zalo.exe", L"C:\\Users\\U\\AppData\\Local\\Zalo\\Zalo.exe"}
    };
}

std::vector<WindowDescriptor> makeDiskFreezeWindows() {
    return {
        {40, 400, {}, L"DFTrayWnd", false, false, false, false, false, false, false},
        {41, 401, {}, L"DFChildWnd", false, false, false, false, false, false, false},
        {46, 402, {}, L"DFBridgeWnd", false, false, false, false, false, false, true},
        {42, 410, {}, L"ShadowDefenderWnd", true, false, false, false, false, false, false},
        {43, 420, {}, L"ToolwizWnd", true, false, false, false, false, false, false},
        {44, 430, {}, L"ShdTrayWnd", false, false, false, false, false, false, false},
        {45, 500, {}, L"ZaloTrayWnd", false, false, false, false, false, false, false}
    };
}

}  // namespace

TEST_CASE(ProcessSelector_F2PreservesSystemTrayWhileF11KillsTrayAndHiddenApps) {
    const auto processes = makeTrayScenarioProcesses();
    const auto windows = makeTrayScenarioWindows();

    const KillPlan f2Plan = runKillPlan(windows, processes, TerminationScope::OpenWindowsOnly);
    EXPECT_EQ(f2Plan.pidsToTerminate.size(), static_cast<size_t>(1));
    EXPECT_TRUE(containsPid(f2Plan.pidsToTerminate, 300));
    EXPECT_FALSE(containsPid(f2Plan.pidsToTerminate, 310));
    EXPECT_FALSE(containsPid(f2Plan.pidsToTerminate, 320));
    EXPECT_EQ(f2Plan.explorerWindowsToClose.size(), static_cast<size_t>(1));

    const KillPlan f11Plan = runKillPlan(windows, processes, TerminationScope::OpenAndSystemTray);
    EXPECT_TRUE(containsPid(f11Plan.pidsToTerminate, 300));
    EXPECT_TRUE(containsPid(f11Plan.pidsToTerminate, 310));
    EXPECT_TRUE(containsPid(f11Plan.pidsToTerminate, 320));
    EXPECT_TRUE(containsPid(f11Plan.pidsToTerminate, 321));
    EXPECT_TRUE(containsPid(f11Plan.pidsToTerminate, 330));
    EXPECT_TRUE(containsPid(f11Plan.pidsToTerminate, 340));
    EXPECT_TRUE(containsPid(f11Plan.pidsToTerminate, 350));
    EXPECT_EQ(f11Plan.pidsToTerminate.size(), static_cast<size_t>(7));
}

TEST_CASE(ProcessSelector_F11PreservesProtectedWindowsAndNonTargetedProcesses) {
    const auto processes = makeTrayScenarioProcesses();
    const auto windows = makeTrayScenarioWindows();
    const KillPlan f11Plan = runKillPlan(windows, processes, TerminationScope::OpenAndSystemTray);

    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 4));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 100));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 200));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, kDefaultSelfPid));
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
    const auto processes = makeDiskFreezeProcesses();
    const auto windows = makeDiskFreezeWindows();

    const KillPlan f2Plan = runKillPlan(windows, processes, TerminationScope::OpenWindowsOnly);
    EXPECT_TRUE(f2Plan.pidsToTerminate.empty());

    const KillPlan f11Plan = runKillPlan(windows, processes, TerminationScope::OpenAndSystemTray);
    EXPECT_EQ(f11Plan.pidsToTerminate.size(), static_cast<size_t>(1));
    EXPECT_TRUE(containsPid(f11Plan.pidsToTerminate, 500));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 400));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 401));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 402));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 410));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 420));
    EXPECT_FALSE(containsPid(f11Plan.pidsToTerminate, 430));
}

TEST_CASE(ProcessTree_DetectsDiskFreezeAncestorsAndHandlesCyclesSafely) {
    const std::vector<ProcessDescriptor> processes = {
        {150, 4, 0, L"CustomVendorSvc.exe", L"C:\\Program Files\\Faronics\\Deep Freeze\\CustomVendorSvc.exe"},
        {402, 150, kDefaultSessionId, L"tray_bridge.exe", L"C:\\Temp\\tray_bridge.exe"},
        {600, 601, kDefaultSessionId, L"cycle_a.exe", L"C:\\Temp\\cycle_a.exe"},
        {601, 600, kDefaultSessionId, L"cycle_b.exe", L"C:\\Temp\\cycle_b.exe"}
    };

    const ProcessIndex index = buildProcessIndex(processes);
    EXPECT_TRUE(hasProtectedDiskFreezeAncestor(index, 402));
    EXPECT_FALSE(hasProtectedDiskFreezeAncestor(index, 600));
    EXPECT_FALSE(hasProtectedDiskFreezeAncestor(index, 9999));
}
