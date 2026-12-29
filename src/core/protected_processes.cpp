#include "core/protected_processes.hpp"

#include <array>
#include <unordered_set>

namespace core {

namespace {

constexpr wchar_t kAsciiUpperA = L'A';
constexpr wchar_t kAsciiUpperZ = L'Z';
constexpr wchar_t kAsciiLowerA = L'a';
constexpr wchar_t kForwardSlash = L'/';
constexpr wchar_t kBackslash = L'\\';

constexpr std::wstring_view kUwpFrameHostProcessName = L"applicationframehost.exe";
constexpr std::wstring_view kConsoleHostProcessName = L"conhost.exe";
constexpr std::wstring_view kFileExplorerCabinetClass = L"cabinetwclass";
constexpr std::wstring_view kFileExplorerExploreClass = L"explorewclass";

constexpr std::array<std::wstring_view, 8> kDiskFreezeTokens = {
    L"deepfreeze", L"frzstate", L"shadowdefender", L"toolwiztimefreeze",
    L"timefreeze", L"rebootrestorerx", L"rollbackrx", L"drivevaccine"
};

constexpr std::array<std::wstring_view, 13> kDiskFreezePathMarkers = {
    L"\\faronics\\", L"\\deep freeze", L"\\deepfreeze",
    L"\\shadow defender", L"\\shadowdefender", L"\\toolwiz time freeze",
    L"\\toolwiztimefreeze", L"\\reboot restore rx", L"\\rollback rx",
    L"\\drive vaccine", L"\\returnil", L"\\shadowuser", L"\\comodo time machine"
};

constexpr std::array<std::wstring_view, 6> kWindowsSystemPathMarkers = {
    L"\\windows\\system32\\",
    L"\\windows\\syswow64\\",
    L"\\windows\\systemapps\\",
    L"\\windows\\winsxs\\",
    L"\\windows\\immersivecontrolpanel\\",
    L"\\windows\\servicing\\"
};

std::wstring normalizeWindowsPath(std::wstring_view input) {
    std::wstring normalized;
    normalized.reserve(input.size());

    for (wchar_t character : input) {
        if (character == kForwardSlash) {
            normalized.push_back(kBackslash);
        } else if (character >= kAsciiUpperA && character <= kAsciiUpperZ) {
            normalized.push_back(static_cast<wchar_t>(character - kAsciiUpperA + kAsciiLowerA));
        } else {
            normalized.push_back(character);
        }
    }

    return normalized;
}

const std::unordered_set<std::wstring>& diskFreezeExecutableAllowlist() {
    static const std::unordered_set<std::wstring> kDiskFreezeExecutables = {
        // Faronics Deep Freeze (Standard, Enterprise, Server, Workstation Agent)
        L"frzstate2k.exe", L"dfserv.exe", L"dfservex.exe", L"df5serv.exe",
        L"df6serv.exe", L"df7serv.exe", L"df8serv.exe", L"df9serv.exe",
        L"dfrgui.exe", L"dfconsole.exe", L"dfentconsole.exe", L"dfworkstation.exe",
        L"dfmanager.exe", L"dfupdate.exe", L"dfagent.exe", L"dfhelper.exe",
        L"dflauncher.exe", L"dfnotifier.exe", L"dftray.exe", L"faronics_agent.exe",
        L"fwagent.exe", L"fwsvc.exe", L"fwaagent.exe", L"persi0.exe",
        // Shadow Defender
        L"shadowdefender.exe", L"defenderdaemon.exe", L"sdtray.exe",
        L"sdhelper.exe", L"sdservice.exe", L"sdconsole.exe", L"sdgui.exe",
        // Toolwiz Time Freeze
        L"toolwiztimefreeze.exe", L"timefreeze.exe", L"twtf.exe",
        L"twtfsvc.exe", L"twtimefreeze.exe", L"toolwiztf.exe",
        // Horizon DataSys (Reboot Restore Rx, RollBack Rx, Drive Vaccine)
        L"shdtray.exe", L"shdserv.exe", L"shdcmd.exe", L"shdconsole.exe",
        L"shdman.exe", L"shdclient.exe", L"rebootrestorerx.exe", L"rollbackrx.exe",
        L"drivevaccine.exe", L"rxtray.exe", L"rxsrv.exe",
        // Returnil System Safe / Virtual System
        L"rvssvc.exe", L"rvstray.exe", L"returnil.exe", L"rssafe.exe", L"rsstray.exe",
        // ShadowUser / ShadowSurfer
        L"shadowuser.exe", L"shadowservice.exe", L"shadowtray.exe", L"shadowsurfer.exe",
        // Comodo Time Machine
        L"ctm.exe", L"ctmtray.exe", L"ctmservice.exe", L"ctmconsole.exe",
        // CleanSlate
        L"cleanslate.exe", L"csservice.exe", L"cstray.exe"
    };

    return kDiskFreezeExecutables;
}

bool matchesDiskFreezeImageName(std::wstring_view loweredImageName) {
    if (loweredImageName.empty()) {
        return false;
    }

    const auto& allowlist = diskFreezeExecutableAllowlist();
    if (allowlist.find(std::wstring(loweredImageName)) != allowlist.end()) {
        return true;
    }

    for (std::wstring_view token : kDiskFreezeTokens) {
        if (loweredImageName.find(token) != std::wstring_view::npos) {
            return true;
        }
    }

    return false;
}

bool matchesDiskFreezePath(std::wstring_view executablePath) {
    if (executablePath.empty()) {
        return false;
    }

    const std::wstring normalizedPath = normalizeWindowsPath(executablePath);

    for (std::wstring_view marker : kDiskFreezePathMarkers) {
        if (normalizedPath.find(marker) != std::wstring::npos) {
            return true;
        }
    }

    return false;
}

}  // namespace

std::wstring toLowerAscii(std::wstring_view input) {
    std::wstring lowered;
    lowered.reserve(input.size());

    for (wchar_t character : input) {
        if (character >= kAsciiUpperA && character <= kAsciiUpperZ) {
            lowered.push_back(static_cast<wchar_t>(character - kAsciiUpperA + kAsciiLowerA));
        } else {
            lowered.push_back(character);
        }
    }

    return lowered;
}

bool isProtectedSystemProcess(std::wstring_view imageName) {
    static const std::unordered_set<std::wstring> kProtected = {
        L"system", L"system idle process", L"registry", L"memory compression",
        L"ntoskrnl.exe", L"smss.exe", L"csrss.exe", L"wininit.exe", L"winlogon.exe",
        L"services.exe", L"lsass.exe", L"lsaiso.exe", L"svchost.exe", L"dwm.exe",
        L"explorer.exe", L"fontdrvhost.exe", L"sihost.exe", L"taskhostw.exe",
        L"ctfmon.exe", L"runtimebroker.exe", L"shellexperiencehost.exe",
        L"startmenuexperiencehost.exe", L"searchhost.exe", L"searchapp.exe",
        L"searchui.exe", L"textinputhost.exe", L"tabtip.exe", L"shellhost.exe",
        L"windowsinternal.composableshell.experiences.textinput.inputapp.exe",
        L"lockapp.exe", L"logonui.exe", L"applicationframehost.exe", L"audiodg.exe",
        L"msmpeng.exe", L"nissrv.exe", L"securityhealthservice.exe",
        L"securityhealthsystray.exe", L"securityhealthhost.exe",
        L"systemsettingsbroker.exe", L"credentialuibroker.exe", L"useroobebroker.exe",
        L"pickerhost.exe", L"backgroundtaskhost.exe", L"dashost.exe", L"spoolsv.exe",
        L"wlanext.exe", L"wudfhost.exe", L"dllhost.exe", L"widgetservice.exe",
        L"widgets.exe", L"widgetboard.exe", L"crossdeviceresume.exe",
        L"crossdeviceservice.exe", L"smartscreen.exe", L"consent.exe",
        L"comppkgsrv.exe", L"dataexchangehost.exe", L"musnotifyicon.exe",
        L"rdpclip.exe", L"splwow64.exe", L"wmiprvse.exe", L"unsecapp.exe",
        L"prevhost.exe", L"speechruntime.exe", L"chsime.exe", L"imejpmgr.exe",
        L"chxsmartscreen.exe", L"chxreadingstringime.exe",
        L"locationnotificationwindows.exe"
    };

    return kProtected.find(toLowerAscii(imageName)) != kProtected.end();
}

bool isProtectedDiskFreezeProcess(
    std::wstring_view imageName,
    std::wstring_view executablePath) {
    if (matchesDiskFreezeImageName(toLowerAscii(imageName))) {
        return true;
    }

    return matchesDiskFreezePath(executablePath);
}

bool isProtectedWindowsSystemPath(std::wstring_view executablePath) {
    if (executablePath.empty()) {
        return false;
    }

    const std::wstring normalizedPath = normalizeWindowsPath(executablePath);

    for (std::wstring_view marker : kWindowsSystemPathMarkers) {
        if (normalizedPath.find(marker) != std::wstring::npos) {
            return true;
        }
    }

    return false;
}

bool isGenericHostProcess(std::wstring_view imageName) {
    static const std::unordered_set<std::wstring> kGenericHosts = {
        L"explorer.exe", L"svchost.exe", L"applicationframehost.exe",
        L"conhost.exe", L"cmd.exe", L"powershell.exe", L"pwsh.exe",
        L"rundll32.exe", L"dllhost.exe", L"wscript.exe", L"cscript.exe",
        L"javaw.exe", L"java.exe", L"python.exe", L"pythonw.exe"
    };

    return kGenericHosts.find(toLowerAscii(imageName)) != kGenericHosts.end();
}

bool isUwpFrameHostProcess(std::wstring_view imageName) {
    return toLowerAscii(imageName) == kUwpFrameHostProcessName;
}

bool isConsoleHostProcess(std::wstring_view imageName) {
    return toLowerAscii(imageName) == kConsoleHostProcessName;
}

bool isShellDesktopWindowClass(std::wstring_view className) {
    static const std::unordered_set<std::wstring> kShellClasses = {
        L"progman", L"workerw", L"shell_traywnd", L"shell_secondarytraywnd",
        L"notifyiconoverflowwindow", L"edgeuiinputtopwndclass",
        L"dummy dwm listener window", L"xamlexplorerhostislandwindow",
        L"top level window for overflow xaml island", L"tasklistthumbnailwnd",
        L"shell_inputswitchtopwindow", L"multitaskingviewframe", L"foregroundstaging"
    };

    return kShellClasses.find(toLowerAscii(className)) != kShellClasses.end();
}

bool isFileExplorerFolderClass(std::wstring_view className) {
    const std::wstring lowered = toLowerAscii(className);
    return lowered == kFileExplorerCabinetClass || lowered == kFileExplorerExploreClass;
}

}  // namespace core
