#pragma once

namespace win32 {

// F2: Forcefully terminates all open-window user applications (and their process trees)
// and closes open File Explorer folder windows while preserving Windows Desktop/Taskbar,
// core OS processes, disk-freeze software, tray-only apps, and this utility itself.
// Safe against concurrent/overlapping invocations and fails silently with zero UI.
void forceTerminateOpenApps() noexcept;

// F11: Forcefully terminates all open-window user applications PLUS System Tray and
// hidden user-session GUI applications (and their process trees), then silently sweeps
// stale notification-area ghost icons while preserving Windows Desktop/Taskbar, core OS
// processes, hidden Windows system helpers, disk-freeze software, and this utility itself.
void forceTerminateOpenAndTrayApps() noexcept;

}  // namespace win32
