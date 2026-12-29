#pragma once

#include <windows.h>

#include <array>
#include <cstddef>
#include <functional>

#include "win32/system/raii_handles.hpp"

namespace win32 {

struct HotkeyCallbacks {
    std::function<void()> onF1;
    std::function<void()> onF2;
    std::function<void()> onF11;
};

class HotkeyListener {
public:
    HotkeyListener() noexcept = default;
    ~HotkeyListener() noexcept;

    HotkeyListener(const HotkeyListener&) = delete;
    HotkeyListener& operator=(const HotkeyListener&) = delete;

    bool initialize(HINSTANCE instance, HotkeyCallbacks callbacks);
    int runMessageLoop();

private:
    static constexpr size_t kHotkeySlotCount = 3;
    static constexpr int kHotkeyF1Id = 1;
    static constexpr int kHotkeyF2Id = 2;
    static constexpr int kHotkeyF11Id = 3;
    static constexpr UINT kMsgFallbackF1 = WM_APP + 1;
    static constexpr UINT kMsgFallbackF2 = WM_APP + 2;
    static constexpr UINT kMsgFallbackF11 = WM_APP + 3;

    struct HotkeySlot {
        int hotkeyId = 0;
        UINT fallbackMessage = 0;
        UINT virtualKey = 0;
        bool registered = false;
        bool useFallback = false;
        bool keyDown = false;
        std::function<void()> callback;
    };

    static LRESULT CALLBACK windowProc(HWND windowHandle, UINT message, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK lowLevelKeyboardProc(int hookCode, WPARAM wParam, LPARAM lParam);

    bool createMessageHostWindow();
    bool registerHotkeySlots();
    bool dispatchHotkeyMessage(UINT message, WPARAM wParam);
    bool handleFallbackKeyEvent(DWORD virtualKey, bool isKeyDown, bool isKeyUp) noexcept;
    void cleanup() noexcept;

    HINSTANCE instance_ = nullptr;
    HWND windowHandle_ = nullptr;
    std::array<HotkeySlot, kHotkeySlotCount> slots_{};
    UniqueHook keyboardHook_;

    static HotkeyListener* activeInstance_;
};

}  // namespace win32
