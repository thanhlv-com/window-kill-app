# Runtime & Module Contract: F11 System Tray Termination & Disk-Freeze Protection

**Feature**: `004-f11-kill-system-tray` | **Date**: 2026-12-29

## 1. Global Hotkey Contract (`win32::HotkeyListener`)

- **Registered Hotkeys**:
  - `F1` (`VK_F1`, ID `1`): Silent full-screen PNG capture to `<Interactive User Desktop>\image\`.
  - `F2` (`VK_F2`, ID `2`): Force-terminate open-window user apps (`TerminationScope::OpenWindowsOnly`); preserves System Tray apps, OS/shell, disk-freeze software, and self.
  - `F11` (`VK_F11`, ID `3`): Force-terminate open-window user apps, System Tray user apps (visible & overflow), and hidden user-session GUI apps (`TerminationScope::OpenAndSystemTray`); preserves OS/shell, Session 0 services, Windows system hidden helpers, disk-freeze software, and self.
- **Fallback Guarantee**: If `RegisterHotKey(..., MOD_NOREPEAT, VK_F11)` fails, `HotkeyListener` activates `WH_KEYBOARD_LL` fallback for `VK_F11`, suppresses key-hold repeats via `f11Down_`, and posts `WM_APP + 3` to the `HWND_MESSAGE` host window.
- **Stealth & Cleanup**: Zero visible windows, zero popups, zero console; `cleanup()` unregisters all registered hotkeys (`F1`, `F2`, `F11`) and unhooks `WH_KEYBOARD_LL`.

## 2. Portable Core API Contract (`src/core/`)

### `core::protected_processes` (`src/core/protected_processes.hpp`)

```cpp
bool isProtectedSystemProcess(std::wstring_view imageName);
bool isProtectedDiskFreezeProcess(
    std::wstring_view imageName,
    std::wstring_view executablePath = {});
bool isProtectedWindowsSystemPath(std::wstring_view executablePath);
```

- `isProtectedDiskFreezeProcess` MUST return `true` (case-insensitive) for all known processes and install paths of:
  - **Deep Freeze** (Faronics)
  - **Shadow Defender**
  - **Toolwiz Time Freeze**
  - Common disk-freeze/rollback peers (Reboot Restore Rx, RollBack Rx, Drive Vaccine, Returnil, ShadowUser, Comodo Time Machine, CleanSlate)
- `isProtectedWindowsSystemPath` MUST return `true` (case-insensitive, `/` or `\` separators) for paths inside Windows internal system directories (`\windows\system32\`, `\windows\syswow64\`, `\windows\systemapps\`, `\windows\winsxs\`, `\windows\immersivecontrolpanel\`, `\windows\servicing\`) and `false` for user/program paths (`Program Files`, `Users\...\AppData`, `D:\Tools\`, empty path).

### `core::process_selector` (`src/core/process_selector.hpp`)

```cpp
enum class TerminationScope {
    OpenWindowsOnly,
    OpenAndSystemTray
};

KillPlan buildKillPlan(
    const std::vector<WindowDescriptor>& windows,
    const std::vector<ProcessDescriptor>& processes,
    uint32_t currentPid,
    uint32_t currentSessionId,
    TerminationScope scope = TerminationScope::OpenWindowsOnly);
```

- `TerminationScope::OpenWindowsOnly` MUST preserve all existing `F2` behavior while ALSO excluding disk-freeze processes (and their children).
- `TerminationScope::OpenAndSystemTray` MUST include all `OpenWindowsOnly` targets PLUS eligible processes owning hidden, tool, owned, or message-only (`HWND_MESSAGE`) windows in `currentSessionId`, while strictly excluding:
  - PID `0`, PID `4`, `currentPid`
  - Session `0` and other sessions
  - `isProtectedSystemProcess`
  - `isProtectedDiskFreezeProcess` and descendants of disk-freeze processes
  - Hidden/message-only windows owned by `isProtectedWindowsSystemPath` or `conhost.exe`
  - Shell desktop classes (`isShellDesktopWindowClass`) and suspended cloaked UWP ghosts (`ApplicationFrameHost.exe` with `!isOnOtherVirtualDesktop`)

## 3. Win32 Termination & Ghost-Icon Refresh Contract (`src/win32/`)

- `win32::forceTerminateOpenApps() noexcept` invokes `TerminationScope::OpenWindowsOnly` (no tray refresh needed).
- `win32::forceTerminateOpenAndTrayApps() noexcept` invokes `TerminationScope::OpenAndSystemTray` (enumerating both `EnumWindows` and `HWND_MESSAGE` windows, populating `executablePath` via `QueryFullProcessImageNameW`), closes File Explorer folders via `WM_CLOSE`, calls `TerminateProcess` on targeted PIDs (silently skipping access-denied/kernel-protected processes), and invokes `win32::refreshNotificationAreaGhostIcons() noexcept`.
- Both entry points share the non-reentrant `SweepGuard` (`std::atomic<bool>`) and never throw exceptions or display UI.

## 4. Bilingual `readme.txt` Contract (`src/core/readme_content.cpp`)

- Preserves UTF-8 BOM (`EF BB BF`), strict Windows CRLF (`\r\n`), Vietnamese section first, English section second.
- Both Vietnamese and English sections MUST document `[F1]`, `[F2]` (open windows only; preserves System Tray), and `[F11]` (open windows + System Tray + hidden apps; skips Windows OS and disk-freeze software: Deep Freeze, Shadow Defender, Toolwiz Time Freeze), plus Administrator/fallback notes referencing `F1`, `F2`, and `F11`.
