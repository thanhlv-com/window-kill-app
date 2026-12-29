#include "win32/screenshot_capture.hpp"

#include <windows.h>
#include <knownfolders.h>
#include <shlobj.h>
#include <wincodec.h>

#include <cstdint>
#include <string>
#include <vector>

#include "core/capture_destination.hpp"
#include "core/screenshot_naming.hpp"
#include "win32/raii_handles.hpp"

namespace win32 {

namespace {

std::wstring resolveKnownDesktopForToken(HANDLE token) {
    CoTaskMemPtr<wchar_t> desktopPath;
    if (FAILED(SHGetKnownFolderPath(
            FOLDERID_Desktop,
            KF_FLAG_DEFAULT,
            token,
            desktopPath.put())) ||
        desktopPath.get() == nullptr) {
        return {};
    }

    return std::wstring(desktopPath.get());
}

bool readTokenUserBuffer(HANDLE token, std::vector<uint8_t>& buffer) {
    DWORD needed = 0;
    GetTokenInformation(token, TokenUser, nullptr, 0, &needed);
    if (needed == 0 || GetLastError() != ERROR_INSUFFICIENT_BUFFER) {
        return false;
    }

    buffer.resize(needed);
    return GetTokenInformation(token, TokenUser, buffer.data(), needed, &needed) != FALSE;
}

bool inspectInteractiveShellDesktop(
    bool& isCrossAccountElevation,
    std::wstring& shellUserDesktopDir) {
    isCrossAccountElevation = false;
    shellUserDesktopDir.clear();

    HWND shellHwnd = GetShellWindow();
    if (shellHwnd == nullptr) {
        return false;
    }

    DWORD shellPid = 0;
    GetWindowThreadProcessId(shellHwnd, &shellPid);
    if (shellPid == 0) {
        return false;
    }

    UniqueHandle shellProc(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, shellPid));
    if (!shellProc.valid()) {
        return false;
    }

    HANDLE rawShellToken = nullptr;
    if (OpenProcessToken(
            shellProc.get(),
            TOKEN_QUERY | TOKEN_DUPLICATE,
            &rawShellToken) == FALSE) {
        return false;
    }
    UniqueHandle shellToken(rawShellToken);

    HANDLE rawSelfToken = nullptr;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &rawSelfToken) == FALSE) {
        return false;
    }
    UniqueHandle selfToken(rawSelfToken);

    std::vector<uint8_t> shellUserBuf;
    std::vector<uint8_t> selfUserBuf;
    if (!readTokenUserBuffer(shellToken.get(), shellUserBuf) ||
        !readTokenUserBuffer(selfToken.get(), selfUserBuf)) {
        return false;
    }

    const auto* shellUser = reinterpret_cast<const TOKEN_USER*>(shellUserBuf.data());
    const auto* selfUser = reinterpret_cast<const TOKEN_USER*>(selfUserBuf.data());
    if (EqualSid(shellUser->User.Sid, selfUser->User.Sid) != FALSE) {
        return true;
    }

    isCrossAccountElevation = true;

    HANDLE rawImpToken = nullptr;
    if (DuplicateTokenEx(
            shellToken.get(),
            TOKEN_QUERY | TOKEN_IMPERSONATE,
            nullptr,
            SecurityImpersonation,
            TokenImpersonation,
            &rawImpToken) == FALSE) {
        return true;
    }
    UniqueHandle impToken(rawImpToken);

    shellUserDesktopDir = resolveKnownDesktopForToken(impToken.get());
    return true;
}

std::wstring resolveDesktopImageDirectory(std::wstring_view forwardedDesktopDir) {
    core::CaptureDestinationContext ctx{};
    ctx.forwardedDesktopDir = std::wstring(forwardedDesktopDir);

    if (ctx.forwardedDesktopDir.empty()) {
        inspectInteractiveShellDesktop(ctx.isCrossAccountElevation, ctx.shellUserDesktopDir);
        if (!ctx.isCrossAccountElevation) {
            ctx.currentProcessDesktopDir = resolveCurrentUserDesktopDirectory();
        }
    }

    return core::resolveCaptureImageDirectory(ctx);
}

bool ensureDirectoryExists(const std::wstring& dir) noexcept {
    if (dir.empty()) {
        return false;
    }
    const int result = SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr);
    return result == ERROR_SUCCESS ||
           result == ERROR_ALREADY_EXISTS ||
           result == ERROR_FILE_EXISTS;
}

