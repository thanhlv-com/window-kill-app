# Runtime & Distribution Compatibility Contract: Universal Windows 10+

**Feature**: `002-win10-plus-compatibility`  
**Date**: 2026-12-29  
**Extends**: [001 runtime-interface.md](../../001-stealth-hotkey-utility/contracts/runtime-interface.md)

This contract specifies the updated binary artifact format, internal CLI handoff flags, Virtual Desktop & OTS-UAC runtime guarantees, and optional code-signing release contract for running across Windows 10 (1507+) and Windows 11 (21H2–24H2+).

---

## 1. Universal Executable Artifact Contract

- **Artifact**: Single standalone **32-bit (`x86`)** Windows GUI executable (`window-kill-app.exe`), statically linked (`/MT` on MSVC, `-static -static-libgcc -static-libstdc++` on MinGW-w64) with zero external runtime DLLs.
- **Embedded Manifest (`resources/app.manifest`)**:
  - `processorArchitecture="*"` (architecture-neutral side-by-side manifest compatible with x86, WOW64 x64, and ARM64).
  - `<requestedExecutionLevel level="asInvoker" uiAccess="false" />` (enables programmatic elevation + silent standard-user fallback).
  - `<supportedOS Id="{8e0f7a12-bfb3-4fe8-b9a5-48fd50a15a9a}" />` (Windows 10 and Windows 11).
  - `<dpiAware>true/pm</dpiAware>` and `<dpiAwareness>PerMonitorV2, PerMonitor</dpiAwareness>`.
- **Runtime DPI Fallback Chain**:
  1. `SetProcessDpiAwarenessContext(PER_MONITOR_AWARE_V2)` (Windows 10 1703+ / Windows 11)
  2. `shcore!SetProcessDpiAwareness(PROCESS_PER_MONITOR_DPI_AWARE)` (Windows 10 1507–1607)
  3. `SetProcessDPIAware()` (last-resort fallback)

---

## 2. Internal CLI Handoff Contract

| Flag | Syntax | Producer | Purpose |
| ---- | ------ | -------- | ------- |
| `--no-elevate` | `--no-elevate` | Launcher (`runas`) or test runner | Prevents recursive elevation prompts; forces standard-user mode if not elevated |
| `--desktop-dir` | `--desktop-dir "<abs-path>"` | Non-elevated launcher before `runas` | Forwards the interactive user's exact `FOLDERID_Desktop` path (including OneDrive redirection) to the elevated child so OTS UAC saves `F1` screenshots to the active user's Desktop |

- **Quoting Rule**: Paths containing spaces or trailing backslashes MUST be escaped using standard Win32 `CommandLineToArgvW`-compatible quoting before passing to `ShellExecuteExW`.

---

## 3. Cross-Account (OTS UAC) Capture Destination Contract (`F1`)

1. If `--desktop-dir` is supplied and non-empty → save to `<desktop-dir>\image\screenshot_YYYYMMDD_HHMMSS_mmm.png`.
2. Else if running elevated and active session's `explorer.exe` belongs to a **different User SID** than the current process → resolve `FOLDERID_Desktop` via `explorer.exe`'s user token (`SHGetKnownFolderPath(..., shellToken, ...)`). If resolution or file write fails, **abort silently**; NEVER write into the Administrator account's Desktop.
3. Else (normal user or same-user split-token Admin) → resolve `FOLDERID_Desktop` for current process token.

---

## 4. Multi-Virtual-Desktop & OS-Aware Termination Contract (`F2`)

