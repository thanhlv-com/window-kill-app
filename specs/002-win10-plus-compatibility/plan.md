# Implementation Plan: Universal Windows 10+ Compatibility

**Branch**: `002-win10-plus-compatibility` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)  
**Input**: Feature specification from `/specs/002-win10-plus-compatibility/spec.md`

## Summary

Upgrade `window-kill-app` so a **single universal 32-bit (`x86`) static-linked Windows executable** runs cleanly out of the box across every supported desktop edition and architecture from **Windows 10 1507 (RTM) through Windows 11 24H2+** (Windows 10 32-bit natively, Windows 10/11 64-bit via WOW64, and Windows 10/11 ARM64 via built-in 32-bit emulation/Prism). Fix the four real-world compatibility gaps identified against `001-stealth-hotkey-utility`: (1) switch packaging/manifest from `amd64`-only to architecture-neutral universal `x86` with cross-bitness verification and early-Win10 `shcore` Per-Monitor DPI fallback, (2) detect and terminate open user applications across **all Virtual Desktops** via `IVirtualDesktopManager` (with classic-Win32 fallback), (3) resolve the **interactive user's Desktop** during Over-the-Shoulder UAC elevation (via launcher `--desktop-dir` handoff + `explorer.exe` shell-token `SHGetKnownFolderPath`, strictly never falling back to a separate Admin account's profile), and (4) expand the OS-aware protected process & shell window-class allowlists for Windows 10 (1507–22H2) and Windows 11 (21H2–24H2+), add optional Authenticode signing to GitHub Actions CI, and publish a clear Windows 10+ compatibility matrix.

## Technical Context

**Language/Version**: C++17 (portable core in `src/core/` with zero `<windows.h>` dependencies; thin native Win32 C API adapters in `src/win32/`)  
**Primary Dependencies**: Windows OS built-in SDK libraries only (`kernel32`, `user32`, `gdi32`, `shell32`, `advapi32`, `ole32`, `uuid`, `windowscodecs`, `dwmapi`), plus dynamic runtime resolution for `user32!SetProcessDpiAwarenessContext` and `shcore!SetProcessDpiAwareness`; zero third-party runtime dependencies  
**Storage**: Local Windows filesystem (`<Interactive User Known Desktop>\image\screenshot_YYYYMMDD_HHMMSS_mmm.png`); no database or config files  
**Testing**: CTest + zero-dependency C++17 unit test suite (`tests/unit/`) running on macOS/Linux/Windows, covering all portable core policies (startup, capture destination resolution, Virtual Desktop window selection, Win10/11 protected processes, screenshot naming), plus Windows 10/11 verification checklist ([quickstart.md](quickstart.md))  
**Target Platform**: Single universal 32-bit (`x86` / Win32) standalone `.exe` targeting Windows 10 (1507–22H2, x86/x64/ARM64) and Windows 11 (21H2–24H2+, x64/ARM64) — Home, Pro, Enterprise, Education, LTSC  
**Project Type**: Standalone Windows desktop background utility (single native `.exe`)  
**Performance Goals**: Stealth launch `<1s`; `F1` screenshot capture & PNG save `<1s` (5 rapid captures in 2s without collision); `F2` full force-termination sweep across all Virtual Desktops `<2s`; ~0% idle CPU  
**Constraints**: Zero external runtime DLLs (static CRT `/MT` on MSVC `-A Win32` or `-static` on MinGW-w64 `i686`); zero visible UI / Taskbar / System Tray / Task Manager Apps presence; strictly silent error handling; never write `F1` screenshots into a different Admin account's Desktop under OTS UAC; optional non-blocking Authenticode signing in CI; transparent documentation of OS-enforced limits (S Mode, unsigned Smart App Control Enforcement, Server Core)  
**Scale/Scope**: Incremental hardening of ~12 compact C++ source/header files, 1 manifest, 1 CMake toolchain, 1 CI workflow, 1 root `COMPATIBILITY.md`, and expanded unit test suites

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **Status**: `.specify/memory/constitution.md` remains the unfilled default template (no ratified project-specific constitution rules yet).
- **Pre-Research & Post-Design Gate Evaluation**:
  - **Simplicity & Minimal Dependencies**: PASS — Retains single CMake project, zero external packages/runtimes, built-in Win32/COM APIs only; universal 32-bit binary reduces distribution complexity to 1 file.
  - **Modularity & Testability**: PASS — New domain policies (interactive-user capture destination resolution `capture_destination.hpp/cpp`, Virtual Desktop inclusion rules in `process_selector.cpp`, expanded Win10/11 protected allowlists in `protected_processes.cpp`) live in portable `src/core/` and are unit-tested on any host OS via CTest.
  - **Safety & Privacy**: PASS — Expanded Win10/11 OS process & shell window protections prevent system instability across 1507–24H2+; strict OTS-UAC destination policy guarantees zero screenshot leakage to another Admin profile.
  - **Violations**: None.

