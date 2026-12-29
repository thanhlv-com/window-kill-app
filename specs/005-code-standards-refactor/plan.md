# Implementation Plan: Tái cấu trúc Toàn diện Mã nguồn theo Bộ Chuẩn Chất lượng (Code Standards)

**Branch**: `005-code-standards-refactor` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/005-code-standards-refactor/spec.md`

## Summary

Execute a behavior-preserving, full 11-stage `code-standards` refactoring across all product source files (`src/core/`, `src/win32/`) and host unit tests (`tests/unit/`) to achieve **0 Blockers and 0 Warnings** across all applicable rules. Key structural work includes Leaf-First splitting of oversized files to `<= 250` lines (`process_selector.cpp`, `screenshot_capture.cpp`, `process_terminator.cpp`, `raii_handles.hpp`, `test_process_selector.cpp`), sub-grouping `src/win32/` into 4 capability folders to stay `<= 15` direct items per folder while honoring Constitution Principle I, grouping >3-parameter APIs into parameter objects (`KillPlanRequest`, `HotkeyCallbacks`, `BitmapSurface`), eliminating duplicated Win32 helpers and magic strings, flattening deep nesting, replacing manual resource frees with RAII wrappers, adding module `README.md` files and `.github/CODEOWNERS`, and persisting the finalized `audit-report.md`.

## Technical Context

**Language/Version**: C++17 (`CMAKE_CXX_STANDARD 17`, `CMAKE_CXX_EXTENSIONS OFF`)

**Primary Dependencies**: Standard C++17 library only for `src/core/` & `tests/unit/`; built-in Windows SDK libraries only (`user32`, `gdi32`, `shell32`, `advapi32`, `ole32`, `uuid`, `windowscodecs`, `dwmapi`) for `src/win32/`. Zero third-party runtime dependencies.

**Storage**: Local filesystem only (`<Interactive User Desktop>\image\screenshot_*.png`, `<exe-dir>\readme.txt`); zero external config files or databases.

**Testing**: Zero-dependency C++17 host unit test runner (`tests/unit/test_runner.hpp`) executed via `ctest --output-on-failure -V` with `-Wall -Wextra -Wpedantic` (Clang/GCC) and `/W4 /permissive- /utf-8` (MSVC).

**Target Platform**: Windows 10 (1507–22H2 on x86/x64/ARM64) and Windows 11 (21H2–24H2+ on x64/ARM64) as a single static PE32 (`x86`) binary; host unit tests run natively on macOS/Linux/Windows.

**Project Type**: Native Windows stealth desktop utility with portable static core library (`window_kill_core`) and native GUI executable (`window-kill-app.exe`).

**Performance Goals**: Stealth startup `< 1s`; bilingual `readme.txt` write `< 50ms`; `F1` screenshot capture `< 1s` (5+ rapid captures in 2s without collisions); `F2`/`F11` termination sweep `< 2s`; near-zero idle CPU.

**Constraints**: Strict `<= 250` lines per target file (300 hard cap only for justified pure-data exceptions), `0 Blockers` & `0 Warnings` across all 11 `code-standards` stages, zero visible UI / silent failure on every error path, single static PE32 executable without external CRT DLLs.

**Scale/Scope**: 36 baseline files (~3,385 LOC) refactored into ~44 compact modular files (~3,400–3,700 LOC total) plus 3 module `README.md` files, `.github/CODEOWNERS`, updated `CMakeLists.txt`, and `specs/005-code-standards-refactor/audit-report.md`.

## Constitution Check

*GATE: Evaluated before Phase 0 research and re-checked after Phase 1 design — ALL PASS.*

- **I. Portable Core & Thin Win32 Separation**: **PASS** — `src/core/` remains 100% portable C++17 with zero `<windows.h>` dependencies (`process_tree.{hpp,cpp}` stays purely portable). All Win32 API/COM/GDI/hook code remains isolated under `src/win32/` with every resource wrapped in RAII (`src/win32/system/raii_handles.hpp` and `gdi_handles.hpp`).
- **II. Zero-Dependency Universal Standalone Binary**: **PASS** — Zero new libraries or runtime dependencies; `CMakeLists.txt` preserves MSVC `/MT` static CRT, MinGW `-static`, PE32 x86 target, and built-in Windows SDK link libraries only.
- **III. Stealth Operation & Strictly Silent Resilience**: **PASS** — Zero UI/console/Taskbar/System Tray footprint added; `SetErrorMode`, single-instance mutex, UAC elevation/fallback, and `noexcept` silent error boundaries remain 100% preserved.
- **IV. OS Safety, Process Protection & User Privacy**: **PASS** — All Windows 10/11 system/shell/self protections, Explorer `WM_CLOSE`, suspended UWP exclusion, disk-freeze allowlists/ancestor checks, and interactive-user Desktop OTS UAC isolation remain behaviorally identical.
- **V. Host-Testable Core & CI Binary Verification**: **PASS** — All `src/core/` changes (including `KillPlanRequest` and `process_tree`) are covered by deterministic `tests/unit/` CTest cases compiling cleanly with zero warnings; `quickstart.md` documents Windows 10/11 verification steps for the `src/win32/` modularization.
- **VI. Simplicity & Focused Modularity**: **PASS** — Every source and test file targets `<= 250` lines (stricter than the `< 300` Constitution target), with zero speculative abstractions or dead code. No OS support limits changed, so `COMPATIBILITY.md` stays accurate (verified during polish).

## Project Structure

### Documentation (this feature)

```text
specs/005-code-standards-refactor/
├── spec.md              # Feature specification & clarifications
├── plan.md              # This file (/speckit-plan output)
├── research.md          # Phase 0 baseline audit & refactoring decisions
├── data-model.md        # Phase 1 parameter objects & governance entities
├── quickstart.md        # Phase 1 host & Windows 10/11 verification guide
├── contracts/
│   └── module-boundaries.md  # Phase 1 DAG, module public APIs & gate contract
├── checklists/
│   └── requirements.md  # Spec quality checklist (16/16 passed)
├── tasks.md             # Phase 2 task breakdown (/speckit-tasks output)
└── audit-report.md      # Stage 11 Quality Audit Report (/speckit-implement output)
```

### Source Code (repository root)

```text
.github/
├── CODEOWNERS
└── workflows/
    └── build-windows.yml

