# Data Model: F11 System Tray Termination & Disk-Freeze Protection

**Feature**: `004-f11-kill-system-tray` | **Date**: 2026-12-29

## Core Portable Entities (`src/core/`)

### 1. `core::TerminationScope` (New Enum)

Defines the two distinct termination behaviors invoked by `F2` and `F11`:

| Value | Trigger Hotkey | Scope |
|---|---|---|
| `OpenWindowsOnly` | `F2` | Visible, non-shell, uncloaked (or other-Virtual-Desktop) application windows, UWP hosted children, and File Explorer folder windows (`WM_CLOSE`). Preserves System Tray / hidden-window apps, OS/shell, disk-freeze software, and self. |
| `OpenAndSystemTray` | `F11` | Everything in `OpenWindowsOnly` **plus** all non-Windows-system-path, non-freeze user-session apps owning hidden, tool, owned, or message-only (`HWND_MESSAGE`) windows in the current logon session (along with their process trees). Preserves OS/shell, Session 0 services, Windows internal hidden helpers, disk-freeze software, and self. |

### 2. `core::WindowDescriptor` (Extended Struct)

| Field | Type | Description |
|---|---|---|
| `handleId` | `uint64_t` | Native window handle (`HWND`) encoded as integer (0 if synthetic/unset). |
| `ownerPid` | `uint32_t` | Process ID owning the window (`GetWindowThreadProcessId`). |
| `hostedChildPids` | `std::vector<uint32_t>` | Hosted UWP app PIDs inside `ApplicationFrameHost.exe`. |
| `className` | `std::wstring` | Win32 window class name (`GetClassNameW`). |
| `isVisible` | `bool` | `IsWindowVisible(hwnd) != FALSE`. |
| `isCloaked` | `bool` | `DWMWA_CLOAKED != 0`. |
| `isToolWindow` | `bool` | `(GWL_EXSTYLE & WS_EX_TOOLWINDOW) != 0`. |
| `isAppWindow` | `bool` | `(GWL_EXSTYLE & WS_EX_APPWINDOW) != 0`. |
| `hasOwnerWindow` | `bool` | `GetWindow(hwnd, GW_OWNER) != nullptr`. |
| `isOnOtherVirtualDesktop` | `bool` | `true` when shell-cloaked specifically because the window lives on another Virtual Desktop. |
| `isMessageOnly` | `bool` | *(New, default `false`)* `true` when enumerated from `HWND_MESSAGE` (used by message-only System Tray apps). |

### 3. `core::ProcessDescriptor` (Extended Struct)

| Field | Type | Description |
|---|---|---|
| `pid` | `uint32_t` | Process ID. |
| `parentPid` | `uint32_t` | Parent Process ID from Toolhelp snapshot. |
| `sessionId` | `uint32_t` | Windows logon session ID (`0` = system services; `>= 1` = interactive user session). |
| `imageName` | `std::wstring` | Process executable filename (e.g., `Zalo.exe`, `FrzState2k.exe`). |
| `executablePath` | `std::wstring` | *(New, default empty)* Full normalized or raw Windows image path from `QueryFullProcessImageNameW` when accessible; empty if inaccessible under lower privilege. |

### 4. `core::KillPlan` (Existing Struct — Unchanged)

| Field | Type | Description |
|---|---|---|
| `pidsToTerminate` | `std::vector<uint32_t>` | Sorted unique list of eligible PIDs to forcefully terminate (`TerminateProcess`). |
| `explorerWindowsToClose` | `std::vector<uint64_t>` | Unique File Explorer folder `HWND` handles to close gracefully (`WM_CLOSE`) without terminating `explorer.exe`. |

## Validation & Protection Rules

1. **Universal Eligibility Guard (`isEligible`)** — enforced for BOTH `F2` and `F11` (seeds, ancestor walk, and descendant BFS):
   - Reject `pid == 0`, `pid == 4`, `pid == currentPid`.
   - Reject processes missing from snapshot, in `sessionId == 0`, or with `sessionId != currentSessionId`.
   - Reject `isProtectedSystemProcess(proc->imageName)`.
   - Reject `isProtectedDiskFreezeProcess(proc->imageName, proc->executablePath)`.
   - Reject any process with a disk-freeze ancestor (`hasProtectedDiskFreezeAncestor(pid)`), guarding against cycle loops with a visited set.
2. **Additional Guard for Hidden / Tool / Message-Only Windows (`F11` extended seeds only)**:
   - Reject shell desktop classes (`isShellDesktopWindowClass`) and File Explorer folder classes (`isFileExplorerFolderClass`).
   - Reject `ApplicationFrameHost.exe` cloaked/suspended ghosts (`isUwpFrameHostProcess`).
   - Reject `isProtectedWindowsSystemPath(proc->executablePath)` (paths under `\windows\system32\`, `\windows\syswow64\`, `\windows\systemapps\`, `\windows\winsxs\`, `\windows\immersivecontrolpanel\`, `\windows\servicing\`).
   - Reject hidden/message-only `conhost.exe` (console host helper when no open console window triggered termination).
3. **Process Tree Expansion**:
   - Same-image ancestor walk (skipped for generic hosts like `cmd.exe`, `javaw.exe`, `pythonw.exe`) stops immediately at any ineligible process.
   - BFS descendant expansion includes only eligible descendants, guaranteeing neither Windows OS processes nor disk-freeze child processes are ever added.

## State Transitions

```text
[Background Message Loop (Idle ~0% CPU)]
   ├── WM_HOTKEY(VK_F1) / FallbackF1  ──► captureScreenshotToDesktopImage()  ──► [Idle]
   ├── WM_HOTKEY(VK_F2) / FallbackF2  ──► SweepGuard ──► buildKillPlan(OpenWindowsOnly)
   │                                      ──► WM_CLOSE Explorer folders + TerminateProcess ──► [Idle]
   └── WM_HOTKEY(VK_F11) / FallbackF11 ─► SweepGuard ──► EnumWindows(all) + EnumMessageOnlyWindows
                                          ──► buildKillPlan(OpenAndSystemTray)
                                          ──► WM_CLOSE Explorer folders + TerminateProcess
                                          ──► refreshNotificationAreaGhostIcons() ──► [Idle]
```
