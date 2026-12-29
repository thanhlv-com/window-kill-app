#include "test_runner.hpp"

#include "core/protected_processes.hpp"

using core::isConsoleHostProcess;
using core::isFileExplorerFolderClass;
using core::isGenericHostProcess;
using core::isProtectedDiskFreezeProcess;
using core::isProtectedSystemProcess;
using core::isProtectedWindowsSystemPath;
using core::isShellDesktopWindowClass;
using core::isUwpFrameHostProcess;
using core::toLowerAscii;

TEST_CASE(ProtectedProcesses_LowercasesAsciiOnly) {
    EXPECT_EQ(toLowerAscii(L"ExPlOrEr.ExE"), std::wstring(L"explorer.exe"));
    EXPECT_EQ(toLowerAscii(L"Chrome.EXE"), std::wstring(L"chrome.exe"));
}

TEST_CASE(ProtectedProcesses_ProtectsCoreWindowsProcessesCaseInsensitively) {
    EXPECT_TRUE(isProtectedSystemProcess(L"explorer.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"EXPLORER.EXE"));
    EXPECT_TRUE(isProtectedSystemProcess(L"csrss.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"dwm.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"winlogon.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"lsass.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"svchost.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"ApplicationFrameHost.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"ShellExperienceHost.exe"));

    EXPECT_FALSE(isProtectedSystemProcess(L"notepad.exe"));
    EXPECT_FALSE(isProtectedSystemProcess(L"chrome.exe"));
    EXPECT_FALSE(isProtectedSystemProcess(L"Code.exe"));
}

TEST_CASE(ProtectedProcesses_ClassifiesGenericHostsUwpAndConsoleHost) {
    EXPECT_TRUE(isGenericHostProcess(L"cmd.exe"));
    EXPECT_TRUE(isGenericHostProcess(L"PowerShell.exe"));
    EXPECT_TRUE(isGenericHostProcess(L"python.exe"));
    EXPECT_FALSE(isGenericHostProcess(L"chrome.exe"));
    EXPECT_FALSE(isGenericHostProcess(L"msedge.exe"));

    EXPECT_TRUE(isUwpFrameHostProcess(L"ApplicationFrameHost.exe"));
    EXPECT_FALSE(isUwpFrameHostProcess(L"explorer.exe"));

    EXPECT_TRUE(isConsoleHostProcess(L"ConHost.exe"));
    EXPECT_FALSE(isConsoleHostProcess(L"notepad.exe"));
}

TEST_CASE(ProtectedProcesses_ClassifiesShellAndExplorerWindowClasses) {
    EXPECT_TRUE(isShellDesktopWindowClass(L"Progman"));
    EXPECT_TRUE(isShellDesktopWindowClass(L"WorkerW"));
    EXPECT_TRUE(isShellDesktopWindowClass(L"Shell_TrayWnd"));
    EXPECT_FALSE(isShellDesktopWindowClass(L"CabinetWClass"));

    EXPECT_TRUE(isFileExplorerFolderClass(L"CabinetWClass"));
    EXPECT_TRUE(isFileExplorerFolderClass(L"ExploreWClass"));
    EXPECT_FALSE(isFileExplorerFolderClass(L"Notepad"));
}

TEST_CASE(ProtectedProcesses_ProtectsWin10AndWin11ProcessesAndShellClasses) {
    EXPECT_TRUE(isProtectedSystemProcess(
        L"WindowsInternal.ComposableShell.Experiences.TextInput.InputApp.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"TabTip.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"ShellHost.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"SecurityHealthHost.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"WidgetBoard.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"CrossDeviceResume.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"CrossDeviceService.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"CredentialUIBroker.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"UserOOBEBroker.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"PickerHost.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"BackgroundTaskHost.exe"));

    EXPECT_TRUE(isShellDesktopWindowClass(L"XamlExplorerHostIslandWindow"));
    EXPECT_TRUE(isShellDesktopWindowClass(L"Top Level Window for Overflow XAML Island"));
    EXPECT_TRUE(isShellDesktopWindowClass(L"TaskListThumbnailWnd"));
    EXPECT_TRUE(isShellDesktopWindowClass(L"Shell_InputSwitchTopWindow"));
    EXPECT_TRUE(isShellDesktopWindowClass(L"MultitaskingViewFrame"));
    EXPECT_TRUE(isShellDesktopWindowClass(L"ForegroundStaging"));
}

TEST_CASE(ProtectedProcesses_ProtectsHiddenWindowsOsHelpers) {
    EXPECT_TRUE(isProtectedSystemProcess(L"CompPkgSrv.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"DataExchangeHost.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"MusNotifyIcon.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"rdpclip.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"splwow64.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"WmiPrvSE.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"unsecapp.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"prevhost.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"SpeechRuntime.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"ChsIME.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"LocationNotificationWindows.exe"));
}

TEST_CASE(ProtectedProcesses_DetectsWindowsSystemPathsForHiddenHelpers) {
    EXPECT_TRUE(isProtectedWindowsSystemPath(L"C:\\Windows\\System32\\splwow64.exe"));
    EXPECT_TRUE(isProtectedWindowsSystemPath(L"c:\\WINDOWS\\SysWOW64\\conhost.exe"));
    EXPECT_TRUE(isProtectedWindowsSystemPath(
        L"C:\\Windows\\SystemApps\\Microsoft.Windows.Search_cw5n1h2txyewy\\SearchApp.exe"));
    EXPECT_TRUE(isProtectedWindowsSystemPath(L"C:\\Windows\\WinSxS\\x86_helper\\helper.exe"));
    EXPECT_TRUE(isProtectedWindowsSystemPath(
        L"C:\\Windows\\ImmersiveControlPanel\\SystemSettings.exe"));
    EXPECT_TRUE(isProtectedWindowsSystemPath(L"C:/Windows/servicing/TrustedInstaller.exe"));

    EXPECT_FALSE(isProtectedWindowsSystemPath(L""));
    EXPECT_FALSE(isProtectedWindowsSystemPath(L"C:\\Program Files\\Zalo\\Zalo.exe"));
    EXPECT_FALSE(isProtectedWindowsSystemPath(
        L"C:\\Users\\Alice\\AppData\\Local\\Microsoft\\OneDrive\\OneDrive.exe"));
    EXPECT_FALSE(isProtectedWindowsSystemPath(L"D:\\Tools\\UniKey\\UniKeyNT.exe"));
    EXPECT_FALSE(isProtectedWindowsSystemPath(L"C:\\Program Files (x86)\\Steam\\steam.exe"));
}

TEST_CASE(ProtectedProcesses_ProtectsMajorDiskFreezeVendors) {
    // Deep Freeze (Faronics)
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"FrzState2k.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"FRZSTATE2K.EXE"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"DFServ.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"DFServEx.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"DF5Serv.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"DFConsole.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"FWAagent.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"DeepFreezeAdmin2026.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(
        L"custom_helper.exe",
        L"C:\\Program Files (x86)\\Faronics\\Deep Freeze\\Install C-0\\custom_helper.exe"));

    // Shadow Defender & Toolwiz Time Freeze
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"ShadowDefender.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"DefenderDaemon.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"SDTray.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(
        L"helper.exe",
        L"C:\\Program Files\\Shadow Defender\\helper.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"ToolwizTimeFreeze.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"TimeFreeze.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"ToolwizTimeFreeze2017.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(
        L"agent.exe",
        L"C:\\Program Files\\Toolwiz Time Freeze\\agent.exe"));
}

