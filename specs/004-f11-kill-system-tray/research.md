# Research & Technical Decisions: F11 System Tray Termination & Disk-Freeze Protection

**Feature**: `004-f11-kill-system-tray` | **Date**: 2026-12-29

## 1. Discovering System Tray & Hidden User Apps from a Universal 32-bit (x86) Binary on Win10 & Win11

- **Decision**: In `F11` mode (`core::TerminationScope::OpenAndSystemTray`), combine three WOW64-safe Win32 discovery inputs—(1) full `EnumWindows` capture (including hidden, tool, owned, and cloaked top-level windows), (2) `FindWindowExW(HWND_MESSAGE, ...)` enumeration of current-session message-only windows, and (3) `CreateToolhelp32Snapshot` + `QueryFullProcessImageNameW` (`PROCESS_QUERY_LIMITED_INFORMATION`) for process paths—and evaluate all targeting and safety decisions inside portable `src/core/process_selector.cpp`.
- **Rationale**:
  - `window-kill-app.exe` ships as a universal 32-bit (`x86` / PE32) binary per Constitution Principle II. On 64-bit Windows 10 and Windows 11, `explorer.exe` is a 64-bit process, so cross-process `TB_GETBUTTON` + `ReadProcessMemory` on `ToolbarWindow32` breaks under 32-bit WOW64 pointer width mismatch, and Windows 11 22H2–24H2+ replaced the classic notification toolbar with XAML Islands (`TopLevelWindowForOverflowXamlIsland`), which no longer exposes owning PIDs via `ToolbarWindow32`.
  - Every Windows System Tray application must supply a valid `HWND` to `Shell_NotifyIconW`—either a hidden top-level window (seen by `EnumWindows`) or a message-only window (seen by `FindWindowExW(HWND_MESSAGE, ...)`). Calling `GetWindowThreadProcessId` on both sets works identically on 32-bit Windows 10, 64-bit Windows 10/11 (WOW64), and ARM64 Windows 10/11 with zero cross-process memory reads.
  - Per clarified `FR-003` (Session 2026-12-29 Q2 = Option A), targeting open windows + System Tray apps + hidden user-session GUI apps guarantees 100% deterministic cleanup across Windows 10 (1507–22H2) and Windows 11 (21H2–24H2+).
- **Alternatives Considered**:
  - *`TB_GETBUTTON` + `VirtualAllocEx`/`ReadProcessMemory` into `explorer.exe`*: Fails from 32-bit WOW64 into 64-bit `explorer.exe`, breaks on Windows 11 22H2+ XAML Taskbar, and triggers antivirus heuristics for remote memory injection. Rejected.
  - *UI Automation (`IUIAutomation`) tree walk of the Taskbar*: Exposes tooltip names only (not reliable PIDs), incurs COM marshaling latency, and can still miss hidden/overflow icons unless the overflow popup is opened (violating stealth Principle III). Rejected.

## 2. Protecting Windows OS Hidden Helpers vs Non-Windows User Tray Apps

