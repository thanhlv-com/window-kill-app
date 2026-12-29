#pragma once

#include <windows.h>

#include <functional>

#include "win32/raii_handles.hpp"

namespace win32 {

class HotkeyListener {
public:
    using Callback = std::function<void()>;

    HotkeyListener() noexcept = default;
    ~HotkeyListener() noexcept;

    HotkeyListener(const HotkeyListener&) = delete;
    HotkeyListener& operator=(const HotkeyListener&) = delete;

    bool initialize(HINSTANCE instance, Callback onF1, Callback onF2, Callback onF11);
    int runMessageLoop();

private:
    static constexpr int kHotkeyF1Id = 1;
    static constexpr int kHotkeyF2Id = 2;
    static constexpr int kHotkeyF11Id = 3;
    static constexpr UINT kMsgFallbackF1 = WM_APP + 1;
    static constexpr UINT kMsgFallbackF2 = WM_APP + 2;
    static constexpr UINT kMsgFallbackF11 = WM_APP + 3;

    static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK lowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);

    void cleanup() noexcept;

    HINSTANCE instance_ = nullptr;
    HWND hwnd_ = nullptr;
    bool registeredF1_ = false;
    bool registeredF2_ = false;
    bool registeredF11_ = false;
    bool fallbackF1_ = false;
    bool fallbackF2_ = false;
    bool fallbackF11_ = false;
    bool f1Down_ = false;
    bool f2Down_ = false;
    bool f11Down_ = false;
    UniqueHook keyboardHook_;
    Callback onF1_;
    Callback onF2_;
    Callback onF11_;

    static HotkeyListener* activeInstance_;
};

}  // namespace win32