src/
├── core/                             # 15 direct items (<= 15 limit)
│   ├── README.md
│   ├── capture_destination.hpp
│   ├── capture_destination.cpp
│   ├── process_selector.hpp
│   ├── process_selector.cpp
│   ├── process_tree.hpp
│   ├── process_tree.cpp
│   ├── protected_processes.hpp
│   ├── protected_processes.cpp
│   ├── readme_content.hpp
│   ├── readme_content.cpp
│   ├── screenshot_naming.hpp
│   ├── screenshot_naming.cpp
│   ├── startup_policy.hpp
│   └── startup_policy.cpp
└── win32/                            # 6 direct items (<= 15 limit, depth <= 3)
    ├── README.md
    ├── main.cpp
    ├── system/                       # 4 items
    │   ├── raii_handles.hpp
    │   ├── gdi_handles.hpp
    │   ├── executable_path.hpp
    │   └── executable_path.cpp
    ├── lifecycle/                    # 8 items
    │   ├── single_instance.hpp
    │   ├── single_instance.cpp
    │   ├── elevation.hpp
    │   ├── elevation.cpp
    │   ├── hotkey_listener.hpp
    │   ├── hotkey_listener.cpp
    │   ├── readme_writer.hpp
    │   └── readme_writer.cpp
    ├── capture/                      # 6 items
    │   ├── desktop_resolver.hpp
    │   ├── desktop_resolver.cpp
    │   ├── wic_png_writer.hpp
    │   ├── wic_png_writer.cpp
    │   ├── screenshot_capture.hpp
    │   └── screenshot_capture.cpp
    └── termination/                  # 6 items
        ├── tray_refresh.hpp
        ├── tray_refresh.cpp
        ├── window_enumerator.hpp
        ├── window_enumerator.cpp
        ├── process_terminator.hpp
        └── process_terminator.cpp

tests/
└── unit/                             # 11 direct items (<= 15 limit)
    ├── README.md
    ├── test_runner.hpp
    ├── test_main.cpp
    ├── test_process_helpers.hpp
    ├── test_capture_destination.cpp
    ├── test_process_selector_windows.cpp
    ├── test_process_selector_tray_and_freeze.cpp
    ├── test_protected_processes.cpp
    ├── test_readme_content.cpp
    ├── test_screenshot_naming.cpp
    └── test_startup_policy.cpp
```

**Structure Decision**: Retain Constitution Principle I's `src/core/`, `src/win32/`, and `tests/unit/` top-level architecture while sub-grouping `src/win32/` by capability (`system/`, `lifecycle/`, `capture/`, `termination/`) so every directory satisfies `DIR-02` (`<= 15` direct items, max depth 3) and every file satisfies `CORE-01` (`<= 250` lines) with a strict acyclic DAG (`DIR-03`).

## Complexity Tracking

No Constitution violations — table intentionally empty.