TEST_CASE(ProtectedProcesses_ProtectsDiskFreezePeersWithoutFalsePositives) {
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"ShdTray.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"ShdServ.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"RebootRestoreRx.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"RollBackRx.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"DriveVaccine.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"RVSTray.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"ShadowUser.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(
        L"tray_agent.exe",
        L"C:\\Program Files\\ShadowUser\\tray_agent.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"CTMTray.exe"));
    EXPECT_TRUE(isProtectedDiskFreezeProcess(L"CleanSlate.exe"));

    EXPECT_FALSE(isProtectedDiskFreezeProcess(
        L"Zalo.exe",
        L"C:\\Users\\A\\AppData\\Local\\Zalo\\Zalo.exe"));
    EXPECT_FALSE(isProtectedDiskFreezeProcess(L"UniKeyNT.exe", L"D:\\Tools\\UniKeyNT.exe"));
    EXPECT_FALSE(isProtectedDiskFreezeProcess(
        L"Telegram.exe",
        L"C:\\Users\\A\\AppData\\Roaming\\Telegram\\Telegram.exe"));
    EXPECT_FALSE(isProtectedDiskFreezeProcess(
        L"avpui.exe",
        L"C:\\Program Files\\Kaspersky\\avpui.exe"));
    EXPECT_FALSE(isProtectedDiskFreezeProcess(
        L"nvtray.exe",
        L"C:\\Program Files\\NVIDIA Corporation\\nvtray.exe"));
}
