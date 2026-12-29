#include "win32/termination/tray_refresh.hpp"

#include <windows.h>

#include <cstdint>
#include <utility>

#include "win32/termination/window_enumerator.hpp"

namespace win32 {

namespace {

constexpr int kMaxMessageOnlyWindows = 4096;
constexpr LONG kGhostSweepStepPx = 8;
constexpr LONG kMaxToolbarWidthPx = 4096;
constexpr LONG kMaxToolbarHeightPx = 2048;

constexpr wchar_t kShellTrayWindowClass[] = L"Shell_TrayWnd";
constexpr wchar_t kTrayNotifyWindowClass[] = L"TrayNotifyWnd";
constexpr wchar_t kSysPagerWindowClass[] = L"SysPager";
constexpr wchar_t kToolbarWindowClass[] = L"ToolbarWindow32";
constexpr wchar_t kNotifyIconOverflowWindowClass[] = L"NotifyIconOverflowWindow";

void sweepToolbarGhostIcons(HWND toolbarWindow) noexcept {
    if (toolbarWindow == nullptr || IsWindow(toolbarWindow) == FALSE) {
        return;
    }

    RECT clientRect{};
    if (GetClientRect(toolbarWindow, &clientRect) == FALSE) {
        return;
    }

    const LONG width = clientRect.right - clientRect.left;
    const LONG height = clientRect.bottom - clientRect.top;
    if (width <= 0 || height <= 0 || width > kMaxToolbarWidthPx || height > kMaxToolbarHeightPx) {
        return;
    }

    for (LONG posY = 0; posY < height; posY += kGhostSweepStepPx) {
        for (LONG posX = 0; posX < width; posX += kGhostSweepStepPx) {
            PostMessageW(toolbarWindow, WM_MOUSEMOVE, 0, MAKELPARAM(posX, posY));
        }
    }
}

void sweepPrimaryTrayNotificationArea() noexcept {
    HWND trayWindow = FindWindowW(kShellTrayWindowClass, nullptr);
    if (trayWindow == nullptr) {
        return;
    }

    HWND notifyWindow = FindWindowExW(trayWindow, nullptr, kTrayNotifyWindowClass, nullptr);
    if (notifyWindow == nullptr) {
        return;
    }

    HWND sysPagerWindow = FindWindowExW(notifyWindow, nullptr, kSysPagerWindowClass, nullptr);
    if (sysPagerWindow != nullptr) {
        HWND pagerToolbar = FindWindowExW(sysPagerWindow, nullptr, kToolbarWindowClass, nullptr);
        sweepToolbarGhostIcons(pagerToolbar);
    }

    HWND promotedToolbar = FindWindowExW(notifyWindow, nullptr, kToolbarWindowClass, nullptr);
    sweepToolbarGhostIcons(promotedToolbar);
}

void sweepOverflowNotificationArea() noexcept {
    HWND overflowWindow = FindWindowW(kNotifyIconOverflowWindowClass, nullptr);
    if (overflowWindow == nullptr) {
        return;
    }

    HWND overflowToolbar = FindWindowExW(overflowWindow, nullptr, kToolbarWindowClass, nullptr);
    sweepToolbarGhostIcons(overflowToolbar);
}

}  // namespace

std::vector<core::WindowDescriptor> enumerateMessageOnlyWindows() {
    std::vector<core::WindowDescriptor> result;
    HWND currentWindow = FindWindowExW(HWND_MESSAGE, nullptr, nullptr, nullptr);
    int visitedCount = 0;

    while (currentWindow != nullptr && visitedCount < kMaxMessageOnlyWindows) {
        ++visitedCount;

        DWORD ownerPid = 0;
        GetWindowThreadProcessId(currentWindow, &ownerPid);
        if (ownerPid != 0) {
            core::WindowDescriptor descriptor{};
            descriptor.handleId = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(currentWindow));
            descriptor.ownerPid = ownerPid;
            descriptor.className = queryWindowClassName(currentWindow);
            descriptor.isVisible = false;
            descriptor.isMessageOnly = true;
            result.push_back(std::move(descriptor));
        }

        currentWindow = FindWindowExW(HWND_MESSAGE, currentWindow, nullptr, nullptr);
    }

    return result;
}

void refreshNotificationAreaGhostIcons() noexcept {
    sweepPrimaryTrayNotificationArea();
    sweepOverflowNotificationArea();
}

}  // namespace win32