bool fileExists(const std::wstring& fullPath) noexcept {
    return GetFileAttributesW(fullPath.c_str()) != INVALID_FILE_ATTRIBUTES;
}

bool saveBitmapAsPng(HBITMAP bitmap, UINT width, UINT height, const std::wstring& fullPath) noexcept {
    ComPtr<IWICImagingFactory> factory;
    if (FAILED(CoCreateInstance(
            CLSID_WICImagingFactory,
            nullptr,
            CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(factory.put())))) {
        return false;
    }

    ComPtr<IWICBitmap> wicBitmap;
    if (FAILED(factory->CreateBitmapFromHBITMAP(
            bitmap,
            nullptr,
            WICBitmapIgnoreAlpha,
            wicBitmap.put()))) {
        return false;
    }

    ComPtr<IWICStream> stream;
    if (FAILED(factory->CreateStream(stream.put()))) {
        return false;
    }
    if (FAILED(stream->InitializeFromFilename(fullPath.c_str(), GENERIC_WRITE))) {
        return false;
    }

    ComPtr<IWICBitmapEncoder> encoder;
    if (FAILED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, encoder.put()))) {
        return false;
    }
    if (FAILED(encoder->Initialize(stream.get(), WICBitmapEncoderNoCache))) {
        return false;
    }

    ComPtr<IWICBitmapFrameEncode> frame;
    if (FAILED(encoder->CreateNewFrame(frame.put(), nullptr))) {
        return false;
    }
    if (FAILED(frame->Initialize(nullptr))) {
        return false;
    }
    if (FAILED(frame->SetSize(width, height))) {
        return false;
    }

    WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;
    if (FAILED(frame->SetPixelFormat(&format))) {
        return false;
    }
    if (FAILED(frame->WriteSource(wicBitmap.get(), nullptr))) {
        return false;
    }
    if (FAILED(frame->Commit())) {
        return false;
    }
    if (FAILED(encoder->Commit())) {
        return false;
    }

    return true;
}

}  // namespace

std::wstring resolveCurrentUserDesktopDirectory() {
    return resolveKnownDesktopForToken(nullptr);
}

bool captureScreenshotToDesktopImage(std::wstring_view forwardedDesktopDir) noexcept {
    try {
        const std::wstring imageDir = resolveDesktopImageDirectory(forwardedDesktopDir);
        if (!ensureDirectoryExists(imageDir)) {
            return false;
        }

        const int vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
        const int vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
        const int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
        const int vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
        if (vw <= 0 || vh <= 0) {
            return false;
        }

        UniqueScreenDc screenDc(nullptr);
        if (!screenDc.valid()) {
            return false;
        }

        UniqueMemoryDc memDc(screenDc.get());
        if (!memDc.valid()) {
            return false;
        }

        UniqueBitmap bitmap(CreateCompatibleBitmap(screenDc.get(), vw, vh));
        if (!bitmap.valid()) {
            return false;
        }

        HGDIOBJ previousObj = SelectObject(memDc.get(), bitmap.get());
        const BOOL copied = BitBlt(
            memDc.get(),
            0,
            0,
            vw,
            vh,
            screenDc.get(),
            vx,
            vy,
            SRCCOPY | CAPTUREBLT);
        SelectObject(memDc.get(), previousObj);

        if (copied == FALSE) {
            return false;
        }

        SYSTEMTIME st{};
        GetLocalTime(&st);

        core::LocalTimestamp ts{};
        ts.year = st.wYear;
        ts.month = st.wMonth;
        ts.day = st.wDay;
        ts.hour = st.wHour;
        ts.minute = st.wMinute;
        ts.second = st.wSecond;
        ts.millisecond = st.wMilliseconds;

        const std::wstring filename = core::buildUniqueScreenshotFilename(
            ts,
            [&imageDir](const std::wstring& candidate) {
                return fileExists(imageDir + L"\\" + candidate);
            });

        if (filename.empty()) {
            return false;
        }

        const std::wstring fullPath = imageDir + L"\\" + filename;
        return saveBitmapAsPng(
            bitmap.get(),
            static_cast<UINT>(vw),
            static_cast<UINT>(vh),
            fullPath);
    } catch (...) {
        return false;
    }
}

}  // namespace win32
