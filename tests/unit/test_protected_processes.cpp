#include "test_runner.hpp"

#include "core/protected_processes.hpp"

using core::isFileExplorerFolderClass;
using core::isGenericHostProcess;
using core::isProtectedSystemProcess;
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

TEST_CASE(ProtectedProcesses_ClassifiesGenericHostsAndUwpHost) {
    EXPECT_TRUE(isGenericHostProcess(L"cmd.exe"));
    EXPECT_TRUE(isGenericHostProcess(L"PowerShell.exe"));
    EXPECT_TRUE(isGenericHostProcess(L"python.exe"));
    EXPECT_FALSE(isGenericHostProcess(L"chrome.exe"));
    EXPECT_FALSE(isGenericHostProcess(L"msedge.exe"));

    EXPECT_TRUE(isUwpFrameHostProcess(L"ApplicationFrameHost.exe"));
    EXPECT_FALSE(isUwpFrameHostProcess(L"explorer.exe"));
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

TEST_CASE(ProtectedProcesses_ProtectsWindows10AndWindows11EraProcessesAndShellClasses) {
    // Windows 10 (1809-1909) & Touch Keyboard
    EXPECT_TRUE(isProtectedSystemProcess(L"WindowsInternal.ComposableShell.Experiences.TextInput.InputApp.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"TabTip.exe"));

    // Windows 11 (21H2-24H2+) shell, widgets, security & system brokers
    EXPECT_TRUE(isProtectedSystemProcess(L"ShellHost.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"SecurityHealthHost.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"WidgetBoard.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"CrossDeviceResume.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"CrossDeviceService.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"CredentialUIBroker.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"UserOOBEBroker.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"PickerHost.exe"));
    EXPECT_TRUE(isProtectedSystemProcess(L"BackgroundTaskHost.exe"));

    // Windows 11 Taskbar & Task View shell window classes
    EXPECT_TRUE(isShellDesktopWindowClass(L"XamlExplorerHostIslandWindow"));
    EXPECT_TRUE(isShellDesktopWindowClass(L"Top Level Window for Overflow XAML Island"));
    EXPECT_TRUE(isShellDesktopWindowClass(L"TaskListThumbnailWnd"));
    EXPECT_TRUE(isShellDesktopWindowClass(L"Shell_InputSwitchTopWindow"));
    EXPECT_TRUE(isShellDesktopWindowClass(L"MultitaskingViewFrame"));
    EXPECT_TRUE(isShellDesktopWindowClass(L"ForegroundStaging"));
}
