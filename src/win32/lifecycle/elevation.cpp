#include "win32/lifecycle/elevation.hpp"

#include <windows.h>
#include <shellapi.h>

#include <cwchar>

#include "core/capture_destination.hpp"
#include "win32/system/executable_path.hpp"
#include "win32/system/raii_handles.hpp"

namespace win32 {

namespace {

constexpr wchar_t kRunAsVerb[] = L"runas";
constexpr wchar_t kArgumentSeparator = L' ';

}  // namespace

bool isProcessElevated() noexcept {
    HANDLE rawToken = nullptr;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &rawToken) == FALSE) {
        return false;
    }

    UniqueHandle token(rawToken);
    TOKEN_ELEVATION elevation{};
    DWORD returnedBytes = 0;
    if (GetTokenInformation(
            token.get(),
            TokenElevation,
            &elevation,
            sizeof(elevation),
            &returnedBytes) == FALSE) {
        return false;
    }

    return elevation.TokenIsElevated != 0;
}

bool hasNoElevateArg() noexcept {
    int argumentCount = 0;
    LPWSTR* argumentValues = CommandLineToArgvW(GetCommandLineW(), &argumentCount);
    if (argumentValues == nullptr) {
        return false;
    }

    UniqueLocalMem argumentGuard(argumentValues);
    for (int index = 1; index < argumentCount; ++index) {
        if (std::wcscmp(argumentValues[index], kNoElevateArg) == 0) {
            return true;
        }
    }

    return false;
}

std::wstring getDesktopDirArg() {
    int argumentCount = 0;
    LPWSTR* argumentValues = CommandLineToArgvW(GetCommandLineW(), &argumentCount);
    if (argumentValues == nullptr) {
        return {};
    }

    UniqueLocalMem argumentGuard(argumentValues);
    for (int index = 1; index + 1 < argumentCount; ++index) {
        if (std::wcscmp(argumentValues[index], kDesktopDirArg) == 0) {
            return std::wstring(argumentValues[index + 1]);
        }
    }

    return {};
}

bool requestSelfElevation(std::wstring_view desktopDir) noexcept {
    try {
        const std::wstring executablePath = getCurrentExecutablePath();
        if (executablePath.empty()) {
            return false;
        }

        std::wstring parameters(kNoElevateArg);
        if (!desktopDir.empty()) {
            parameters.push_back(kArgumentSeparator);
            parameters += kDesktopDirArg;
            parameters.push_back(kArgumentSeparator);
            parameters += core::quoteWin32CommandLineArg(desktopDir);
        }

        SHELLEXECUTEINFOW executeInfo{};
        executeInfo.cbSize = sizeof(SHELLEXECUTEINFOW);
        executeInfo.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_NOASYNC;
        executeInfo.lpVerb = kRunAsVerb;
        executeInfo.lpFile = executablePath.c_str();
        executeInfo.lpParameters = parameters.c_str();
        executeInfo.nShow = SW_HIDE;

        return ShellExecuteExW(&executeInfo) != FALSE;
    } catch (...) {
        // Constitution III: UAC request failures fall back silently to standard-user mode.
        return false;
    }
}

bool enableDebugPrivilege() noexcept {
    HANDLE rawToken = nullptr;
    if (OpenProcessToken(
            GetCurrentProcess(),
            TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY,
            &rawToken) == FALSE) {
        return false;
    }

    UniqueHandle token(rawToken);
    LUID privilegeLuid{};
    if (LookupPrivilegeValueW(nullptr, SE_DEBUG_NAME, &privilegeLuid) == FALSE) {
        return false;
    }

    TOKEN_PRIVILEGES privileges{};
    privileges.PrivilegeCount = 1;
    privileges.Privileges[0].Luid = privilegeLuid;
    privileges.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;

    if (AdjustTokenPrivileges(
            token.get(),
            FALSE,
            &privileges,
            sizeof(privileges),
            nullptr,
            nullptr) == FALSE) {
        return false;
    }

    return GetLastError() == ERROR_SUCCESS;
}

}  // namespace win32