- **All Virtual Desktops Included**:
  - Windows that are visible and NOT cloaked (`DWMWA_CLOAKED == 0`) → eligible.
  - Windows that are shell-cloaked (`DWMWA_CLOAKED == DWM_CLOAKED_SHELL`) AND confirmed on another Virtual Desktop (`IVirtualDesktopManager::IsWindowOnCurrentVirtualDesktop == FALSE` with non-null `GetWindowDesktopId`, or classic Win32 fallback when `IVirtualDesktopManager` is unavailable) → eligible (including UWP `ApplicationFrameHost.exe` child PID extraction and File Explorer `CabinetWClass` windows on other Virtual Desktops).
  - Windows cloaked by app/inheritance (`DWM_CLOAKED_APP`, `DWM_CLOAKED_INHERITED`) or suspended UWP ghosts on the current desktop → excluded.
- **Cross-Bitness Termination Guarantee**:
  - The 32-bit `window-kill-app.exe` MUST enumerate and forcefully terminate 32-bit, 64-bit, and ARM64 user-session applications identically via `TH32CS_SNAPPROCESS` + `OpenProcess(PROCESS_TERMINATE)` + `TerminateProcess`.
- **Windows 10 & Windows 11 Safety Guarantee**:
  - Preserves Desktop, Taskbar, Start Menu, Quick Settings, Input Hosts, Widgets, Security Health, and File Explorer shell (`explorer.exe`) across Windows 10 (1507–22H2) and Windows 11 (21H2–24H2+), including Windows 11 multi-tab File Explorer windows (closed via `WM_CLOSE`).

---

## 5. CI/CD Build & Optional Code-Signing Contract

- **Primary Release Artifact**: `dist/window-kill-app.exe` (32-bit `x86` universal binary) + `dist/SHA256SUMS.txt`.
- **Optional Authenticode Signing Inputs (GitHub Actions Secrets)**:
  - `WINDOWS_SIGN_CERT_BASE64`: Base64-encoded PKCS#12 (`.pfx`) signing certificate (optional).
  - `WINDOWS_SIGN_CERT_PASSWORD`: Password for the `.pfx` certificate (optional).
- **Behavior**:
  - Both secrets non-empty → decode to ephemeral temp path, sign with `signtool.exe` (`SHA256` file digest + RFC 3161 timestamp), verify signature (`signtool.exe verify /pa`), delete temp `.pfx` in `finally`, then compute `SHA256SUMS.txt`.
  - Either secret absent → skip signing without failing the workflow, log status clearly, and publish unsigned `window-kill-app.exe` + `SHA256SUMS.txt`.

---

## 6. Windows 10+ Support Boundary Summary

| Windows 10+ Environment | Support Status | Notes |
| ----------------------- | -------------- | ----- |
| Windows 10 32-bit (`x86`) — Home/Pro/Enterprise/Education/LTSC (1507–22H2) | **Supported (Native)** | Runs directly with zero external runtime dependencies |
| Windows 10 64-bit (`x64`) — Home/Pro/Enterprise/Education/LTSC (1507–22H2) | **Supported (WOW64)** | Runs via built-in 32-bit subsystem; kills both 32-bit & 64-bit apps |
| Windows 11 64-bit (`x64`) — Home/Pro/Enterprise/Education/LTSC (21H2–24H2+) | **Supported (WOW64)** | Handles multi-tab File Explorer, Win11 shell hosts, and Virtual Desktops |
| Windows 10 ARM64 (1709–21H2) | **Supported (x86 Emulation)** | Uses built-in 32-bit emulation (which x64 binaries cannot use on Win10 ARM) |
| Windows 11 ARM64 (21H2–24H2+) | **Supported (Prism / WOW64)** | Runs cleanly; kills 32-bit, x64, and ARM64 user apps |
| Windows 11 22H2+ with Smart App Control = **On (Enforcement)** | **Requires Code Signing** | Unsigned `.exe` is blocked by OS; requires signed release via optional signing pipeline |
| Windows 10 / 11 **S Mode** | **Unsupported (OS Policy)** | Microsoft blocks all non-Store `.exe` binaries at kernel level |
| Windows Server Core / Windows IoT Core | **Unsupported (No Desktop Shell)** | Outside scope (no interactive Desktop environment) |
