#include "win32/capture/desktop_resolver.hpp"

#include <windows.h>
#include <knownfolders.h>
#include <shlobj.h>

#include <cstdint>
#include <vector>

#include "core/capture_destination.hpp"
#include "win32/system/raii_handles.hpp"

namespace win32 {

namespace {

struct InteractiveShellDesktop {
    bool isCrossAccountElevation = false;
    std::wstring shellUserDesktopDir;
};

std::wstring resolveKnownDesktopForToken(HANDLE token) {
    CoTaskMemPtr<wchar_t> desktopPath;
    const HRESULT result = SHGetKnownFolderPath(
        FOLDERID_Desktop,
        KF_FLAG_DEFAULT,
        token,
        desktopPath.put());
    if (FAILED(result) || desktopPath.get() == nullptr) {
        return {};
    }

    return std::wstring(desktopPath.get());
}

bool readTokenUserBuffer(HANDLE token, std::vector<uint8_t>& buffer) {
    DWORD neededBytes = 0;
    GetTokenInformation(token, TokenUser, nullptr, 0, &neededBytes);
    if (neededBytes == 0 || GetLastError() != ERROR_INSUFFICIENT_BUFFER) {
        return false;
    }

    buffer.resize(neededBytes);
    return GetTokenInformation(
        token,
        TokenUser,
        buffer.data(),
        neededBytes,
        &neededBytes) != FALSE;
}

UniqueHandle openShellProcessToken() {
    HWND shellWindow = GetShellWindow();
    if (shellWindow == nullptr) {
        return {};
    }

    DWORD shellPid = 0;
    GetWindowThreadProcessId(shellWindow, &shellPid);
    if (shellPid == 0) {
        return {};
    }

    UniqueHandle shellProcess(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, shellPid));
    if (!shellProcess.valid()) {
        return {};
    }

    HANDLE rawShellToken = nullptr;
    if (OpenProcessToken(
            shellProcess.get(),
            TOKEN_QUERY | TOKEN_DUPLICATE,
            &rawShellToken) == FALSE) {
        return {};
    }

    return UniqueHandle(rawShellToken);
}

std::wstring resolveImpersonatedDesktopDir(HANDLE shellToken) {
    HANDLE rawImpersonationToken = nullptr;
    if (DuplicateTokenEx(
            shellToken,
            TOKEN_QUERY | TOKEN_IMPERSONATE,
            nullptr,
            SecurityImpersonation,
            TokenImpersonation,
            &rawImpersonationToken) == FALSE) {
        return {};
    }

    UniqueHandle impersonationToken(rawImpersonationToken);
    return resolveKnownDesktopForToken(impersonationToken.get());
}

InteractiveShellDesktop inspectInteractiveShellDesktop() {
    InteractiveShellDesktop outcome{};
    UniqueHandle shellToken = openShellProcessToken();
    if (!shellToken.valid()) {
        return outcome;
    }

    HANDLE rawSelfToken = nullptr;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &rawSelfToken) == FALSE) {
        return outcome;
    }

    UniqueHandle selfToken(rawSelfToken);
    std::vector<uint8_t> shellUserBuffer;
    std::vector<uint8_t> selfUserBuffer;
    if (!readTokenUserBuffer(shellToken.get(), shellUserBuffer) ||
        !readTokenUserBuffer(selfToken.get(), selfUserBuffer)) {
        return outcome;
    }

    const auto* shellUser = reinterpret_cast<const TOKEN_USER*>(shellUserBuffer.data());
    const auto* selfUser = reinterpret_cast<const TOKEN_USER*>(selfUserBuffer.data());
    if (EqualSid(shellUser->User.Sid, selfUser->User.Sid) != FALSE) {
        return outcome;
    }

    outcome.isCrossAccountElevation = true;
    outcome.shellUserDesktopDir = resolveImpersonatedDesktopDir(shellToken.get());
    return outcome;
}

}  // namespace

std::wstring resolveCurrentUserDesktopDirectory() {
    return resolveKnownDesktopForToken(nullptr);
}

std::wstring resolveDesktopImageDirectory(std::wstring_view forwardedDesktopDir) {
    core::CaptureDestinationContext context{};
    context.forwardedDesktopDir = std::wstring(forwardedDesktopDir);

    if (context.forwardedDesktopDir.empty()) {
        const InteractiveShellDesktop shellDesktop = inspectInteractiveShellDesktop();
        context.isCrossAccountElevation = shellDesktop.isCrossAccountElevation;
        context.shellUserDesktopDir = shellDesktop.shellUserDesktopDir;

        if (!context.isCrossAccountElevation) {
            context.currentProcessDesktopDir = resolveCurrentUserDesktopDirectory();
        }
    }

    return core::resolveCaptureImageDirectory(context);
}

}  // namespace win32
