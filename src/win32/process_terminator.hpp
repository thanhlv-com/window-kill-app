#pragma once

namespace win32 {

// Forcefully terminates all open-window user applications (and their process trees)
// and closes open File Explorer folder windows while preserving Windows Desktop/Taskbar,
// core OS processes, tray-only apps, and this utility itself.
// Safe against concurrent/overlapping invocations and fails silently with zero UI.
void forceTerminateOpenApps() noexcept;

}  // namespace win32
