#include "win32/screenshot_capture.hpp"

#include <windows.h>
#include <knownfolders.h>
#include <shlobj.h>
#include <wincodec.h>

#include <string>

#include "core/screenshot_naming.hpp"
#include "win32/raii_handles.hpp"

namespace win32 {

namespace {

std::wstring resolveDesktopImageDirectory() {
    CoTaskMemPtr<wchar_t> desktopPath;
    if (FAILED(SHGetKnownFolderPath(
            FOLDERID_Desktop,
            KF_FLAG_DEFAULT,
            nullptr,
            desktopPath.put())) ||
        desktopPath.get() == nullptr) {
        return {};
    }

    std::wstring dir(desktopPath.get());
    if (!dir.empty() && dir.back() != L'\\' && dir.back() != L'/') {
        dir.push_back(L'\\');
    }
    dir += L"image";
    return dir;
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

bool captureScreenshotToDesktopImage() noexcept {
    try {
        const std::wstring imageDir = resolveDesktopImageDirectory();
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
