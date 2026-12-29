# Implementation Plan: F11 System Tray Termination & Disk-Freeze Protection

**Branch**: `004-f11-kill-system-tray` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/004-f11-kill-system-tray/spec.md`

## Summary

Add a third global hotkey **`F11`** alongside `F1` (screenshot) and `F2` (open-window kill) so users can forcefully terminate **all open-window user apps, System Tray user apps (both visible and overflow `^`), and hidden user-session GUI apps** in a single silent `<2s` sweep across Windows 10 (1507–22H2) and Windows 11 (21H2–24H2+), while keeping `F2` behavior strictly unchanged (open windows only). Embed a zero-config built-in **disk-freeze software protection layer** covering **Deep Freeze**, **Shadow Defender**, **Toolwiz Time Freeze**, and well-known peers (matching image names, vendor prefixes, install paths, and parent-process chains) across both `F2` and `F11`, protect hidden Windows OS system helpers via `src/core/` system-path guards, add WOW64-safe silent System Tray ghost-icon cleanup (`src/win32/tray_refresh.*`), and update the startup bilingual `readme.txt` and `COMPATIBILITY.md`.

## Technical Context

**Language/Version**: C++17 (portable domain logic in `src/core/` with zero `<windows.h>`; thin native Win32 adapters in `src/win32/`)

**Primary Dependencies**: Windows OS built-in SDK libraries only (`kernel32`, `user32`, `gdi32`, `shell32`, `advapi32`, `ole32`, `uuid`, `windowscodecs`, `dwmapi`); zero third-party runtime dependencies; zero external configuration files

**Storage**: Local Windows filesystem only (`<exe-dir>\readme.txt` refreshed on startup; `<Interactive Desktop>\image\*.png` on `F1`); no config files or database

**Testing**: CTest + lightweight zero-dependency C++17 unit test suite (`tests/unit/`) running on macOS/Linux/Windows, covering `F2`/`F11` selection scopes, `HWND_MESSAGE` & hidden windows, Deep Freeze / Shadow Defender / Toolwiz Time Freeze & peer protection, Windows system-path protection, and bilingual `readme.txt` content; plus Windows 10/11 verification checklist ([quickstart.md](quickstart.md))

**Target Platform**: Single universal 32-bit (`x86` / PE32) standalone `.exe` targeting Windows 10 (1507–22H2, x86/x64/ARM64) and Windows 11 (21H2–24H2+, x64/ARM64)

**Project Type**: Standalone Windows desktop background utility (single native `.exe`)

**Performance Goals**: `F11` full sweep (open windows + System Tray + hidden user GUI apps + silent ghost-icon refresh) `<2s`; ~0% idle CPU; startup `readme.txt` write `<50ms`

**Constraints**: Static CRT linking (zero external runtime DLLs); zero visible UI / console / Taskbar / System Tray / Task Manager Apps footprint; strictly silent failure on access-denied/kernel-protected processes; zero external config files; all source files targeted `<300` lines

**Scale/Scope**: Targeted updates across 4 existing portable core files, 3 existing Win32 files, 1 new compact Win32 helper (`tray_refresh.hpp/.cpp`), 3 existing unit test suites, `CMakeLists.txt`, and `COMPATIBILITY.md`

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

Verify compliance against `.specify/memory/constitution.md` (v1.0.0):

- **I. Portable Core & Thin Win32 Separation**: PASS — All disk-freeze protection rules (`isProtectedDiskFreezeProcess`), Windows system-path hidden-helper guards (`isProtectedWindowsSystemPath`), `TerminationScope` policy, and bilingual `readme.txt` updates live in `src/core/` (zero `<windows.h>`). Win32 enumeration (`EnumWindows`, `HWND_MESSAGE`, `QueryFullProcessImageNameW`), `VK_F11` registration/fallback, and `WM_MOUSEMOVE` ghost-icon refresh live in `src/win32/` using RAII handles.
- **II. Zero-Dependency Universal Standalone Binary**: PASS — Built-in Windows SDK libraries only; 100% WOW64-safe from universal PE32 (`x86`) with zero `ReadProcessMemory` cross-bitness hacks and zero external config files.
- **III. Stealth Operation & Strictly Silent Resilience**: PASS — `F11` runs silently through `HWND_MESSAGE` + `RegisterHotKey` / `WH_KEYBOARD_LL` fallback, shares non-reentrant `SweepGuard`, clears ghost icons without cursor movement or Taskbar restart, and silently skips access-denied/kernel-protected apps.
- **IV. OS Safety, Process Protection & User Privacy**: PASS — Protects Windows 10/11 OS/shell/Session 0/hidden System32+SystemApps helpers, self PID, and all disk-freeze software (image name, prefix, install path, and child-process ancestry) across both `F2` and `F11`; `F1` OTS-UAC privacy untouched.
- **V. Host-Testable Core & CI Binary Verification**: PASS — Full deterministic CTest unit test coverage in `tests/unit/` for every new `src/core/` rule, strict compiler warnings (`/W4 /permissive- /utf-8`, `-Wall -Wextra -Wpedantic`), and unchanged Windows CI PE32 (`0x014C`) + zero-external-CRT verification.
- **VI. Simplicity & Focused Modularity**: PASS — Splitting ghost-icon refresh and `HWND_MESSAGE` enumeration into `src/win32/tray_refresh.*` keeps every single `.hpp`/`.cpp` file under the 300-line target; platform behavior notes updated transparently in `COMPATIBILITY.md`.

**Post-Design Gate Re-Check**: PASS — Zero violations; Complexity Tracking table not required.

## Project Structure

### Documentation (this feature)

```text
specs/004-f11-kill-system-tray/
├── plan.md                                      # This file (/speckit-plan output)
├── research.md                                  # Phase 0 WOW64/Win11 tray, OS-safety & disk-freeze research
├── data-model.md                                # Phase 1 TerminationScope, extended descriptors & protection rules
├── quickstart.md                                # Phase 1 host CTest, cross-build & Win10/11 verification guide
├── contracts/
│   └── f11-tray-termination-contract.md         # Phase 1 hotkey, core API, Win32 & readme contracts
├── checklists/
│   └── requirements.md                          # Spec quality checklist (16/16 passing)
└── tasks.md                                     # Phase 2 output (/speckit-tasks)
```

### Source Code & Documentation Changes (repository root)

```text
CMakeLists.txt                                   # Register src/win32/tray_refresh.cpp in window-kill-app WIN32 target
COMPATIBILITY.md                                 # Document F11 System Tray / hidden-app behavior & disk-freeze protection

