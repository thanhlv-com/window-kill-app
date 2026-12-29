# Implementation Plan: Stealth Hotkey Utility (Windows C/C++ `.exe`)

**Branch**: `001-stealth-hotkey-utility` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/001-stealth-hotkey-utility/spec.md`

## Summary

Build a standalone, zero-dependency 64-bit Windows native executable (`window-kill-app.exe`) written in **C++17** using native Win32 APIs and CMake. The application runs completely hidden in the background (GUI subsystem + `HWND_MESSAGE` window, absent from Taskbar, `Alt+Tab`, System Tray, and Task Manager **Apps**, visible only in **Background processes / Details**), enforces single-instance execution per session, requests Administrator elevation on startup with automatic silent fallback to standard-user mode when UAC is declined/unavailable, captures full high-DPI multi-monitor PNG screenshots to `<Desktop>\image` on `F1`, and forcefully terminates all open-window user applications (including multi-process trees, UWP hosted apps, hung/unsaved apps, and File Explorer folder windows) on `F2` while preserving Windows Desktop/Taskbar, core OS processes, tray-only background apps, and itself.

## Technical Context

**Language/Version**: C++17 (native Win32 C APIs + RAII wrappers; user-mandated C or C++ per `FR-001`)

**Primary Dependencies**: Windows OS built-in SDK libraries only (`kernel32`, `user32`, `gdi32`, `shell32`, `advapi32`, `ole32`, `windowscodecs`, `dwmapi`); zero third-party runtime dependencies; CMake 3.20+ build system (MSVC on Windows, MinGW-w64 `x86_64-w64-mingw32-g++` for Windows native or macOS/Linux cross-compilation)

**Storage**: Local Windows filesystem (`<User Known Desktop>\image\screenshot_YYYYMMDD_HHMMSS_mmm.png` created on demand); no database or config files required

**Testing**: CTest + lightweight zero-dependency C++17 unit test suite running on any host OS (macOS/Linux/Windows) for portable core modules (`src/core/`), plus Windows 10/11 end-to-end manual/automated verification checklist ([quickstart.md](quickstart.md))

**Target Platform**: Windows 10 and Windows 11 (x64, static-linked standalone `.exe`)

**Project Type**: Standalone Windows desktop background utility (single native `.exe`)

**Performance Goals**: Stealth background startup & process-list visibility `<1s`; `F1` screenshot capture + PNG save `<1s` (supporting 5+ rapid captures in 2s with zero collisions); `F2` full force-termination sweep `<2s`; ~0% idle CPU via event-driven Win32 message loop

**Constraints**: Zero external runtime DLLs (static CRT linking `/MT` or `-static`); zero visible UI / console / Taskbar / System Tray / Task Manager Apps presence; `asInvoker` manifest with programmatic `runas` self-elevation + silent standard-user fallback; Per-Monitor V2 DPI awareness; strict Windows OS/shell/self protection during `F2`

**Scale/Scope**: Single-user Windows desktop utility; ~10 compact, modular source files (<250 lines each) cleanly split between portable core logic and Win32 adapters

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **Status**: `.specify/memory/constitution.md` currently contains the unfilled default template (no ratified project-specific constitution rules yet).
- **Pre-Research & Post-Design Gate Evaluation**:
  - **Simplicity & Minimal Dependencies**: PASS — Single CMake project, zero external packages/runtimes, built-in Win32 & WIC APIs only.
  - **Modularity & Testability**: PASS — Business rules (elevation/fallback state machine, protected-process allowlist, window/process-tree selection, unique timestamped screenshot naming) are isolated in portable `src/core/` for cross-platform unit testing via CTest, separated from thin Win32 adapters in `src/win32/`.
  - **Safety & Stability**: PASS — Hardcoded protected OS process allowlist, Session 0 exclusion, `explorer.exe` window-only `WM_CLOSE` handling, and self-PID exclusion prevent system instability.
  - **Violations**: None.

## Project Structure

### Documentation (this feature)

```text
specs/001-stealth-hotkey-utility/
├── plan.md              # This file (/speckit-plan command output)
├── research.md          # Phase 0 output (/speckit-plan command)
├── data-model.md        # Phase 1 output (/speckit-plan command)
├── quickstart.md        # Phase 1 output (/speckit-plan command)
├── contracts/
│   └── runtime-interface.md  # Phase 1 runtime & OS interaction contract
├── checklists/
│   └── requirements.md  # Specification quality validation checklist
└── tasks.md             # Phase 2 output (/speckit-tasks command - NOT created by /speckit-plan)
```

### Source Code (repository root)

```text
CMakeLists.txt                           # Root CMake build (portable core + tests + Windows .exe target)
cmake/
└── toolchains/
    └── mingw-w64-x86_64.cmake           # Cross-compilation toolchain for building .exe on macOS/Linux

