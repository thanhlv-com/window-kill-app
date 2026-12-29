# Filesystem Output Contract: Startup Bilingual `readme.txt`

**Feature**: `003-startup-bilingual-readme`  
**Date**: 2026-12-29  
**Extends**: [002 compatibility-interface.md](../../002-win10-plus-compatibility/contracts/compatibility-interface.md)

---

## 1. File Location & Lifecycle Contract

- **Filename**: `readme.txt` (exact lowercase filename).
- **Location**: Same directory as the running `.exe` (`<dirname(GetModuleFileNameW)>\readme.txt`), independent of Current Working Directory.
- **Trigger Timing**: Executed once per authoritative application startup — after single-instance mutex ownership is acquired and elevation/fallback decision completes, before entering the hotkey message loop.
  - Runs in both **Elevated (Administrator)** and **Standard-User Fallback** modes.
  - Does NOT run in duplicate-launch instances or non-elevated bootstrap launchers that hand off via `runas`.
- **Overwrite Semantics**:
  - If `readme.txt` does not exist → create it.
  - If `readme.txt` already exists → completely truncate and overwrite it with the latest bilingual guide without prompting (clears `FILE_ATTRIBUTE_READONLY` first if permitted).

---

## 2. File Format & Content Contract

- **Encoding**: UTF-8 with BOM (`EF BB BF`).
- **Line Endings**: Windows CRLF (`\r\n`).
- **Language Order**:
  1. **Vietnamese (`TIẾNG VIỆT`)** at the top of the file.
  2. **English (`ENGLISH`)** immediately below, separated by a clear horizontal divider.
- **Required Topics (present in both Vietnamese and English)**:
  - Stealth background execution (no window, Taskbar, `Alt+Tab`, or System Tray icon; visible only in Task Manager Processes/Details).
  - **`F1`**: Full virtual-screen screenshot saved automatically as unique timestamped PNG in `<Desktop>\image\` without stealing focus.
  - **`F2`**: Immediate force-termination of all open-window user applications across all Virtual Desktops (including multi-process apps, UWP apps, hung/unsaved apps, and File Explorer folders), while preserving Desktop/Taskbar, core Windows processes, tray-only apps, and this utility itself.
  - Privilege modes (Administrator UAC prompt on startup + automatic silent fallback to standard-user mode if declined).
  - How to exit/stop the utility via Task Manager (`Ctrl+Shift+Esc` → Processes / Details → `window-kill-app.exe` → End Task).

---

## 3. Silence & Fault-Tolerance Contract

- Writing `readme.txt` MUST NEVER open Notepad, display popups/toasts, write to a console, or terminate the utility.
- If the `.exe` directory is read-only, lacks write permission, is on a full disk, or `readme.txt` is locked by another process, writing fails silently and the utility continues running `F1`/`F2` normally.
