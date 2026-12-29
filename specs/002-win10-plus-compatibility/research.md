# Technical Research: Universal Windows 10+ Compatibility

**Feature**: `002-win10-plus-compatibility`  
**Date**: 2026-12-29

## 1. Single Universal 32-bit (`x86`) Executable Strategy (`FR-001`, `FR-002`)

- **Decision**: Compile a single standalone 32-bit (`x86` / Win32) Windows GUI executable (`window-kill-app.exe`) with static CRT linking (`/MT` on MSVC `-A Win32`; `-static -static-libgcc -static-libstdc++ -mwindows -municode` on MinGW-w64 `i686-w64-mingw32`) and set `processorArchitecture="*"` in `resources/app.manifest`.
- **Rationale**:
  - Satisfies the clarified user requirement to distribute **one single `.exe`** that works across **Windows 10 32-bit (native)**, **Windows 10/11 64-bit (WOW64)**, **Windows 10 ARM64 (built-in x86 emulation)**, and **Windows 11 ARM64 (Prism/WOW64)** — whereas a 64-bit (`x64`) binary cannot run at all on Windows 10 32-bit or Windows 10 ARM64.
  - Setting `processorArchitecture="*"` in `resources/app.manifest` eliminates side-by-side manifest activation mismatches when switching build architecture from `amd64` to `x86` (and future-proofs the manifest for any target).
  - **WOW64 cross-bitness verification (32-bit utility interacting with 64-bit / ARM64 targets)**:
    - `CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)` enumerates **all** 32-bit, 64-bit, and ARM64 processes on Windows 10/11 (returning PID, parent PID, and `szExeFile` basename). The WOW64 limitation only affects `TH32CS_SNAPMODULE`, which this project does not call.
    - `ProcessIdToSessionId`, `OpenProcess(PROCESS_TERMINATE, FALSE, pid)`, and `TerminateProcess` operate identically from a 32-bit process targeting 64-bit/ARM64 processes (governed solely by token/integrity level, not bitness).
    - `EnumWindows`, `EnumChildWindows`, `IsWindowVisible`, `DwmGetWindowAttribute(DWMWA_CLOAKED)`, `GetWindowThreadProcessId`, `GetClassNameW`, `GetWindowLongPtrW`, `GetWindow`, and `PostMessageW(WM_CLOSE)` are bitness-agnostic across desktop windows.
    - `RegisterHotKey` and `SetWindowsHookExW(WH_KEYBOARD_LL)` work seamlessly from a 32-bit process on 64-bit and ARM64 Windows (`WH_KEYBOARD_LL` dispatches back to the hooking process's own thread rather than injecting a DLL into target processes).
    - `SHGetKnownFolderPath`, GDI `BitBlt`, and WIC PNG encoding (`IWICImagingFactory`) are standard SysWOW64 built-in components on all Windows 10/11 desktop editions.
- **Alternatives considered**:
  - *Three separate native binaries (`x64`, `x86`, `ARM64`)*: Higher operational friction for end users who must identify CPU architecture before copying the file; user explicitly chose single universal `x86` executable.
  - *Keeping `x64` only*: Fails completely on Windows 10 32-bit and Windows 10 ARM64.

## 2. Backward Compatibility with Early Windows 10 (1507–1607) & High-DPI Fallback Chain (`FR-003`)

- **Decision**: Maintain zero static imports introduced after Windows 8/10 1507 (`_WIN32_WINNT=0x0A00`), keep `<supportedOS Id="{8e0f7a12-bfb3-4fe8-b9a5-48fd50a15a9a}" />` (covers both Windows 10 and Windows 11), and upgrade the runtime DPI fallback chain in `src/win32/main.cpp` to:
  1. Dynamic `user32.dll!SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)` (Windows 10 1703+ & Windows 11)
  2. Dynamic `shcore.dll!SetProcessDpiAwareness(PROCESS_PER_MONITOR_DPI_AWARE)` (Windows 8.1 & Windows 10 1507–1607)
  3. Static `SetProcessDPIAware()` (last-resort fallback)
- **Rationale**:
  - On Windows 10 1507, 1511, and 1607, `SetProcessDpiAwarenessContext` does not exist in `user32.dll`. Previously the runtime fell all the way back to `SetProcessDPIAware()` (System-DPI only, which can blur/crop mixed-DPI multi-monitor screenshots if the manifest were overridden). Adding `shcore.dll!SetProcessDpiAwareness(2)` via `LoadLibraryW`/`GetProcAddress` guarantees Per-Monitor V1 accuracy on Windows 10 1507–1607 with zero hard link dependency on `shcore.lib`.
  - Every statically linked API (`user32`, `gdi32`, `shell32`, `advapi32`, `ole32`, `windowscodecs`, `dwmapi`) is present in Windows 10 1507 RTM through Windows 11 24H2+.
- **Alternatives considered**:
  - *Statically linking `shcore.lib`*: Unnecessary extra import table dependency when dynamic resolution via `LoadLibraryW` + `GetProcAddress` works cleanly and handles any stripped environment gracefully.

## 3. Detecting Open Applications Across All Virtual Desktops (`FR-005`)

- **Decision**: Distinguish real open windows located on **other Virtual Desktops** from **suspended/hidden shell ghosts** using a two-tier strategy, feeding a portable `isOnOtherVirtualDesktop` flag into `core::WindowDescriptor`:
  1. **Primary (Windows 10 1507+ & Windows 11)**: Instantiate `IVirtualDesktopManager` (`CLSID_VirtualDesktopManager`, `{aa509086-5ca9-4c25-8f95-589d3c07b48a}`) via `CoCreateInstance` during `forceTerminateOpenApps()`. For any window with `DWMWA_CLOAKED == DWM_CLOAKED_SHELL` (no `DWM_CLOAKED_APP` or `DWM_CLOAKED_INHERITED`), query `IsWindowOnCurrentVirtualDesktop(hwnd, &onCurrent)` and `GetWindowDesktopId(hwnd, &desktopId)`. If `onCurrent == FALSE` and `desktopId != GUID_NULL`, mark `isOnOtherVirtualDesktop = true` (and enumerate child PIDs if hosted by `ApplicationFrameHost.exe`).
  2. **Fallback (when `IVirtualDesktopManager` is unavailable, e.g., cross-account OTS UAC where the elevated user profile has no shell desktop)**: If `cloaked == DWM_CLOAKED_SHELL` (only shell-cloaked) and the window owner is NOT `ApplicationFrameHost.exe` and class is NOT `Windows.UI.Core.CoreWindow`, mark `isOnOtherVirtualDesktop = true` — because classic Win32 top-level windows (browsers, editors, File Explorer `CabinetWClass`) receive `DWM_CLOAKED_SHELL` solely when residing on another Virtual Desktop, whereas suspended UWP ghosts belong to `ApplicationFrameHost.exe` / `Windows.UI.Core.CoreWindow`.
- **Rationale**:
  - Previously `if (!win.isVisible || win.isCloaked) return false;` skipped every user application open on Virtual Desktop 2/3 because Windows 10/11 applies `DWM_CLOAKED_SHELL` (`0x2`) to off-desktop windows.
  - Using `IVirtualDesktopManager` catches both Win32 apps and UWP apps on other Virtual Desktops while still excluding genuinely suspended/hidden UWP shell windows on the current desktop.
  - Isolating the decision rule (`win.isCloaked && !win.isOnOtherVirtualDesktop`) inside `src/core/process_selector.cpp` keeps the selection logic 100% unit-testable on macOS/Linux/Windows.
- **Alternatives considered**:
  - *Treating all `DWM_CLOAKED_SHELL` windows as open apps unconditionally*: Would mistakenly target suspended UWP shell hosts and hidden OS overlays on the current desktop.
  - *Ignoring other Virtual Desktops*: Rejected by user in clarification Q2 (FR-005 requires terminating open apps across all Virtual Desktops).

## 4. Resolving the Interactive User's Desktop Under Over-the-Shoulder UAC (`FR-006`)

- **Decision**: Guarantee `F1` always saves to the **interactive logged-in user's** `<Desktop>\image` (and never falls back to a different Admin account's profile) via a strict two-path resolution policy:
  1. **Launcher Handoff (`--desktop-dir "<path>"`)**: Before the non-elevated launcher invokes `ShellExecuteExW(L"runas", ...)`, it resolves the interactive user's Desktop directory via `SHGetKnownFolderPath(FOLDERID_Desktop, ...)` (automatically capturing OneDrive Desktop redirection) and forwards it to the elevated child alongside `--no-elevate`.
  2. **Shell-Owner Token Resolution (for direct "Run as administrator" launches without `--desktop-dir`)**:
     - Query `GetShellWindow()` → `GetWindowThreadProcessId` → `OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION)` → `OpenProcessToken(TOKEN_QUERY | TOKEN_DUPLICATE)` on the active session's `explorer.exe`.
     - Compare the shell process token's User SID (`TokenUser`) against the current process token's User SID (`EqualSid`).
     - If they **differ** (Over-the-Shoulder elevation under a separate Admin account): duplicate the shell token (`DuplicateTokenEx` with `SecurityImpersonation`, `TokenImpersonation`) and call `SHGetKnownFolderPath(FOLDERID_Desktop, KF_FLAG_DEFAULT, impersonationToken, ...)`. If that lookup or file write fails, **abort silently** — NEVER fall back to `SHGetKnownFolderPath(..., nullptr, ...)` (which would leak screenshots into the Admin account's Desktop).
     - If they **match** (same user split-token Admin or standard user): call `SHGetKnownFolderPath(FOLDERID_Desktop, KF_FLAG_DEFAULT, nullptr, ...)`.
- **Rationale**:
  - Covers both automatic self-elevation (`runas` from launcher) and manual right-click "Run as administrator" on Standard User accounts.
  - Strictly enforces FR-006 (clarification Q3): zero screenshot leakage to another Admin profile; silent no-op if the interactive user's Desktop cannot be written.
- **Alternatives considered**:
  - *Falling back to Admin's Desktop on write failure*: Explicitly rejected by user in clarification Q3 for privacy reasons.
  - *Reading `HKCU\Software\Microsoft\Windows\CurrentVersion\Explorer\User Shell Folders`*: Under OTS UAC, `HKCU` points to Admin's registry hive, not the interactive user's hive.

## 5. OS-Aware Protected Process & Shell Window Class Expansion (`FR-004`, `FR-007`)

- **Decision**: Expand `kProtected` and `kShellClasses` in `src/core/protected_processes.cpp` to cover system/shell/input/security components introduced across **Windows 10 (1507–22H2)** and **Windows 11 (21H2–24H2+)**:
  - Additional protected processes:
    - `windowsinternal.composableshell.experiences.textinput.inputapp.exe` (Windows 10 1809–1909 text input host)
    - `tabtip.exe` (Windows 10/11 Touch Keyboard & Handwriting Panel)
    - `shellhost.exe` (Windows 11 24H2 core shell host)
    - `securityhealthhost.exe` (Windows 11 22H2+ Security Health host)
    - `widgetboard.exe` (Windows 11 23H2/24H2 Widgets host)
    - `crossdeviceresume.exe`, `crossdeviceservice.exe` (Windows 11 24H2 cross-device shell hosts)
    - `credentialuibroker.exe` (Windows Hello / Credential UI)
    - `useroobebroker.exe` (Windows 10/11 account broker)
    - `pickerhost.exe` (Windows File Picker host)
    - `backgroundtaskhost.exe` (Windows UWP system background host)
  - Additional Windows 11 shell window classes:
    - `xamlexplorerhostislandwindow` (Windows 11 Taskbar XAML island)
    - `top level window for overflow xaml island` (Windows 11 overflow tray island)
    - `tasklistthumbnailwnd` (Taskbar thumbnail preview)
    - `shell_inputswitchtopwindow` (Language / input switcher overlay)
    - `multitaskingviewframe` (Alt+Tab / Task View shell overlay)
    - `foregroundstaging` (DWM foreground staging window)
- **Rationale**:
  - Prevents accidental termination of newer Windows 11 22H2–24H2 shell/security hosts and older Windows 10 1809–1909 input hosts during `F2` sweeps, including multi-tab Windows 11 File Explorer (`CabinetWClass` still closed cleanly via `WM_CLOSE` while `explorer.exe` and its XAML islands remain intact).
- **Alternatives considered**:
  - *OS version branching at runtime*: Unnecessary complexity — a unified superset allowlist of canonical Windows 10 & 11 system executables has zero cost (O(1) hash-set lookup) and works uniformly across all builds without brittle version checks.

## 6. Optional Authenticode Code Signing & Release Matrix (`FR-009`)

- **Decision**:
  - Update `.github/workflows/build-windows.yml` to build the universal 32-bit binary (`-A Win32`), run all unit tests, and execute an **optional signing step**:
    - If `secrets.WINDOWS_SIGN_CERT_BASE64` and `secrets.WINDOWS_SIGN_CERT_PASSWORD` are set, decode to a temporary PFX file, invoke Windows SDK `signtool.exe sign /fd SHA256 /tr http://timestamp.digicert.com /td SHA256`, verify with `signtool.exe verify /pa`, and wipe the temporary PFX in a `finally` block before computing `SHA256SUMS.txt`.
    - If secrets are absent, skip signing cleanly with an informational log and still package `window-kill-app.exe` + `SHA256SUMS.txt`.
  - Add `cmake/toolchains/mingw-w64-i686.cmake` for 32-bit cross-compilation from macOS/Linux.
  - Maintain a clear user-facing compatibility matrix (`COMPATIBILITY.md` at repository root, linked from release notes/spec contract) documenting directly supported Windows 10/11 editions/architectures and OS-enforced limits (S Mode, Smart App Control Enforcement without signature, Server Core, IoT Core).
- **Rationale**:
  - Directly satisfies clarification Q4 (Option A): unblocks personal/unsigned builds immediately while making production Authenticode signing drop-in ready via repository secrets.
- **Alternatives considered**:
  - *Mandatory signing in CI*: Would fail personal/fork builds without a paid signing certificate.
