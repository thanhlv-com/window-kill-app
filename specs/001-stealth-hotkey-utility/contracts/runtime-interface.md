# Runtime Interface Contract: Stealth Hotkey Utility (`.exe`)

**Feature**: `001-stealth-hotkey-utility`  
**Date**: 2026-12-14

Because this utility exposes no GUI, no System Tray icon, and no network API, its external contract consists of: (1) process launch & privilege behavior, (2) global keyboard hotkey triggers, (3) filesystem output contract, and (4) process termination boundaries.

---

## 1. Executable Launch & Lifecycle Contract

- **Artifact**: Single standalone 64-bit Windows executable (`window-kill-app.exe`), GUI subsystem (no console window).
- **Internal CLI Flag**: `--no-elevate` (internal handoff flag passed automatically during `runas` relaunch; may also be passed manually for automated testing of standard-user fallback mode).
- **Startup Behavior**:
  1. Probe per-session single-instance mutex (`Local\WindowKillApp_SingleInstance_v1`). If already running (`ERROR_ALREADY_EXISTS` or `ERROR_ACCESS_DENIED`), exit immediately with exit code `0` and zero UI.
  2. If not elevated and `--no-elevate` is not present: invoke OS elevation (`runas`) with `--no-elevate`.
     - **UAC approved**: original launcher exits silently (`0`); elevated instance acquires mutex, enables `SeDebugPrivilege`, and enters background message loop.
     - **UAC declined or unavailable**: original launcher does NOT exit and does NOT re-prompt; acquires mutex and enters background message loop in standard-user mode.
- **Visibility Contract**:
  - Visible windows: `0`
  - Taskbar entries: `0`
  - `Alt+Tab` entries: `0`
  - System Tray icons (visible or overflow): `0`
  - Task Manager → **Apps** list: absent
  - Task Manager → **Background processes** / **Details**: present (single process)
- **Shutdown Contract**:
  - Terminating the process from Task Manager (Details / Processes → End Task) cleanly ends the utility and causes Windows to release registered hotkeys and mutex automatically.

---

## 2. Global Hotkey Contract

| Hotkey | Registration Mode | Trigger Behavior | Concurrency / Repeat Behavior |
| ------ | ----------------- | ---------------- | ----------------------------- |
| `F1` | Global (`RegisterHotKey` with `MOD_NOREPEAT`; `WH_KEYBOARD_LL` fallback if already claimed) | Capture full virtual desktop (all monitors, Per-Monitor V2 physical pixels) and save PNG to `<Desktop>\image\` | Suppresses key auto-repeat while held; each distinct press saves a unique file without overwriting previous captures |
| `F2` | Global (`RegisterHotKey` with `MOD_NOREPEAT`; `WH_KEYBOARD_LL` fallback if already claimed) | Compute `KillPlan` and forcefully terminate all open-window user apps + close File Explorer folder windows | Suppresses key auto-repeat while held; ignores overlapping triggers while an active sweep is in progress |

- **Silence Guarantee**: Neither `F1` nor `F2` (nor any internal error) produces popups, notifications, sounds, console windows, or focus changes.

---

## 3. Filesystem Output Contract (`F1`)

- **Target Directory**: `<SHGetKnownFolderPath(FOLDERID_Desktop)>\image`
  - Created automatically on demand if missing.
- **Filename Pattern**:
  - Primary: `screenshot_YYYYMMDD_HHMMSS_mmm.png` (local system time)
  - Collision fallback (same millisecond): `screenshot_YYYYMMDD_HHMMSS_mmm_01.png`, `_02.png`, ...
- **Format**: Valid PNG image (`image/png`) encoding full virtual screen dimensions.
- **Error Handling**: If directory creation or file writing fails (disk full, permission denied), fail silently and remain alive listening for future hotkeys.

---

## 4. Force-Termination Boundary Contract (`F2`)

- **MUST Terminate Immediately** (bypassing unsaved-change dialogs and hung UI threads):
  - All user-session applications that currently own at least one visible, non-cloaked top-level application window (including minimized windows on Taskbar).
  - Real hosted UWP application processes inside visible `ApplicationFrameHost.exe` windows.
  - Child/descendant processes and same-executable ancestor subtrees of targeted open-window applications (e.g., all browser tabs/workers).
- **MUST Close Without Killing Shell**:
  - Open File Explorer folder windows (`CabinetWClass`, `ExploreWClass`) closed via `WM_CLOSE` while `explorer.exe` remains running.
- **MUST Preserve Untouched**:
  - Core Windows OS and shell processes (Session 0 services, `explorer.exe`, `dwm.exe`, `csrss.exe`, `winlogon.exe`, `lsass.exe`, `svchost.exe`, etc.).
  - Applications running purely in the background / System Tray with no open top-level window (e.g., input methods, minimized-to-tray chat/launcher apps).
  - This utility's own process (remains alive for subsequent `F1`/`F2` presses).
- **Privilege Boundary**:
  - Elevated mode: terminates both standard-user and Administrator open-window apps.
  - Standard-user fallback mode: terminates all standard-user open-window apps; silently skips Administrator apps when OS returns `ERROR_ACCESS_DENIED`.
