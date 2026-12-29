#include "win32/elevation.hpp"

#include <windows.h>
#include <shellapi.h>

#include <cwchar>
#include <string>
#include <vector>

#include "core/capture_destination.hpp"
#include "win32/raii_handles.hpp"

namespace win32 {

namespace {

std::wstring getCurrentExecutablePath() {
    std::vector<wchar_t> buffer(MAX_PATH, L'\0');
    while (buffer.size() <= 32768) {
        const DWORD copied = GetModuleFileNameW(
            nullptr,
            buffer.data(),
            static_cast<DWORD>(buffer.size()));
        if (copied == 0) {
            return {};
        }
        if (copied < buffer.size() - 1) {
            return std::wstring(buffer.data(), copied);
        }
        buffer.resize(buffer.size() * 2, L'\0');
    }
    return {};
}

}  // namespace

bool isProcessElevated() noexcept {
    HANDLE rawToken = nullptr;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &rawToken) == FALSE) {
        return false;
    }
    UniqueHandle token(rawToken);

    TOKEN_ELEVATION elevation{};
    DWORD size = 0;
    if (GetTokenInformation(
            token.get(),
            TokenElevation,
            &elevation,
            sizeof(elevation),
            &size) == FALSE) {
        return false;
    }

    return elevation.TokenIsElevated != 0;
}

bool hasNoElevateArg() noexcept {
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv == nullptr) {
        return false;
    }

    bool found = false;
    for (int i = 1; i < argc; ++i) {
        if (std::wcscmp(argv[i], kNoElevateArg) == 0) {
            found = true;
            break;
        }
    }

    LocalFree(argv);
    return found;
}

std::wstring getDesktopDirArg() {
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv == nullptr) {
        return {};
    }

    std::wstring result;
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::wcscmp(argv[i], kDesktopDirArg) == 0) {
            result = argv[i + 1];
            break;
        }
    }

    LocalFree(argv);
    return result;
}

bool requestSelfElevation(std::wstring_view desktopDir) noexcept {
    try {
        const std::wstring exePath = getCurrentExecutablePath();
        if (exePath.empty()) {
            return false;
        }

        std::wstring parameters(kNoElevateArg);
        if (!desktopDir.empty()) {
            parameters.push_back(L' ');
            parameters += kDesktopDirArg;
            parameters.push_back(L' ');
            parameters += core::quoteWin32CommandLineArg(desktopDir);
        }

        SHELLEXECUTEINFOW sei{};
        sei.cbSize = sizeof(SHELLEXECUTEINFOW);
        sei.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_NOASYNC;
        sei.lpVerb = L"runas";
        sei.lpFile = exePath.c_str();
        sei.lpParameters = parameters.c_str();
        sei.nShow = SW_HIDE;

        return ShellExecuteExW(&sei) != FALSE;
    } catch (...) {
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

    LUID luid{};
    if (LookupPrivilegeValueW(nullptr, SE_DEBUG_NAME, &luid) == FALSE) {
        return false;
    }

    TOKEN_PRIVILEGES tp{};
    tp.PrivilegeCount = 1;
    tp.Privileges[0].Luid = luid;
    tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;

    if (AdjustTokenPrivileges(
            token.get(),
            FALSE,
            &tp,
            sizeof(tp),
            nullptr,
            nullptr) == FALSE) {
        return false;
    }

    return GetLastError() == ERROR_SUCCESS;
}

}  // namespace win32
