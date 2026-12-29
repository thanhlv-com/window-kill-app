#pragma once

#include <windows.h>

namespace win32 {

class UniqueScreenDc {
public:
    explicit UniqueScreenDc(HWND windowHandle = nullptr) noexcept
        : windowHandle_(windowHandle), deviceContext_(GetDC(windowHandle)) {
    }

    ~UniqueScreenDc() noexcept {
        if (deviceContext_ != nullptr) {
            ReleaseDC(windowHandle_, deviceContext_);
        }
    }

    UniqueScreenDc(const UniqueScreenDc&) = delete;
    UniqueScreenDc& operator=(const UniqueScreenDc&) = delete;

    HDC get() const noexcept {
        return deviceContext_;
    }

    bool valid() const noexcept {
        return deviceContext_ != nullptr;
    }

private:
    HWND windowHandle_ = nullptr;
    HDC deviceContext_ = nullptr;
};

class UniqueMemoryDc {
public:
    explicit UniqueMemoryDc(HDC compatibleWith) noexcept
        : deviceContext_(CreateCompatibleDC(compatibleWith)) {
    }

    ~UniqueMemoryDc() noexcept {
        if (deviceContext_ != nullptr) {
            DeleteDC(deviceContext_);
        }
    }

    UniqueMemoryDc(const UniqueMemoryDc&) = delete;
    UniqueMemoryDc& operator=(const UniqueMemoryDc&) = delete;

    HDC get() const noexcept {
        return deviceContext_;
    }

    bool valid() const noexcept {
        return deviceContext_ != nullptr;
    }

private:
    HDC deviceContext_ = nullptr;
};

class UniqueBitmap {
public:
    explicit UniqueBitmap(HBITMAP bitmap = nullptr) noexcept : bitmap_(bitmap) {
    }

    ~UniqueBitmap() noexcept {
        reset();
    }

    UniqueBitmap(const UniqueBitmap&) = delete;
    UniqueBitmap& operator=(const UniqueBitmap&) = delete;

    UniqueBitmap(UniqueBitmap&& other) noexcept : bitmap_(other.release()) {
    }

    UniqueBitmap& operator=(UniqueBitmap&& other) noexcept {
        if (this != &other) {
            reset(other.release());
        }

        return *this;
    }

    HBITMAP get() const noexcept {
        return bitmap_;
    }

    bool valid() const noexcept {
        return bitmap_ != nullptr;
    }

    HBITMAP release() noexcept {
        HBITMAP releasedBitmap = bitmap_;
        bitmap_ = nullptr;
        return releasedBitmap;
    }

    void reset(HBITMAP bitmap = nullptr) noexcept {
        if (bitmap_ != nullptr) {
            DeleteObject(bitmap_);
        }

        bitmap_ = bitmap;
    }

private:
    HBITMAP bitmap_ = nullptr;
};

class ScopedGdiSelection {
public:
    ScopedGdiSelection(HDC deviceContext, HGDIOBJ object) noexcept
        : deviceContext_(deviceContext),
          previousObject_(deviceContext != nullptr ? SelectObject(deviceContext, object) : nullptr) {
    }

    ~ScopedGdiSelection() noexcept {
        if (deviceContext_ != nullptr && previousObject_ != nullptr) {
            SelectObject(deviceContext_, previousObject_);
        }
    }

    ScopedGdiSelection(const ScopedGdiSelection&) = delete;
    ScopedGdiSelection& operator=(const ScopedGdiSelection&) = delete;

    bool valid() const noexcept {
        return previousObject_ != nullptr && previousObject_ != HGDI_ERROR;
    }

private:
    HDC deviceContext_ = nullptr;
    HGDIOBJ previousObject_ = nullptr;
};

}  // namespace win32
