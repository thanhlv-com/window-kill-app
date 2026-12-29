#include "win32/capture/screenshot_capture.hpp"

#include <windows.h>
#include <shlobj.h>

#include <string>

#include "core/screenshot_naming.hpp"
#include "win32/capture/desktop_resolver.hpp"
#include "win32/capture/wic_png_writer.hpp"
#include "win32/system/gdi_handles.hpp"

namespace win32 {

namespace {

constexpr wchar_t kPathSeparator = L'\\';

struct VirtualScreenBounds {
    int left = 0;
    int top = 0;
    int width = 0;
    int height = 0;
};

VirtualScreenBounds readVirtualScreenBounds() noexcept {
    VirtualScreenBounds bounds{};
    bounds.left = GetSystemMetrics(SM_XVIRTUALSCREEN);
    bounds.top = GetSystemMetrics(SM_YVIRTUALSCREEN);
    bounds.width = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    bounds.height = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    return bounds;
}

bool ensureDirectoryExists(const std::wstring& directoryPath) noexcept {
    if (directoryPath.empty()) {
        return false;
    }

    const int result = SHCreateDirectoryExW(nullptr, directoryPath.c_str(), nullptr);
    return result == ERROR_SUCCESS ||
           result == ERROR_ALREADY_EXISTS ||
           result == ERROR_FILE_EXISTS;
}

bool fileExists(const std::wstring& fullPath) noexcept {
    return GetFileAttributesW(fullPath.c_str()) != INVALID_FILE_ATTRIBUTES;
}

core::LocalTimestamp readLocalTimestamp() noexcept {
    SYSTEMTIME localTime{};
    GetLocalTime(&localTime);

    core::LocalTimestamp timestamp{};
    timestamp.year = localTime.wYear;
    timestamp.month = localTime.wMonth;
    timestamp.day = localTime.wDay;
    timestamp.hour = localTime.wHour;
    timestamp.minute = localTime.wMinute;
    timestamp.second = localTime.wSecond;
    timestamp.millisecond = localTime.wMilliseconds;
    return timestamp;
}

UniqueBitmap captureVirtualScreenBitmap(const VirtualScreenBounds& bounds) noexcept {
    UniqueScreenDc screenDc(nullptr);
    if (!screenDc.valid()) {
        return UniqueBitmap{};
    }

    UniqueMemoryDc memoryDc(screenDc.get());
    if (!memoryDc.valid()) {
        return UniqueBitmap{};
    }

    UniqueBitmap bitmap(CreateCompatibleBitmap(screenDc.get(), bounds.width, bounds.height));
    if (!bitmap.valid()) {
        return UniqueBitmap{};
    }

    ScopedGdiSelection bitmapSelection(memoryDc.get(), bitmap.get());
    if (!bitmapSelection.valid()) {
        return UniqueBitmap{};
    }

    const BOOL copied = BitBlt(
        memoryDc.get(),
        0,
        0,
        bounds.width,
        bounds.height,
        screenDc.get(),
        bounds.left,
        bounds.top,
        SRCCOPY | CAPTUREBLT);
    if (copied == FALSE) {
        return UniqueBitmap{};
    }

    return bitmap;
}

std::wstring buildScreenshotOutputPath(const std::wstring& imageDir) {
    const core::LocalTimestamp timestamp = readLocalTimestamp();
    const std::wstring filename = core::buildUniqueScreenshotFilename(
        timestamp,
        [&imageDir](const std::wstring& candidate) {
            return fileExists(imageDir + kPathSeparator + candidate);
        });
    if (filename.empty()) {
        return {};
    }

    return imageDir + kPathSeparator + filename;
}

}  // namespace

bool captureScreenshotToDesktopImage(std::wstring_view forwardedDesktopDir) noexcept {
    try {
        const std::wstring imageDir = resolveDesktopImageDirectory(forwardedDesktopDir);
        if (!ensureDirectoryExists(imageDir)) {
            return false;
        }

        const VirtualScreenBounds bounds = readVirtualScreenBounds();
        if (bounds.width <= 0 || bounds.height <= 0) {
            return false;
        }

        UniqueBitmap bitmap = captureVirtualScreenBitmap(bounds);
        if (!bitmap.valid()) {
            return false;
        }

        const std::wstring fullPath = buildScreenshotOutputPath(imageDir);
        if (fullPath.empty()) {
            return false;
        }

        const BitmapSurface surface{
            bitmap.get(),
            static_cast<UINT>(bounds.width),
            static_cast<UINT>(bounds.height)
        };
        return saveBitmapAsPng(surface, fullPath);
    } catch (...) {
        // Constitution III: Stealth utility must never emit UI popups or propagate exceptions.
        return false;
    }
}

}  // namespace win32