src/
├── core/
│   ├── protected_processes.hpp                  # Add isProtectedDiskFreezeProcess() & isProtectedWindowsSystemPath()
│   ├── protected_processes.cpp                  # Implement built-in disk-freeze allowlist/path matchers & expanded Win10/11 OS helpers
│   ├── process_selector.hpp                     # Add TerminationScope enum, WindowDescriptor::isMessageOnly, ProcessDescriptor::executablePath
│   ├── process_selector.cpp                     # Support OpenWindowsOnly (F2) vs OpenAndSystemTray (F11) + disk-freeze ancestor & OS-path guards
│   └── readme_content.cpp                       # Update Vietnamese (first) & English (second) guides with F11 & disk-freeze notes
└── win32/
    ├── hotkey_listener.hpp                      # Extend initialize() with Callback onF11, kHotkeyF11Id, kMsgFallbackF11, fallback/debounce flags
    ├── hotkey_listener.cpp                      # Register VK_F11 + WH_KEYBOARD_LL fallback & cleanup
    ├── tray_refresh.hpp                         # NEW: enumerateMessageOnlyWindows() & refreshNotificationAreaGhostIcons() noexcept
    ├── tray_refresh.cpp                         # NEW: HWND_MESSAGE enumeration & WOW64-safe silent WM_MOUSEMOVE tray cleanup
    ├── process_terminator.hpp                   # Add forceTerminateOpenAndTrayApps() noexcept alongside forceTerminateOpenApps()
    ├── process_terminator.cpp                   # Populate executablePath, support includeHiddenWindows flag, call tray_refresh after F11
    └── main.cpp                                 # Wire F11 callback to win32::forceTerminateOpenAndTrayApps()

tests/unit/
├── test_protected_processes.cpp                 # Test Deep Freeze, Shadow Defender, Toolwiz Time Freeze, peers & Windows system paths
├── test_process_selector.cpp                    # Test F2 tray preservation, F11 tray/hidden/HWND_MESSAGE termination, freeze/OS protection & trees
└── test_readme_content.cpp                      # Verify F11 & disk-freeze documentation in both Vietnamese & English sections
```

**Structure Decision**: Extends the existing two-layer C++17 CMake layout (`src/core/` portable logic vs `src/win32/` thin native adapters) with one small new Win32 helper pair (`src/win32/tray_refresh.hpp/.cpp`) so `process_terminator.cpp` stays well under the 300-line constitutional modularity target while keeping all selection and safety logic 100% unit-testable on macOS, Linux, and Windows.

## Complexity Tracking

No Constitution Check violations; table not required.
