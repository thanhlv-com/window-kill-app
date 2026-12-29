# Data Model: Stealth Hotkey Utility

**Feature**: `001-stealth-hotkey-utility`  
**Date**: 2026-12-14

This utility is a stateless background desktop process (no database). Its data model consists of in-memory domain snapshots, startup state transitions, protected-process policy sets, and the captured screenshot file output.

## 1. Entities

### 1.1 `StartupContext` & `StartupDecision`
Represents the startup privilege & single-instance state machine (`FR-003`, `FR-008`).

| Field | Type | Description | Constraints / Validation |
| ----- | ---- | ----------- | ------------------------ |
| `alreadyRunning` | `bool` | Whether per-session mutex already exists (`ERROR_ALREADY_EXISTS` or `ERROR_ACCESS_DENIED`) | Checked before requesting elevation |
| `isElevated` | `bool` | Whether current process token is running with Administrator elevation | Derived from OS process token |
| `noElevateFlag` | `bool` | Whether `--no-elevate` guard argument was passed | Prevents infinite elevation loops |
| `elevationSucceeded` | `bool` | Result of attempting `runas` self-elevation (when requested) | Optional; evaluated only after elevation attempt |

**State Transitions (`StartupDecision`)**:
```text
[Launch]
   ├── alreadyRunning == true ──────────────────────────────► ExitSilent (code 0)
   ├── isElevated == true ──────────────────────────────────► RunElevated (acquire mutex, enable SeDebugPrivilege)
   ├── isElevated == false && noElevateFlag == true ────────► RunStandardFallback (acquire mutex)
   └── isElevated == false && noElevateFlag == false ───────► RequestElevation ("runas" with --no-elevate)
          ├── elevationSucceeded == true ───────────────────► ExitSilent (elevated child takes over)
          └── elevationSucceeded == false ──────────────────► RunStandardFallback (acquire mutex, no retry/error)
```

---

### 1.2 `WindowDescriptor`
Portable snapshot of a single top-level Windows window used by `ProcessSelector` (`FR-006`).

| Field | Type | Description | Validation / Filtering Rule |
| ----- | ---- | ----------- | --------------------------- |
| `handleId` | `uint64_t` | Opaque window handle (`HWND` cast to `uint64_t`) | Non-zero |
| `ownerPid` | `uint32_t` | Process ID owning this top-level window | Non-zero |
| `hostedChildPids` | `std::vector<uint32_t>` | Distinct child-window PIDs (populated for `ApplicationFrameHost.exe` UWP hosts) | Used to locate real UWP app PIDs |
| `className` | `std::wstring` | Win32 window class name (e.g., `CabinetWClass`, `Progman`) | Case-insensitive matching |
| `isVisible` | `bool` | `IsWindowVisible(hwnd)` | Must be `true` (includes minimized Taskbar windows; excludes tray-only hidden windows) |
| `isCloaked` | `bool` | `DWMWA_CLOAKED != 0` | Must be `false` |
| `isToolWindow` | `bool` | `(exStyle & WS_EX_TOOLWINDOW) != 0` | Excluded unless `isAppWindow == true` |
| `isAppWindow` | `bool` | `(exStyle & WS_EX_APPWINDOW) != 0` | Explicitly included |
| `hasOwnerWindow` | `bool` | `GetWindow(hwnd, GW_OWNER) != nullptr` | Excluded unless `isAppWindow == true` |

---

### 1.3 `ProcessDescriptor`
Portable snapshot of a running OS process from `CreateToolhelp32Snapshot` (`FR-006`, `FR-007`).

| Field | Type | Description | Constraints |
| ----- | ---- | ----------- | ----------- |
| `pid` | `uint32_t` | Process identifier | `pid == 0`, `pid == 4`, or `pid == currentPid` are always protected |
| `parentPid` | `uint32_t` | Parent process identifier | Used to build parent-child process tree |
| `sessionId` | `uint32_t` | Windows logon session ID | Must equal `currentSessionId` and be `> 0` to be eligible |
| `imageName` | `std::wstring` | Executable basename (e.g., `chrome.exe`, `explorer.exe`) | Normalized to ASCII lowercase for protected/host comparisons |

---

### 1.4 `KillPlan`
Output produced by `ProcessSelector` on every `F2` press (`FR-006`, `FR-007`).

| Field | Type | Description | Guarantees |
| ----- | ---- | ----------- | ---------- |
| `pidsToTerminate` | `std::vector<uint32_t>` | Deduplicated PIDs to forcefully terminate via `TerminateProcess` | Never contains PID `0`, `4`, `currentPid`, non-current session PIDs, or any protected OS/shell executable |
| `explorerWindowsToClose` | `std::vector<uint64_t>` | File Explorer folder window handles (`CabinetWClass` / `ExploreWClass`) to close via `WM_CLOSE` | Leaves `explorer.exe` process (Desktop & Taskbar) running |

---

### 1.5 `ScreenshotMetadata` / Captured Screenshot File
Represents the persisted output of `F1` (`FR-005`).

| Field | Type | Description | Format / Constraints |
| ----- | ---- | ----------- | -------------------- |
| `directoryPath` | `std::wstring` | `<User Known Desktop>\image` | Auto-created if missing before each write |
| `fileName` | `std::wstring` | `screenshot_YYYYMMDD_HHMMSS_mmm.png` (or `..._NN.png` on collision) | Guaranteed unique; never overwrites an existing file |
| `format` | Enum (`PNG`) | Lossless PNG encoded via WIC | Valid PNG binary readable by standard viewers |
| `virtualBounds` | `(x, y, width, height)` | Physical pixel bounds of virtual desktop across all monitors | `width > 0`, `height > 0`, Per-Monitor V2 DPI aware |

## 2. Relationships

- `WindowDescriptor` references `ProcessDescriptor` via `ownerPid` (and `hostedChildPids` for UWP containers).
- `ProcessDescriptor` forms a directed forest via `parentPid -> pid` edges, traversed by `ProcessSelector` to expand open-window targets into full application process trees while pruning protected processes.
- `StartupContext` governs whether the runtime operates in `Elevated` or `StandardFallback` mode, which determines OS-level permission when executing `KillPlan.pidsToTerminate`.
