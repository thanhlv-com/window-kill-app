#pragma once

#include <vector>

#include "core/process_selector.hpp"

namespace win32 {

// Enumerates message-only (HWND_MESSAGE) windows in the current desktop session
// so System Tray apps that register Shell_NotifyIconW on a message-only window
// are discovered reliably from a 32-bit (WOW64) process on Win10 & Win11.
std::vector<core::WindowDescriptor> enumerateMessageOnlyWindows();

// Silently sweeps dead notification-area ghost icons left behind after
// forceful termination of System Tray processes without moving the real cursor
// or restarting explorer.exe.
void refreshNotificationAreaGhostIcons() noexcept;

}  // namespace win32
