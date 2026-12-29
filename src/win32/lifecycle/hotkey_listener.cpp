#include "win32/lifecycle/hotkey_listener.hpp"

#include <utility>

namespace win32 {

namespace {

constexpr wchar_t kMessageWindowClass[] = L"WindowKillApp_MsgHost_v1";
constexpr wchar_t kEmptyWindowTitle[] = L"";
constexpr LRESULT kSuppressKeyEvent = 1;

}  // namespace

HotkeyListener* HotkeyListener::activeInstance_ = nullptr;

HotkeyListener::~HotkeyListener() noexcept {
    cleanup();
}

bool HotkeyListener::initialize(HINSTANCE instance, HotkeyCallbacks callbacks) {
    cleanup();

    instance_ = instance;
    slots_ = {{
        {kHotkeyF1Id, kMsgFallbackF1, VK_F1, false, false, false, std::move(callbacks.onF1)},
        {kHotkeyF2Id, kMsgFallbackF2, VK_F2, false, false, false, std::move(callbacks.onF2)},
        {kHotkeyF11Id, kMsgFallbackF11, VK_F11, false, false, false, std::move(callbacks.onF11)}
    }};

    if (!createMessageHostWindow()) {
        cleanup();
        return false;
    }

    return registerHotkeySlots();
}

int HotkeyListener::runMessageLoop() {
    MSG message{};

    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    return static_cast<int>(message.wParam);
}

bool HotkeyListener::createMessageHostWindow() {
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(WNDCLASSEXW);
    windowClass.lpfnWndProc = &HotkeyListener::windowProc;
    windowClass.hInstance = instance_;
    windowClass.lpszClassName = kMessageWindowClass;

    if (RegisterClassExW(&windowClass) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }

    windowHandle_ = CreateWindowExW(
        0,
        kMessageWindowClass,
        kEmptyWindowTitle,
        0,
        0,
        0,
        0,
        0,
        HWND_MESSAGE,
        nullptr,
        instance_,
        this);

    return windowHandle_ != nullptr;
}

bool HotkeyListener::registerHotkeySlots() {
    bool needsFallbackHook = false;

    for (auto& slot : slots_) {
        slot.registered =
            RegisterHotKey(windowHandle_, slot.hotkeyId, MOD_NOREPEAT, slot.virtualKey) != FALSE;
        slot.useFallback = !slot.registered;
        needsFallbackHook = needsFallbackHook || slot.useFallback;
    }

    if (needsFallbackHook) {
        activeInstance_ = this;
        keyboardHook_.reset(SetWindowsHookExW(
            WH_KEYBOARD_LL,
            &HotkeyListener::lowLevelKeyboardProc,
            instance_,
            0));
    }

    for (const auto& slot : slots_) {
        if (slot.registered || (slot.useFallback && keyboardHook_.valid())) {
            return true;
        }
    }

    return false;
}

bool HotkeyListener::dispatchHotkeyMessage(UINT message, WPARAM wParam) {
    if (message == WM_HOTKEY) {
        for (const auto& slot : slots_) {
            if (static_cast<WPARAM>(slot.hotkeyId) == wParam && slot.callback) {
                slot.callback();
                break;
            }
        }

        return true;
    }

    for (const auto& slot : slots_) {
        if (message == slot.fallbackMessage && slot.callback) {
            slot.callback();
            return true;
        }
    }

    return false;
}

bool HotkeyListener::handleFallbackKeyEvent(
    DWORD virtualKey,
    bool isKeyDown,
    bool isKeyUp) noexcept {
    for (auto& slot : slots_) {
        if (!slot.useFallback || slot.virtualKey != virtualKey) {
            continue;
        }

        if (isKeyDown) {
            if (!slot.keyDown) {
                slot.keyDown = true;
                PostMessageW(windowHandle_, slot.fallbackMessage, 0, 0);
            }

            return true;
        }

        if (isKeyUp) {
            slot.keyDown = false;
        }

        return false;
    }

    return false;
}

LRESULT CALLBACK HotkeyListener::windowProc(
    HWND windowHandle,
    UINT message,
    WPARAM wParam,
    LPARAM lParam) {
    auto* self = reinterpret_cast<HotkeyListener*>(GetWindowLongPtrW(windowHandle, GWLP_USERDATA));

    if (message == WM_NCCREATE) {
        const auto* createStruct = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        self = static_cast<HotkeyListener*>(createStruct->lpCreateParams);
        SetWindowLongPtrW(windowHandle, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        return DefWindowProcW(windowHandle, message, wParam, lParam);
    }

    if (self != nullptr && self->dispatchHotkeyMessage(message, wParam)) {
        return 0;
    }

    if (message == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(windowHandle, message, wParam, lParam);
}

LRESULT CALLBACK HotkeyListener::lowLevelKeyboardProc(
    int hookCode,
    WPARAM wParam,
    LPARAM lParam) {
    if (hookCode != HC_ACTION || activeInstance_ == nullptr || activeInstance_->windowHandle_ == nullptr) {
        return CallNextHookEx(nullptr, hookCode, wParam, lParam);
    }

    const auto* keyboardEvent = reinterpret_cast<const KBDLLHOOKSTRUCT*>(lParam);
    const bool isKeyDown = (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN);
    const bool isKeyUp = (wParam == WM_KEYUP || wParam == WM_SYSKEYUP);

    if (activeInstance_->handleFallbackKeyEvent(keyboardEvent->vkCode, isKeyDown, isKeyUp)) {
        return kSuppressKeyEvent;
    }

    return CallNextHookEx(nullptr, hookCode, wParam, lParam);
}

void HotkeyListener::cleanup() noexcept {
    keyboardHook_.reset();
    if (activeInstance_ == this) {
        activeInstance_ = nullptr;
    }

    if (windowHandle_ != nullptr) {
        for (auto& slot : slots_) {
            if (slot.registered) {
                UnregisterHotKey(windowHandle_, slot.hotkeyId);
            }
        }

        DestroyWindow(windowHandle_);
        windowHandle_ = nullptr;
    }

    if (instance_ != nullptr) {
        UnregisterClassW(kMessageWindowClass, instance_);
        instance_ = nullptr;
    }

    for (auto& slot : slots_) {
        slot.registered = false;
        slot.useFallback = false;
        slot.keyDown = false;
    }
}

}  // namespace win32
