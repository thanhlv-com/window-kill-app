# Data Model: Universal Windows 10+ Compatibility

**Feature**: `002-win10-plus-compatibility`  
**Date**: 2026-12-29

This feature extends the stateless in-memory domain model of `001-stealth-hotkey-utility` with Virtual Desktop visibility metadata, interactive-session desktop destination resolution (for Over-the-Shoulder UAC), an expanded OS-aware protected process profile, and a structured Windows 10+ compatibility matrix.

## 1. Extended & New Entities

### 1.1 `WindowDescriptor` (Extended from `001`)
Portable snapshot of a top-level Windows window evaluated by `core::buildKillPlan` (`FR-005`).

| Field | Type | Description | Validation / Filtering Rule |
| ----- | ---- | ----------- | --------------------------- |
| `handleId` | `uint64_t` | Opaque `HWND` handle cast losslessly via `uintptr_t` (32-bit or 64-bit) | Non-zero |
| `ownerPid` | `uint32_t` | Process ID owning the top-level window | Non-zero |
| `hostedChildPids` | `std::vector<uint32_t>` | Distinct child-window PIDs inside `ApplicationFrameHost.exe` | Populated for both uncloaked AND off-Virtual-Desktop UWP windows |
| `className` | `std::wstring` | Win32 window class name | Normalized ASCII lowercase during comparison |
| `isVisible` | `bool` | `IsWindowVisible(hwnd)` | Must be `true` |
| `isCloaked` | `bool` | `DWMWA_CLOAKED != 0` | Excluded UNLESS `isOnOtherVirtualDesktop == true` |
| `isOnOtherVirtualDesktop` | `bool` *(NEW)* | `true` when window is shell-cloaked solely because it lives on another Virtual Desktop in the active user session | Allows `F2` to close real apps on Desktop 2/3 while keeping suspended UWP ghosts excluded |
| `isToolWindow` | `bool` | `(exStyle & WS_EX_TOOLWINDOW) != 0` | Excluded unless `isAppWindow == true` |
| `isAppWindow` | `bool` | `(exStyle & WS_EX_APPWINDOW) != 0` | Explicitly included |
| `hasOwnerWindow` | `bool` | `GetWindow(hwnd, GW_OWNER) != nullptr` | Excluded unless `isAppWindow == true` |

**Inclusion Decision Rule (`isOpenAppWindow`)**:
```text
isVisible == false                                  → EXCLUDE
isCloaked == true && isOnOtherVirtualDesktop == false → EXCLUDE
isShellDesktopWindowClass(className) == true        → EXCLUDE
isAppWindow == true                                 → INCLUDE
hasOwnerWindow == false && isToolWindow == false    → INCLUDE
otherwise                                           → EXCLUDE
```

---

### 1.2 `CaptureDestinationContext` & `CaptureDestinationDecision` *(NEW)*
Portable policy deciding the `F1` screenshot output directory under normal, split-token Admin, and Over-the-Shoulder (OTS) UAC elevation (`FR-006`).

| Field | Type | Description | Constraints |
| ----- | ---- | ----------- | ----------- |
| `forwardedDesktopDir` | `std::wstring` | Desktop path forwarded via `--desktop-dir` from the non-elevated launcher | Highest priority when non-empty |
| `shellUserDesktopDir` | `std::wstring` | Desktop path resolved from the active session's `explorer.exe` token (`SHGetKnownFolderPath(..., shellToken, ...)`) | Used when elevated directly under a different Admin user SID |
| `currentProcessDesktopDir` | `std::wstring` | Desktop path resolved from current process token (`SHGetKnownFolderPath(..., nullptr, ...)`) | Permitted ONLY when `isCrossAccountElevation == false` |
| `isCrossAccountElevation` | `bool` | `true` when the active session shell (`explorer.exe`) belongs to a different User SID than the current elevated process | Strictly blocks fallback to `currentProcessDesktopDir` |

**Resolution State Transitions**:
```text
[Resolve Desktop Directory for F1]
   ├── !forwardedDesktopDir.empty() ───────────────────────► Use forwardedDesktopDir + "\image"
   ├── isCrossAccountElevation == true
   │     ├── !shellUserDesktopDir.empty() ─────────────────► Use shellUserDesktopDir + "\image"
   │     └── shellUserDesktopDir.empty() ──────────────────► AbortSilent (NEVER fall back to Admin's Desktop)
   └── isCrossAccountElevation == false
         ├── !currentProcessDesktopDir.empty() ────────────► Use currentProcessDesktopDir + "\image"
         └── currentProcessDesktopDir.empty() ─────────────► AbortSilent
```