resources/
├── app.manifest                         # asInvoker execution level + PerMonitorV2 DPI awareness + Win10/11 compat
└── app.rc                               # Embeds app.manifest & Windows version metadata into the .exe

src/
├── core/                                # Portable C++17 domain logic (zero <windows.h>, unit-tested everywhere)
│   ├── startup_policy.hpp               # Single-instance + UAC elevation + standard fallback state machine
│   ├── startup_policy.cpp
│   ├── protected_processes.hpp          # Protected OS/shell process list & generic-host classifier
│   ├── protected_processes.cpp
│   ├── process_selector.hpp             # Open-window filtering, UWP child extraction, Explorer split, process-tree expansion
│   ├── process_selector.cpp
│   ├── screenshot_naming.hpp            # Deterministic timestamped PNG naming with same-ms collision avoidance
│   └── screenshot_naming.cpp
└── win32/                               # Thin native Windows adapters (compiled only for Windows target)
    ├── raii_handles.hpp                 # RAII guards for HANDLE, HDC, HBITMAP, HHOOK, COM ptrs
    ├── single_instance.hpp              # Local\ per-session mutex with ERROR_ALREADY_EXISTS / ERROR_ACCESS_DENIED handling
    ├── single_instance.cpp
    ├── elevation.hpp                    # Token elevation query, ShellExecuteExW("runas"), SeDebugPrivilege
    ├── elevation.cpp
    ├── hotkey_listener.hpp              # HWND_MESSAGE + RegisterHotKey(MOD_NOREPEAT) + WH_KEYBOARD_LL fallback
    ├── hotkey_listener.cpp
    ├── screenshot_capture.hpp           # SHGetKnownFolderPath(Desktop) + virtual screen BitBlt + WIC PNG encoder
    ├── screenshot_capture.cpp
    ├── process_terminator.hpp           # EnumWindows, DWM cloaking, Toolhelp snapshot, TerminateProcess, Explorer WM_CLOSE
    ├── process_terminator.cpp
    └── main.cpp                         # wWinMain entry point, DPI awareness, wiring all modules silently

tests/
└── unit/                                # Host-runnable CTest unit tests (macOS / Linux / Windows)
    ├── test_runner.hpp                  # Minimal zero-dependency assertion & test registry header
    ├── test_main.cpp
    ├── test_startup_policy.cpp          # Tests elevation, UAC decline fallback, duplicate launch, --no-elevate
    ├── test_protected_processes.cpp     # Tests OS process protection, case-insensitivity, generic host detection
    ├── test_process_selector.cpp        # Tests open windows, minimized vs tray-only, Explorer, UWP, multi-process trees, self/Session 0 safety
    └── test_screenshot_naming.cpp       # Tests timestamp formatting, rapid burst uniqueness, collision suffixes
```

**Structure Decision**: Selected a single native C++ CMake project with strict core/platform separation (`src/core/` vs `src/win32/`). This keeps the codebase compact and idiomatic while guaranteeing that all non-trivial decision logic (process-tree killing safety, UAC fallback state machine, filename uniqueness) can be rigorously unit-tested directly on the macOS development host via CTest as well as on Windows, and compiled cleanly into a single static-linked Windows x64 `.exe`.

## Complexity Tracking

No Constitution Check violations; table not required.