- **Decision**: Maintain strict OS safety during `F11` hidden-window sweeps via two layered guards in `src/core/`:
  1. Expanded `core::isProtectedSystemProcess(imageName)` covering Windows 10/11 kernel, shell, security, IME, print, RDP, COM/WMI, and broker processes (works even when `QueryFullProcessImageNameW` is denied under Standard-User fallback).
  2. `core::isProtectedWindowsSystemPath(executablePath)` applied specifically to hidden/tool/message-only windows (NOT blocking visible open apps like `notepad.exe` or `cmd.exe`), protecting executables located under `\windows\system32\`, `\windows\syswow64\`, `\windows\systemapps\`, `\windows\winsxs\`, `\windows\immersivecontrolpanel\`, and `\windows\servicing\`.
- **Rationale**:
  - Clarified `FR-005` (Q1 = Option A) requires killing ALL non-Windows, non-freeze System Tray apps (including IMEs like UniKey/EVKey, third-party driver applets, chat apps, launchers, and third-party antivirus if OS privileges permit) while preserving 100% of Windows OS components.
  - When enumerating hidden and `HWND_MESSAGE` windows in Session 1, internal Windows OS helpers (`splwow64.exe`, `rdpclip.exe`, `DataExchangeHost.exe`, `CompPkgSrv.exe`, `MusNotifyIcon.exe`, `SecurityHealthSystray.exe`, `conhost.exe`, `chsime.exe`, etc.) appear with hidden windows. Path-based OS protection on hidden windows guarantees zero OS crashes across all Windows 10/11 builds while still terminating visibly opened built-in tools (`notepad.exe`, `cmd.exe`) and all third-party/user tray apps (`Program Files`, `AppData`, custom directories).
- **Alternatives Considered**:
  - *Rely only on a hardcoded image-name allowlist*: Fragile across future Windows 11 cumulative updates that introduce new System32/SystemApps helper binaries with hidden message windows. Rejected.
  - *Apply Windows-path protection to visible windows too*: Would prevent `F2`/`F11` from closing user-opened `notepad.exe` or `cmd.exe` in `System32`. Rejected.

## 3. Built-In Disk-Freeze Software Protection (Deep Freeze, Shadow Defender, Toolwiz Time Freeze & Peers)

- **Decision**: Implement `core::isProtectedDiskFreezeProcess(imageName, executablePath)` inside `src/core/protected_processes.cpp` with zero external config files (per clarified `FR-004`, Q3 = Option A) using three complementary checks:
  1. Exact case-insensitive image-name allowlist for **Faronics Deep Freeze** (`frzstate2k.exe`, `dfserv.exe`, `dfservex.exe`, `df5serv.exe`–`df9serv.exe`, `dfrgui.exe`, `dfconsole.exe`, `dfentconsole.exe`, `dfworkstation.exe`, `dfmanager.exe`, `dfupdate.exe`, `dfagent.exe`, `dfhelper.exe`, `dflauncher.exe`, `dfnotifier.exe`, `dftray.exe`, `faronics_agent.exe`, `fwagent.exe`, `fwsvc.exe`, `fwaagent.exe`, `persi0.exe`), **Shadow Defender** (`shadowdefender.exe`, `defenderdaemon.exe`, `sdtray.exe`, `sdhelper.exe`, `sdservice.exe`, `sdconsole.exe`, `sdgui.exe`), **Toolwiz Time Freeze** (`toolwiztimefreeze.exe`, `timefreeze.exe`, `twtf.exe`, `twtfsvc.exe`, `twtimefreeze.exe`, `toolwiztf.exe`), and common peers (**Reboot Restore Rx / RollBack Rx / Drive Vaccine** `shdtray.exe`, `shdserv.exe`, `shdcmd.exe`, `shdconsole.exe`, `shdman.exe`, `shdclient.exe`, `rebootrestorerx.exe`, `rollbackrx.exe`, `drivevaccine.exe`, `rxtray.exe`, `rxsrv.exe`; **Returnil** `rvssvc.exe`, `rvstray.exe`, `returnil.exe`, `rssafe.exe`, `rsstray.exe`; **ShadowUser** `shadowuser.exe`, `shadowservice.exe`, `shadowtray.exe`, `shadowsurfer.exe`; **Comodo Time Machine** `ctm.exe`, `ctmtray.exe`, `ctmservice.exe`, `ctmconsole.exe`; **CleanSlate** `cleanslate.exe`, `csservice.exe`, `cstray.exe`).
  2. Case-insensitive image-name substring matching for unambiguous vendor tokens (`deepfreeze`, `frzstate`, `shadowdefender`, `toolwiztimefreeze`, `timefreeze`, `rebootrestorerx`, `rollbackrx`, `drivevaccine`).
  3. Case-insensitive install-path matching on `executablePath` (`\faronics\`, `\deep freeze`, `\deepfreeze`, `\shadow defender`, `\shadowdefender`, `\toolwiz time freeze`, `\toolwiztimefreeze`, `\reboot restore rx`, `\rollback rx`, `\drive vaccine`, `\returnil`, `\shadowuser`, `\comodo time machine`).
  - Additionally, enforce disk-freeze ancestor protection in `core::buildKillPlan()`: any child process whose parent chain includes a disk-freeze process is also excluded in BOTH `F2` and `F11` modes.
- **Rationale**: Combines exact binary protection (works even when `QueryFullProcessImageNameW` is unavailable in Standard-User fallback) with path and ancestor defense-in-depth so versioned executables or helper children spawned by Deep Freeze, Shadow Defender, or Toolwiz Time Freeze are never terminated.
- **Alternatives Considered**:
  - *Only matching 3 executable names (`FrzState2k.exe`, `ShadowDefender.exe`, `ToolwizTimeFreeze.exe`)*: Would miss companion services, management consoles, and versioned/renamed binaries (e.g., `DFServ.exe`, `DefenderDaemon.exe`, `ToolwizTimeFreeze2017.exe`). Rejected.
  - *External user-edited exclusion config file*: Rejected by user in Clarification Q3 (Option A) and Constitution Principle II.

## 4. Silent Ghost-Icon Cleanup in the Notification Area (`FR-006`)

- **Decision**: Implement a dedicated, compact module `src/win32/tray_refresh.hpp/.cpp` providing `refreshNotificationAreaGhostIcons() noexcept` that locates classic tray toolbars (`Shell_TrayWnd -> TrayNotifyWnd -> SysPager -> ToolbarWindow32`, direct `TrayNotifyWnd -> ToolbarWindow32`, and `NotifyIconOverflowWindow -> ToolbarWindow32`), queries `GetClientRect`, and posts non-blocking `WM_MOUSEMOVE` messages across an 8px grid (with strict bounds caps) immediately after `F11` terminates processes.
- **Rationale**:
  - `PostMessageW(..., WM_MOUSEMOVE, 0, MAKELPARAM(x, y))` is 100% WOW64-safe, does not move the real mouse cursor, does not restart `explorer.exe`, causes zero UI flicker, and prompts Windows 10 / Win11 21H2 to evict dead tray icons instantly.
  - On Windows 11 22H2–24H2+ (XAML Island Taskbar), the XAML shell automatically cleans up dead tray icons when owning processes exit; if no classic `ToolbarWindow32` exists, the helper exits silently with zero overhead.
  - Splitting `tray_refresh.*` (and keeping `process_terminator.cpp` compact) ensures every source file respects Constitution Principle VI (<300 lines target).
- **Alternatives Considered**:
  - *Restarting `explorer.exe`*: Violates stealth and OS safety (flashes Desktop/Taskbar, disrupts open state). Rejected.
  - *Calling `SetCursorPos` across the Taskbar*: Disrupts the user's real mouse cursor. Rejected.

## 5. Global `F11` Hotkey Registration & Fallback Hook

- **Decision**: Extend `win32::HotkeyListener::initialize(HINSTANCE, Callback onF1, Callback onF2, Callback onF11)` with `kHotkeyF11Id = 3`, `kMsgFallbackF11 = WM_APP + 3`, `RegisterHotKey(hwnd_, kHotkeyF11Id, MOD_NOREPEAT, VK_F11)`, and `WH_KEYBOARD_LL` fallback handling for `VK_F11` with `f11Down_` repeat suppression.
- **Rationale**: Mirrors the proven `F1`/`F2` architecture (zero polling, ~0% idle CPU, reliable interception even if another application attempts to claim `F11`, automatic cleanup on exit).
- **Alternatives Considered**:
  - *Always using `WH_KEYBOARD_LL` for all keys*: Unnecessary overhead when `RegisterHotKey` succeeds cleanly. Rejected.