---

### 1.3 `ProtectedProcessProfile` (Expanded from `001`)
Unified OS-aware allowlist in `src/core/protected_processes.cpp` covering Windows 10 (1507–22H2) and Windows 11 (21H2–24H2+) (`FR-004`, `FR-007`).

| Category | Representative Entries | Protection Guarantee |
| -------- | ---------------------- | -------------------- |
| Kernel & Core Session | `system`, `registry`, `memory compression`, `smss.exe`, `csrss.exe`, `wininit.exe`, `winlogon.exe`, `services.exe`, `lsass.exe`, `lsaiso.exe`, `svchost.exe`, `dwm.exe` | Never terminated |
| Windows 10 Shell & Input (1507–22H2) | `explorer.exe`, `sihost.exe`, `shellexperiencehost.exe`, `startmenuexperiencehost.exe`, `searchui.exe`, `searchapp.exe`, `windowsinternal.composableshell.experiences.textinput.inputapp.exe`, `textinputhost.exe`, `ctfmon.exe`, `tabtip.exe` | Desktop, Taskbar, Start Menu, Search & Input preserved |
| Windows 11 Shell & Security (21H2–24H2+) | `shellhost.exe`, `searchhost.exe`, `widgets.exe`, `widgetservice.exe`, `widgetboard.exe`, `securityhealthhost.exe`, `securityhealthservice.exe`, `securityhealthsystray.exe`, `crossdeviceresume.exe`, `crossdeviceservice.exe` | Win11 Quick Settings, Taskbar XAML Islands, Widgets & Security preserved |
| System UI Brokers | `applicationframehost.exe`, `runtimebroker.exe`, `credentialuibroker.exe`, `useroobebroker.exe`, `pickerhost.exe`, `systemsettingsbroker.exe`, `backgroundtaskhost.exe`, `lockapp.exe`, `logonui.exe`, `consent.exe`, `smartscreen.exe` | Never terminated directly (UWP apps terminated via child PID) |
| Shell Window Classes | `progman`, `workerw`, `shell_traywnd`, `shell_secondarytraywnd`, `notifyiconoverflowwindow`, `edgeuiinputtopwndclass`, `dummy dwm listener window`, `xamlexplorerhostislandwindow`, `top level window for overflow xaml island`, `tasklistthumbnailwnd`, `shell_inputswitchtopwindow`, `multitaskingviewframe`, `foregroundstaging` | Never treated as closable user app windows |

---

### 1.4 `WindowsCompatibilityMatrix` *(NEW — Release Artifact)*
Structured classification table published in `COMPATIBILITY.md` (`FR-009`, `SC-005`).

| Field | Values | Description |
| ----- | ------ | ----------- |
| `osFamily` | `Windows 10`, `Windows 11`, `Windows Server` | Operating system generation |
| `builds` | e.g., `1507–22H2`, `21H2–24H2+` | Covered build range |
| `architecture` | `x86 (32-bit)`, `x64 (64-bit)`, `ARM64` | CPU architecture |
| `editionOrMode` | `Home/Pro/Enterprise/Education/LTSC`, `S Mode`, `Smart App Control (On)`, `Server Core` | Edition or security policy |
| `supportStatus` | `Supported (Native)`, `Supported (32-bit Compatibility)`, `Requires Code Signing`, `Unsupported (OS Policy)` | Clear deployment status |
| `notes` | Plain-language guidance | Prerequisites, UAC/SmartScreen expectations, or OS limitation explanation |

## 2. Relationships

- `StartupContext` (from `001`) triggers elevation handoff that populates `CaptureDestinationContext.forwardedDesktopDir` before launching the elevated process.
- `WindowDescriptor` (with `isOnOtherVirtualDesktop`) feeds `core::buildKillPlan`, which consults `ProtectedProcessProfile` to produce a safe `KillPlan` across all Virtual Desktops without harming Windows 10 or Windows 11 system components.
- `WindowsCompatibilityMatrix` documents the verified runtime guarantees for the single universal 32-bit (`x86`) binary produced by CI.
