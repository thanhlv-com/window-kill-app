#pragma once

#include <windows.h>
#include <objbase.h>

namespace win32 {

class UniqueHandle {
public:
    UniqueHandle() noexcept = default;

    explicit UniqueHandle(HANDLE handle) noexcept : handle_(handle) {
    }

    ~UniqueHandle() noexcept {
        reset();
    }

    UniqueHandle(const UniqueHandle&) = delete;
    UniqueHandle& operator=(const UniqueHandle&) = delete;

    UniqueHandle(UniqueHandle&& other) noexcept : handle_(other.release()) {
    }

    UniqueHandle& operator=(UniqueHandle&& other) noexcept {
        if (this != &other) {
            reset(other.release());
        }

        return *this;
    }

    HANDLE get() const noexcept {
        return handle_;
    }

    bool valid() const noexcept {
        return handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE;
    }

    HANDLE release() noexcept {
        HANDLE releasedHandle = handle_;
        handle_ = nullptr;
        return releasedHandle;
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

class UniqueLocalMem {
public:
    explicit UniqueLocalMem(HLOCAL memory = nullptr) noexcept : memory_(memory) {
    }

    ~UniqueLocalMem() noexcept {
        if (memory_ != nullptr) {
            LocalFree(memory_);
        }
    }

    UniqueLocalMem(const UniqueLocalMem&) = delete;
    UniqueLocalMem& operator=(const UniqueLocalMem&) = delete;

    HLOCAL get() const noexcept {
        return memory_;
    }

    bool valid() const noexcept {
        return memory_ != nullptr;
    }

private:
    HLOCAL memory_ = nullptr;
};

class UniqueModule {
public:
    explicit UniqueModule(HMODULE module = nullptr) noexcept : module_(module) {
    }

    ~UniqueModule() noexcept {
        if (module_ != nullptr) {
            FreeLibrary(module_);
        }
    }

    UniqueModule(const UniqueModule&) = delete;
    UniqueModule& operator=(const UniqueModule&) = delete;

    HMODULE get() const noexcept {
        return module_;
    }

    bool valid() const noexcept {
        return module_ != nullptr;
    }

private:
    HMODULE module_ = nullptr;
};

class UniqueHook {
public:
    UniqueHook() noexcept = default;

    explicit UniqueHook(HHOOK hook) noexcept : hook_(hook) {
    }

    ~UniqueHook() noexcept {
        reset();
    }

    UniqueHook(const UniqueHook&) = delete;
    UniqueHook& operator=(const UniqueHook&) = delete;

    HHOOK get() const noexcept {
        return hook_;
    }

    bool valid() const noexcept {
        return hook_ != nullptr;
    }

    void reset(HHOOK hook = nullptr) noexcept {
        if (hook_ != nullptr) {
            UnhookWindowsHookEx(hook_);
        }

        hook_ = hook;
    }

private:
    HHOOK hook_ = nullptr;
};

template <typename Interface>
class ComPtr {
public:
    ComPtr() noexcept = default;

    ~ComPtr() noexcept {
        reset();
    }

    ComPtr(const ComPtr&) = delete;
    ComPtr& operator=(const ComPtr&) = delete;

    Interface* get() const noexcept {
        return pointer_;
    }

    Interface* operator->() const noexcept {
        return pointer_;
    }

    Interface** put() noexcept {
        reset();
        return &pointer_;
    }

    bool valid() const noexcept {
        return pointer_ != nullptr;
    }

    void reset(Interface* pointer = nullptr) noexcept {
        if (pointer_ != nullptr) {
            pointer_->Release();
        }

        pointer_ = pointer;
    }

private:
    Interface* pointer_ = nullptr;
};

template <typename Value>
class CoTaskMemPtr {
public:
    CoTaskMemPtr() noexcept = default;

    ~CoTaskMemPtr() noexcept {
        reset();
    }

    CoTaskMemPtr(const CoTaskMemPtr&) = delete;
    CoTaskMemPtr& operator=(const CoTaskMemPtr&) = delete;

    Value* get() const noexcept {
        return pointer_;
    }

    Value** put() noexcept {
        reset();
        return &pointer_;
    }

    void reset(Value* pointer = nullptr) noexcept {
        if (pointer_ != nullptr) {
            CoTaskMemFree(pointer_);
        }

        pointer_ = pointer;
    }

private:
    Value* pointer_ = nullptr;
};

class ComInitializer {
public:
    explicit ComInitializer(DWORD concurrencyModel = COINIT_APARTMENTTHREADED) noexcept {
        const HRESULT result = CoInitializeEx(nullptr, concurrencyModel);
        initialized_ = SUCCEEDED(result);
    }

    ~ComInitializer() noexcept {
        if (initialized_) {
            CoUninitialize();
        }
    }

    ComInitializer(const ComInitializer&) = delete;
    ComInitializer& operator=(const ComInitializer&) = delete;

    bool initialized() const noexcept {
        return initialized_;
    }

private:
    bool initialized_ = false;
};

}  // namespace win32
