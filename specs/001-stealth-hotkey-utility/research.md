# Technical Research: Stealth Hotkey Utility (Windows C/C++ `.exe`)

**Feature**: `001-stealth-hotkey-utility`  
**Date**: 2026-12-14

## 1. Implementation Language & Build System

- **Decision**: **C++17** with thin native Win32 C API adapters, built via **CMake** (supporting both **MSVC** on Windows and **MinGW-w64** `x86_64-w64-mingw32-g++` for Windows native builds or cross-compilation from macOS/Linux).
- **Rationale**:
  - Directly satisfies user-mandated constraint `FR-001` (C or C++ standalone Windows `.exe` with zero external runtime dependencies).
  - C++17 RAII guarantees leak-free management of Win32 kernel/GDI/COM resources (`HANDLE`, `HDC`, `HBITMAP`, `IWICImagingFactory`, mutexes) during long-running background execution.
  - Static runtime linking (`/MT` on MSVC, `-static -static-libgcc -static-libstdc++ -mwindows` on MinGW-w64) yields a single self-contained `.exe` (~150–350 KB) that runs on any clean Windows 10/11 64-bit machine without requiring VC++ Redistributables, .NET, or Python.
  - Clean separation between portable core logic (`src/core/`) and Win32 adapters (`src/win32/`) allows host-side CTest unit testing on macOS, Linux, and Windows.
- **Alternatives considered**:
  - *Pure C11*: Also viable and slightly smaller binary, but manual cleanup of dynamic process graphs, Unicode string paths, and COM objects is significantly more error-prone without RAII or standard containers.
  - *Visual Studio `.sln`/`.vcxproj` only*: Locks out macOS/Linux cross-compilation and MinGW-w64; CMake generates native Visual Studio solutions on Windows AND builds with MinGW-w64 everywhere.

## 2. True Stealth Background Execution (`FR-002`, `FR-009`)

- **Decision**: Compile under the **Windows GUI subsystem** (`WIN32` / `wWinMain`, never `main`/console) and create only a **message-only window** (`CreateWindowExW(..., HWND_MESSAGE, ...)`). Never create a visible top-level window and never call `Shell_NotifyIcon`.
- **Rationale**:
  - GUI subsystem eliminates any console window flash on launch.
  - Windows Task Manager places a process in the **Apps** category only when it owns a visible top-level window. A process owning solely an `HWND_MESSAGE` window is omitted from Desktop, Taskbar, `Alt+Tab`, System Tray, and Task Manager **Apps**, appearing exclusively in **Background processes** and **Details** (the process list).
- **Alternatives considered**:
  - *Hidden top-level window with `WS_EX_TOOLWINDOW`*: Works for Taskbar/`Alt+Tab`, but `HWND_MESSAGE` is cleaner, uses fewer window-manager resources, never participates in Z-order or broadcasts, and still receives `WM_HOTKEY` cleanly.
  - *Windows Service*: Cannot reliably capture the interactive user's desktop (`Session 0` isolation) or register user-session global hotkeys without complex session-bridging IPC.

## 3. Flexible Administrator Elevation with Silent Standard-User Fallback (`FR-008`)

- **Decision**: Embed `<requestedExecutionLevel level="asInvoker" uiAccess="false" />` in `resources/app.manifest`, and perform **programmatic self-elevation** at startup via `ShellExecuteExW` (`lpVerb = L"runas"`) with a `--no-elevate` guard argument and automatic in-place fallback.
- **Rationale**:
  - Using `requireAdministrator` in the `.exe` manifest causes Windows to abort process creation entirely if the user declines UAC or lacks Administrator rights — making fallback to standard-user mode impossible.
  - With `asInvoker`, `wWinMain` runs first, checks whether an instance is already running, checks `GetTokenInformation(TokenElevation)`, and if not elevated (and `--no-elevate` is absent), calls `ShellExecuteExW(L"runas", exePath, L"--no-elevate", ..., SW_HIDE)` with `SEE_MASK_FLAG_NO_UI | SEE_MASK_NOASYNC`.
  - If elevation succeeds: the non-elevated bootstrap process exits immediately (`return 0`), leaving only the elevated instance.
  - If elevation fails (`ERROR_CANCELLED` or policy restriction): the process silently continues running in-place as a standard user without prompting again or showing any error dialog.
  - When running elevated, enable `SeDebugPrivilege` via `AdjustTokenPrivileges` to maximize termination authority over stubborn elevated processes.
- **Alternatives considered**:
  - *`requireAdministrator` manifest*: Rejected because it violates `FR-008` fallback requirement.
  - *Two separate `.exe` binaries (admin vs standard)*: Rejected because `FR-001` requires a single standalone `.exe`.

