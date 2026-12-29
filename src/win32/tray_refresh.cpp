#include "win32/tray_refresh.hpp"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>

namespace win32 {

namespace {

constexpr int kMaxMessageOnlyWindows = 4096;
constexpr LONG kGhostSweepStepPx = 8;
constexpr LONG kMaxToolbarWidthPx = 4096;
constexpr LONG kMaxToolbarHeightPx = 2048;

void sweepToolbarGhostIcons(HWND toolbarHwnd) noexcept {
    if (toolbarHwnd == nullptr || IsWindow(toolbarHwnd) == FALSE) {
        return;
    }

    RECT rect{};
    if (GetClientRect(toolbarHwnd, &rect) == FALSE) {
        return;
    }

    const LONG width = rect.right - rect.left;
    const LONG height = rect.bottom - rect.top;
    if (width <= 0 || height <= 0 || width > kMaxToolbarWidthPx || height > kMaxToolbarHeightPx) {
        return;
    }

    for (LONG y = 0; y < height; y += kGhostSweepStepPx) {
        for (LONG x = 0; x < width; x += kGhostSweepStepPx) {
            PostMessageW(toolbarHwnd, WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
        }
    }
}

}  // namespace

std::vector<core::WindowDescriptor> enumerateMessageOnlyWindows() {
    std::vector<core::WindowDescriptor> result;

    HWND current = FindWindowExW(HWND_MESSAGE, nullptr, nullptr, nullptr);
    int visited = 0;

    while (current != nullptr && visited < kMaxMessageOnlyWindows) {
        ++visited;

        DWORD ownerPid = 0;
        GetWindowThreadProcessId(current, &ownerPid);
        if (ownerPid != 0) {
            wchar_t classBuf[256] = {};
            const int classLen = GetClassNameW(
                current,
                classBuf,
                static_cast<int>(sizeof(classBuf) / sizeof(wchar_t)));

            core::WindowDescriptor desc{};
            desc.handleId = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(current));
            desc.ownerPid = ownerPid;
            desc.className = classLen > 0
                ? std::wstring(classBuf, static_cast<size_t>(classLen))
                : std::wstring{};
            desc.isVisible = false;
            desc.isMessageOnly = true;
            result.push_back(std::move(desc));
        }

        current = FindWindowExW(HWND_MESSAGE, current, nullptr, nullptr);
    }

    return result;
}

void refreshNotificationAreaGhostIcons() noexcept {
    // 1. Primary Taskbar notification area (Win10 & Win11 classic toolbars)
    HWND trayWnd = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (trayWnd != nullptr) {
        HWND notifyWnd = FindWindowExW(trayWnd, nullptr, L"TrayNotifyWnd", nullptr);
        if (notifyWnd != nullptr) {
            HWND sysPager = FindWindowExW(notifyWnd, nullptr, L"SysPager", nullptr);
            if (sysPager != nullptr) {
                HWND toolbar = FindWindowExW(sysPager, nullptr, L"ToolbarWindow32", nullptr);
                sweepToolbarGhostIcons(toolbar);
            }
            HWND promotedToolbar = FindWindowExW(notifyWnd, nullptr, L"ToolbarWindow32", nullptr);
            sweepToolbarGhostIcons(promotedToolbar);
        }
    }

    // 2. Hidden overflow popup area (^) on Win10 & Win11 21H2
    HWND overflowWnd = FindWindowW(L"NotifyIconOverflowWindow", nullptr);
    if (overflowWnd != nullptr) {
        HWND overflowToolbar = FindWindowExW(overflowWnd, nullptr, L"ToolbarWindow32", nullptr);
        sweepToolbarGhostIcons(overflowToolbar);
    }
}

}  // namespace win32
