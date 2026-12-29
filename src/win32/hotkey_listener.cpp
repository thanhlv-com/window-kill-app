#include "win32/hotkey_listener.hpp"

namespace win32 {

namespace {
constexpr wchar_t kMessageWindowClass[] = L"WindowKillApp_MsgHost_v1";
}  // namespace

HotkeyListener* HotkeyListener::activeInstance_ = nullptr;

HotkeyListener::~HotkeyListener() noexcept {
    cleanup();
}

bool HotkeyListener::initialize(HINSTANCE instance, Callback onF1, Callback onF2) {
    cleanup();

    instance_ = instance;
    onF1_ = std::move(onF1);
    onF2_ = std::move(onF2);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = &HotkeyListener::windowProc;
    wc.hInstance = instance_;
    wc.lpszClassName = kMessageWindowClass;

    if (RegisterClassExW(&wc) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }

    hwnd_ = CreateWindowExW(
        0,
        kMessageWindowClass,
        L"",
        0,
        0,
        0,
        0,
        0,
        HWND_MESSAGE,
        nullptr,
        instance_,
        this);

    if (hwnd_ == nullptr) {
        cleanup();
        return false;
    }

    registeredF1_ = RegisterHotKey(hwnd_, kHotkeyF1Id, MOD_NOREPEAT, VK_F1) != FALSE;
    registeredF2_ = RegisterHotKey(hwnd_, kHotkeyF2Id, MOD_NOREPEAT, VK_F2) != FALSE;

    fallbackF1_ = !registeredF1_;
    fallbackF2_ = !registeredF2_;

    if (fallbackF1_ || fallbackF2_) {
        activeInstance_ = this;
        keyboardHook_.reset(SetWindowsHookExW(
            WH_KEYBOARD_LL,
            &HotkeyListener::lowLevelKeyboardProc,
            instance_,
            0));
    }

    const bool hasF1 = registeredF1_ || (fallbackF1_ && keyboardHook_.valid());
    const bool hasF2 = registeredF2_ || (fallbackF2_ && keyboardHook_.valid());

    return hasF1 || hasF2;
}

int HotkeyListener::runMessageLoop() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK HotkeyListener::windowProc(
    HWND hwnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam) {
    auto* self = reinterpret_cast<HotkeyListener*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    if (msg == WM_NCCREATE) {
        const auto* cs = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        self = static_cast<HotkeyListener*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    if (self != nullptr) {
        if (msg == WM_HOTKEY) {
            if (wParam == kHotkeyF1Id && self->onF1_) {
                self->onF1_();
            } else if (wParam == kHotkeyF2Id && self->onF2_) {
                self->onF2_();
            }
            return 0;
        }

        if (msg == kMsgFallbackF1 && self->onF1_) {
            self->onF1_();
            return 0;
        }

        if (msg == kMsgFallbackF2 && self->onF2_) {
            self->onF2_();
            return 0;
        }
    }

    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK HotkeyListener::lowLevelKeyboardProc(
    int nCode,
    WPARAM wParam,
    LPARAM lParam) {
    if (nCode == HC_ACTION && activeInstance_ != nullptr && activeInstance_->hwnd_ != nullptr) {
        const auto* kb = reinterpret_cast<const KBDLLHOOKSTRUCT*>(lParam);
        const bool isKeyDown = (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN);
        const bool isKeyUp = (wParam == WM_KEYUP || wParam == WM_SYSKEYUP);

        if (activeInstance_->fallbackF1_ && kb->vkCode == VK_F1) {
            if (isKeyDown) {
                if (!activeInstance_->f1Down_) {
                    activeInstance_->f1Down_ = true;
                    PostMessageW(activeInstance_->hwnd_, kMsgFallbackF1, 0, 0);
                }
                return 1;
            }
            if (isKeyUp) {
                activeInstance_->f1Down_ = false;
            }
        } else if (activeInstance_->fallbackF2_ && kb->vkCode == VK_F2) {
            if (isKeyDown) {
                if (!activeInstance_->f2Down_) {
                    activeInstance_->f2Down_ = true;
                    PostMessageW(activeInstance_->hwnd_, kMsgFallbackF2, 0, 0);
                }
                return 1;
            }
            if (isKeyUp) {
                activeInstance_->f2Down_ = false;
            }
        }
    }

    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

void HotkeyListener::cleanup() noexcept {
    keyboardHook_.reset();
    if (activeInstance_ == this) {
        activeInstance_ = nullptr;
    }

    if (hwnd_ != nullptr) {
        if (registeredF1_) {
            UnregisterHotKey(hwnd_, kHotkeyF1Id);
            registeredF1_ = false;
        }
        if (registeredF2_) {
            UnregisterHotKey(hwnd_, kHotkeyF2Id);
            registeredF2_ = false;
        }
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }

    if (instance_ != nullptr) {
        UnregisterClassW(kMessageWindowClass, instance_);
        instance_ = nullptr;
    }

    fallbackF1_ = false;
    fallbackF2_ = false;
    f1Down_ = false;
    f2Down_ = false;
}

}  // namespace win32
