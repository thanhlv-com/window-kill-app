#include "core/protected_processes.hpp"

#include <unordered_set>

namespace core {

std::wstring toLowerAscii(std::wstring_view input) {
    std::wstring out;
    out.reserve(input.size());
    for (wchar_t ch : input) {
        if (ch >= L'A' && ch <= L'Z') {
            out.push_back(static_cast<wchar_t>(ch - L'A' + L'a'));
        } else {
            out.push_back(ch);
        }
    }
    return out;
}

bool isProtectedSystemProcess(std::wstring_view imageName) {
    static const std::unordered_set<std::wstring> kProtected = {
        L"system",
        L"system idle process",
        L"registry",
        L"memory compression",
        L"ntoskrnl.exe",
        L"smss.exe",
        L"csrss.exe",
        L"wininit.exe",
        L"winlogon.exe",
        L"services.exe",
        L"lsass.exe",
        L"lsaiso.exe",
        L"svchost.exe",
        L"dwm.exe",
        L"explorer.exe",
        L"fontdrvhost.exe",
        L"sihost.exe",
        L"taskhostw.exe",
        L"ctfmon.exe",
        L"runtimebroker.exe",
        L"shellexperiencehost.exe",
        L"startmenuexperiencehost.exe",
        L"searchhost.exe",
        L"searchapp.exe",
        L"searchui.exe",
        L"textinputhost.exe",
        L"windowsinternal.composableshell.experiences.textinput.inputapp.exe",
        L"tabtip.exe",
        L"shellhost.exe",
        L"lockapp.exe",
        L"logonui.exe",
        L"applicationframehost.exe",
        L"audiodg.exe",
        L"msmpeng.exe",
        L"nissrv.exe",
        L"securityhealthservice.exe",
        L"securityhealthsystray.exe",
        L"securityhealthhost.exe",
        L"systemsettingsbroker.exe",
        L"credentialuibroker.exe",
        L"useroobebroker.exe",
        L"pickerhost.exe",
        L"backgroundtaskhost.exe",
        L"dashost.exe",
        L"spoolsv.exe",
        L"wlanext.exe",
        L"wudfhost.exe",
        L"dllhost.exe",
        L"widgetservice.exe",
        L"widgets.exe",
        L"widgetboard.exe",
        L"crossdeviceresume.exe",
        L"crossdeviceservice.exe",
        L"smartscreen.exe",
        L"consent.exe"
    };

    const std::wstring lowered = toLowerAscii(imageName);
    return kProtected.find(lowered) != kProtected.end();
}

bool isGenericHostProcess(std::wstring_view imageName) {
    static const std::unordered_set<std::wstring> kGenericHosts = {
        L"explorer.exe",
        L"svchost.exe",
        L"applicationframehost.exe",
        L"conhost.exe",
        L"cmd.exe",
        L"powershell.exe",
        L"pwsh.exe",
        L"rundll32.exe",
        L"dllhost.exe",
        L"wscript.exe",
        L"cscript.exe",
        L"javaw.exe",
        L"java.exe",
        L"python.exe",
        L"pythonw.exe"
    };

    const std::wstring lowered = toLowerAscii(imageName);
    return kGenericHosts.find(lowered) != kGenericHosts.end();
}

bool isUwpFrameHostProcess(std::wstring_view imageName) {
    return toLowerAscii(imageName) == L"applicationframehost.exe";
}

bool isShellDesktopWindowClass(std::wstring_view className) {
    static const std::unordered_set<std::wstring> kShellClasses = {
        L"progman",
        L"workerw",
        L"shell_traywnd",
        L"shell_secondarytraywnd",
        L"notifyiconoverflowwindow",
        L"edgeuiinputtopwndclass",
        L"dummy dwm listener window",
        L"xamlexplorerhostislandwindow",
        L"top level window for overflow xaml island",
        L"tasklistthumbnailwnd",
        L"shell_inputswitchtopwindow",
        L"multitaskingviewframe",
        L"foregroundstaging"
    };

    const std::wstring lowered = toLowerAscii(className);
    return kShellClasses.find(lowered) != kShellClasses.end();
}

bool isFileExplorerFolderClass(std::wstring_view className) {
    const std::wstring lowered = toLowerAscii(className);
    return lowered == L"cabinetwclass" || lowered == L"explorewclass";
}

}  // namespace core