## Project Structure

### Documentation (this feature)

```text
specs/002-win10-plus-compatibility/
├── plan.md                              # This file (/speckit-plan output)
├── research.md                          # Phase 0 technical research & WOW64/VDM/OTS-UAC decisions
├── data-model.md                        # Phase 1 extended domain entities & state transitions
├── quickstart.md                        # Phase 1 build, binary audit & Win10/11 verification guide
├── contracts/
│   └── compatibility-interface.md       # Phase 1 runtime, CLI handoff & optional signing contract
├── checklists/
│   └── requirements.md                  # Spec quality checklist (16/16 passing)
└── tasks.md                             # Phase 2 output (created by /speckit-tasks)
```

### Source Code & Distribution Changes (repository root)

```text
CMakeLists.txt                           # Add core/capture_destination.cpp & test_capture_destination.cpp
COMPATIBILITY.md                         # NEW: User-facing Windows 10+ compatibility matrix & OS limit guide

.github/workflows/
└── build-windows.yml                    # Switch to universal MSVC -A Win32 + optional Authenticode signing step

cmake/toolchains/
├── mingw-w64-i686.cmake                 # NEW: 32-bit universal MinGW-w64 cross-compilation toolchain
└── mingw-w64-x86_64.cmake               # Retained for reference / optional 64-bit builds

resources/
└── app.manifest                         # Change processorArchitecture="amd64" -> "*" for universal compatibility

src/
├── core/
│   ├── capture_destination.hpp          # NEW: Portable OTS-UAC interactive Desktop destination policy
│   ├── capture_destination.cpp          # NEW: Strict interactive-user path resolution (never leaks to Admin Desktop)
│   ├── protected_processes.hpp          # Existing header (unchanged API)
│   ├── protected_processes.cpp          # Expand Win10 (1507-22H2) & Win11 (21H2-24H2+) protected processes & shell classes
│   ├── process_selector.hpp             # Add WindowDescriptor::isOnOtherVirtualDesktop
│   └── process_selector.cpp             # Include real open windows on other Virtual Desktops while excluding suspended ghosts
└── win32/
    ├── main.cpp                         # Add shcore!SetProcessDpiAwareness fallback; forward --desktop-dir on elevation
    ├── elevation.hpp                    # Add parseDesktopDirArg() & quoteCommandLineArg() helpers; accept optional desktopDir in requestSelfElevation()
    ├── elevation.cpp                    # Forward --desktop-dir "<path>" via runas; clean CommandLineToArgvW parsing
    ├── screenshot_capture.hpp           # Accept optional forwardedDesktopDir parameter
    ├── screenshot_capture.cpp           # Resolve interactive user's Desktop via forwarded arg or explorer.exe shell token + SID check
    └── process_terminator.cpp           # Query IVirtualDesktopManager (with classic Win32 fallback) & enum UWP children on off-desktop windows

tests/unit/
├── test_main.cpp                        # Register new capture_destination test suite
├── test_capture_destination.cpp         # NEW: Unit tests for normal, split-token, OTS handoff, OTS direct, and silent-abort cases
├── test_protected_processes.cpp         # Add tests for Win10 1809/1909 & Win11 22H2/24H2 processes & shell classes
└── test_process_selector.cpp            # Add tests for Virtual Desktop Win32/UWP windows vs suspended cloaked ghosts
```

**Structure Decision**: Continue the clean two-layer architecture (`src/core/` portable domain logic vs `src/win32/` thin Win32 adapters) established in `001-stealth-hotkey-utility`. Adding `src/core/capture_destination.*` keeps the privacy-critical OTS-UAC desktop resolution rules completely deterministic and unit-testable on macOS/Linux/Windows, while keeping Win32 token/COM/shell calls isolated inside `src/win32/`.

## Complexity Tracking

No Constitution Check violations; table not required.