## 4. Single-Instance Guard Across Integrity Levels (`FR-003`)

- **Decision**: Use a per-session named mutex `Local\WindowKillApp_SingleInstance_v1` checked via `CreateMutexW` / `OpenMutexW`, treating **both** `ERROR_ALREADY_EXISTS` and `ERROR_ACCESS_DENIED` as "already running".
- **Rationale**:
  - Scoped to `Local\` so separate Windows user sessions do not interfere with one another.
  - If an elevated (High Integrity) instance owns the mutex, a second launch by a standard user (Medium Integrity) receives `ERROR_ACCESS_DENIED` when probing the mutex. Checking `OpenMutexW` *before* attempting UAC elevation prevents showing a pointless UAC prompt on duplicate launches!
  - During the brief handoff from non-elevated launcher to elevated child, the launcher does NOT hold the mutex (it only probes `OpenMutexW` before launching `runas`), so the elevated child cleanly acquires ownership on first try.
- **Alternatives considered**:
  - *Process-name scanning*: Unreliable if the user renames the `.exe` file and suffers from race conditions.
  - *File lock in `%TEMP%`*: Can leave stale files or fail under differing user/admin temp paths.

## 5. Global Hotkeys `F1` and `F2` (`FR-004`)

- **Decision**: Primary registration via Win32 **`RegisterHotKey(hwnd, id, MOD_NOREPEAT, VK_F1 / VK_F2)`** on the `HWND_MESSAGE` window, with automatic fallback to **`SetWindowsHookExW(WH_KEYBOARD_LL, ...)`** (with key-down edge detection) only if `RegisterHotKey` fails (e.g., another app already registered `F1` or `F2`).
- **Rationale**:
  - `RegisterHotKey` with `MOD_NOREPEAT` is kernel-dispatched, consumes ~0% CPU while idle, prevents key-repeat storms when holding a key, blocks passthrough to active apps (so `F1` does not open Help), and avoids Windows' `LowLevelHooksTimeout` silent-unhook issue.
  - Falling back to `WH_KEYBOARD_LL` for any key that fails `RegisterHotKey` ensures resilience if another utility already claimed `F1` or `F2`.
  - An in-flight atomic guard prevents overlapping `F2` sweeps on rapid presses.
- **Alternatives considered**:
  - *Always using `WH_KEYBOARD_LL`*: Runs on every keystroke system-wide (higher overhead, risk of OS unhooking if blocked during screenshot/kill work, and UIPI blocks low-level hooks from seeing keys when an elevated window has focus in standard-user mode).
  - *Polling `GetAsyncKeyState`*: Wastes CPU, misses fast taps, and cannot suppress `F1` Help passthrough.

## 6. High-DPI Multi-Monitor Screenshot Capture & PNG Encoding (`FR-005`)

- **Decision**:
  - Resolve the active Desktop path via **`SHGetKnownFolderPath(FOLDERID_Desktop, ...)`** (handles OneDrive Desktop redirection automatically) and append `\image`.
  - Enable **Per-Monitor V2 DPI Awareness** in `resources/app.manifest` (plus runtime `SetProcessDpiAwarenessContext` fallback) so `SM_XVIRTUALSCREEN`, `SM_YVIRTUALSCREEN`, `SM_CXVIRTUALSCREEN`, `SM_CYVIRTUALSCREEN` report exact physical pixels across all monitors.
  - Capture the full virtual screen via **GDI `BitBlt(..., SRCCOPY | CAPTUREBLT)`** into a compatible bitmap.
  - Encode to PNG using **WIC (Windows Imaging Component — `wincodec.h`, `IWICImagingFactory`, `GUID_ContainerFormatPng`)** built into Windows 10/11.
  - Generate unique local-timestamp filenames `screenshot_YYYYMMDD_HHMMSS_mmm.png` with monotonic collision suffix (`_01`, `_02`, ...) if a file already exists in the same millisecond.
- **Rationale**:
  - WIC is pure COM built into Windows 10/11, works identically across MSVC and MinGW-w64 (avoiding GDI+ C++ header quirks in some MinGW distributions), supports lossless PNG natively, and adds zero third-party libraries.
  - GDI `BitBlt` with `CAPTUREBLT` handles multi-monitor mixed-DPI virtual desktops in ~30–100ms with zero GPU device-lost failure modes.
- **Alternatives considered**:
  - *DXGI Desktop Duplication API*: Faster for video streaming, but requires per-output Direct3D11 device setup, fails on session/mode switches or software renderers, and adds substantial complexity without meaningful benefit for single-frame `<1s` capture.
  - *Third-party libraries (`stb_image_write`, `libpng`)*: Unnecessary binary bloat when Windows ships WIC natively.

## 7. Open-Window Discovery, Explorer Preservation & Force-Kill Strategy (`FR-006`, `FR-007`)

- **Decision**:
  1. **Window Enumeration (`EnumWindows`)**: Identify open user application windows where:
     - `IsWindowVisible(hwnd)` is true (includes minimized Taskbar windows; excludes hidden background/tray-only apps).
     - `DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, ...)` is `0` (excludes invisible suspended UWP shell hosts and non-active shell cloaked windows).
     - Top-level app window criteria: unowned (`GetWindow(hwnd, GW_OWNER) == nullptr`) and not a tool window (`(exStyle & WS_EX_TOOLWINDOW) == 0`), OR explicitly marked `WS_EX_APPWINDOW`.
     - Exclude Windows Desktop/Taskbar shell window classes (`Progman`, `WorkerW`, `Shell_TrayWnd`, `Shell_SecondaryTrayWnd`, `NotifyIconOverflowWindow`).
  2. **File Explorer Folder Windows**: Detect `CabinetWClass` / `ExploreWClass` owned by `explorer.exe` and close those specific folder windows via `PostMessageW(hwnd, WM_CLOSE, 0, 0)` (never `TerminateProcess` `explorer.exe` so Desktop & Taskbar remain 100% intact).
  3. **Modern UWP / Store Apps (`ApplicationFrameHost.exe`)**: When a visible `ApplicationFrameHost.exe` window is found, enumerate child windows (`EnumChildWindows`) to locate the real hosted UWP process PID (different from `ApplicationFrameHost.exe`'s PID) and add that real PID to the force-kill set.
  4. **Process-Tree Expansion (`CreateToolhelp32Snapshot`)**:
     - Restrict all targets strictly to the **current logon session** (`ProcessIdToSessionId(pid) == currentSessionId`; Session 0 is never touched).
     - For each target PID, if its executable is not a shared/generic host (`explorer.exe`, `svchost.exe`, `applicationframehost.exe`, `rundll32.exe`, `dllhost.exe`, `cmd.exe`, `powershell.exe`, `pwsh.exe`, `wt.exe`), walk upward to the highest ancestor sharing the *same* executable name in the same session (catches Chrome/Edge/Electron/Firefox root broker processes), then include **all descendants** in the process tree.
  5. **Protected Process Allowlist**: Strictly exclude PID `0`, PID `4`, `GetCurrentProcessId()`, non-current sessions, and core Windows OS/shell processes (`csrss.exe`, `wininit.exe`, `winlogon.exe`, `services.exe`, `lsass.exe`, `smss.exe`, `svchost.exe`, `dwm.exe`, `explorer.exe`, `sihost.exe`, `taskhostw.exe`, `ctfmon.exe`, `fontdrvhost.exe`, `runtimebroker.exe`, `shellexperiencehost.exe`, `startmenuexperiencehost.exe`, `searchhost.exe`, `searchapp.exe`, `textinputhost.exe`, `lockapp.exe`, `logonui.exe`, `applicationframehost.exe`, `audiodg.exe`, `msmpeng.exe`, `securityhealthservice.exe`, `securityhealthsystray.exe`, `systemsettingsbroker.exe`, `dashost.exe`, `spoolsv.exe`, `wudfhost.exe`).
  6. **Force-Termination**: Terminate every resolved target PID directly via `OpenProcess(PROCESS_TERMINATE, FALSE, pid)` + `TerminateProcess(hProc, 1)`. Never send `WM_CLOSE` to regular app windows so "Save changes?" prompts and hung UI threads cannot block termination. Silently ignore `ERROR_ACCESS_DENIED` (e.g., elevated target when running in standard-user fallback mode) and proceed through all remaining targets.
- **Rationale**:
  - Achieves instant (<2s), unstoppable termination of multi-process browsers, hung apps, unsaved editors, and UWP apps, while guaranteeing zero impact on Windows stability, Desktop/Taskbar, tray-only apps (Unikey, Zalo minimized to tray), and this utility itself.
- **Alternatives considered**:
  - *Spawning `taskkill.exe /F /PID ...`*: Slow (creates child console processes per kill, risk of console flash or antivirus heuristics, takes >2s for many apps). Direct `TerminateProcess` is instantaneous and completely silent.
  - *Sending `WM_CLOSE` first then waiting*: Blocked by unsaved-change dialogs and adds unnecessary latency, conflicting with "ép kill bằng được".
