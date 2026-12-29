#pragma once

#include <windows.h>
#include <objbase.h>

#include <utility>

namespace win32 {

class UniqueHandle {
public:
    UniqueHandle() noexcept = default;
    explicit UniqueHandle(HANDLE handle) noexcept : handle_(handle) {}

    ~UniqueHandle() noexcept { reset(); }

    UniqueHandle(const UniqueHandle&) = delete;
    UniqueHandle& operator=(const UniqueHandle&) = delete;

    UniqueHandle(UniqueHandle&& other) noexcept : handle_(other.release()) {}

    UniqueHandle& operator=(UniqueHandle&& other) noexcept {
        if (this != &other) {
            reset(other.release());
        }
        return *this;
    }

    HANDLE get() const noexcept { return handle_; }
    bool valid() const noexcept {
        return handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE;
    }

    HANDLE release() noexcept {
        HANDLE tmp = handle_;
        handle_ = nullptr;
        return tmp;
    }

    void reset(HANDLE handle = nullptr) noexcept {
        if (valid()) {
            CloseHandle(handle_);
        }
        handle_ = handle;
    }

private:
    HANDLE handle_ = nullptr;
};

class UniqueScreenDc {
public:
    explicit UniqueScreenDc(HWND hwnd = nullptr) noexcept
        : hwnd_(hwnd), dc_(GetDC(hwnd)) {}

    ~UniqueScreenDc() noexcept {
        if (dc_ != nullptr) {
            ReleaseDC(hwnd_, dc_);
        }
    }

    UniqueScreenDc(const UniqueScreenDc&) = delete;
    UniqueScreenDc& operator=(const UniqueScreenDc&) = delete;

    HDC get() const noexcept { return dc_; }
    bool valid() const noexcept { return dc_ != nullptr; }

private:
    HWND hwnd_ = nullptr;
    HDC dc_ = nullptr;
};

class UniqueMemoryDc {
public:
    explicit UniqueMemoryDc(HDC compatibleWith) noexcept
        : dc_(CreateCompatibleDC(compatibleWith)) {}

    ~UniqueMemoryDc() noexcept {
        if (dc_ != nullptr) {
            DeleteDC(dc_);
        }
    }

    UniqueMemoryDc(const UniqueMemoryDc&) = delete;
    UniqueMemoryDc& operator=(const UniqueMemoryDc&) = delete;

    HDC get() const noexcept { return dc_; }
    bool valid() const noexcept { return dc_ != nullptr; }

private:
    HDC dc_ = nullptr;
};

class UniqueBitmap {
public:
    explicit UniqueBitmap(HBITMAP bitmap = nullptr) noexcept : bitmap_(bitmap) {}

    ~UniqueBitmap() noexcept {
        if (bitmap_ != nullptr) {
            DeleteObject(bitmap_);
        }
    }

    UniqueBitmap(const UniqueBitmap&) = delete;
    UniqueBitmap& operator=(const UniqueBitmap&) = delete;

    HBITMAP get() const noexcept { return bitmap_; }
    bool valid() const noexcept { return bitmap_ != nullptr; }

private:
    HBITMAP bitmap_ = nullptr;
};

class UniqueHook {
public:
    UniqueHook() noexcept = default;
    explicit UniqueHook(HHOOK hook) noexcept : hook_(hook) {}

    ~UniqueHook() noexcept { reset(); }

    UniqueHook(const UniqueHook&) = delete;
    UniqueHook& operator=(const UniqueHook&) = delete;

    HHOOK get() const noexcept { return hook_; }
    bool valid() const noexcept { return hook_ != nullptr; }

    void reset(HHOOK hook = nullptr) noexcept {
        if (hook_ != nullptr) {
            UnhookWindowsHookEx(hook_);
        }
        hook_ = hook;
    }

private:
    HHOOK hook_ = nullptr;
};

template <typename T>
class ComPtr {
public:
    ComPtr() noexcept = default;
    ~ComPtr() noexcept { reset(); }

    ComPtr(const ComPtr&) = delete;
    ComPtr& operator=(const ComPtr&) = delete;

    T* get() const noexcept { return ptr_; }
    T* operator->() const noexcept { return ptr_; }
    T** put() noexcept {
        reset();
        return &ptr_;
    }
    bool valid() const noexcept { return ptr_ != nullptr; }

    void reset(T* ptr = nullptr) noexcept {
        if (ptr_ != nullptr) {
            ptr_->Release();
        }
        ptr_ = ptr;
    }

private:
    T* ptr_ = nullptr;
};

template <typename T>
class CoTaskMemPtr {
public:
    CoTaskMemPtr() noexcept = default;
    ~CoTaskMemPtr() noexcept { reset(); }

    CoTaskMemPtr(const CoTaskMemPtr&) = delete;
    CoTaskMemPtr& operator=(const CoTaskMemPtr&) = delete;

    T* get() const noexcept { return ptr_; }
    T** put() noexcept {
        reset();
        return &ptr_;
    }

    void reset(T* ptr = nullptr) noexcept {
        if (ptr_ != nullptr) {
            CoTaskMemFree(ptr_);
        }
        ptr_ = ptr;
    }

private:
    T* ptr_ = nullptr;
};

class ComInitializer {
public:
    explicit ComInitializer(DWORD coInit = COINIT_APARTMENTTHREADED) noexcept {
        HRESULT hr = CoInitializeEx(nullptr, coInit);
        initialized_ = SUCCEEDED(hr);
    }

    ~ComInitializer() noexcept {
        if (initialized_) {
            CoUninitialize();
        }
    }

    ComInitializer(const ComInitializer&) = delete;
    ComInitializer& operator=(const ComInitializer&) = delete;

    bool initialized() const noexcept { return initialized_; }

private:
    bool initialized_ = false;
};

}  // namespace win32
