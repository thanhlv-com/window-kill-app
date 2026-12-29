# Tasks: Tái cấu trúc Toàn diện Mã nguồn theo Bộ Chuẩn Chất lượng (Code Standards)

**Input**: Design documents from `/specs/005-code-standards-refactor/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/module-boundaries.md](contracts/module-boundaries.md), [quickstart.md](quickstart.md)

**Tests**: Per Constitution Principle V, deterministic zero-dependency unit tests in `tests/unit/` (run via `ctest`) are **MANDATORY** for all `src/core/` additions or modifications. Changes to `src/win32/` include Windows 10/11 verification steps in [quickstart.md](quickstart.md).

**Organization**: Tasks are grouped by phase and user story (`US1`–`US4`) in Leaf-First order so every file hits `<= 250` lines, every directory hits `<= 15` items, and all 11 `code-standards` stages reach **0 Blockers and 0 Warnings**.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies)
- **[Story]**: Which user story this task belongs to (`US1`, `US2`, `US3`, `US4`)

## Path Conventions

- `src/core/`: Portable C++17 domain logic (zero `<windows.h>`)
- `src/win32/`: Thin Win32 adapters grouped into `system/`, `lifecycle/`, `capture/`, `termination/` plus `main.cpp`
- `tests/unit/`: Host-runnable CTest suite
- `.github/CODEOWNERS` & `*/README.md`: Stage 10 governance deliverables

---

## Phase 1: Setup & Baseline Verification

**Purpose**: Confirm clean baseline tests and ignore rules before modifying source files

- [X] T001 Verify `.gitignore` covers all C++/CMake build artifacts, binaries, and IDE metadata in `.gitignore`
- [X] T002 Run baseline host build and `ctest --test-dir build-tests --output-on-failure` via `CMakeLists.txt` to lock pre-refactor behavioral baseline

---

## Phase 2: Foundational (Shared Win32 System Leaf Layer)

**Purpose**: Create leaf RAII handle headers and shared executable-path helper required by all `src/win32/` adapter groups

**⚠️ CRITICAL**: Complete before refactoring `src/win32/lifecycle/`, `src/win32/capture/`, and `src/win32/termination/`

- [X] T003 [P] Create GDI RAII handles (`UniqueScreenDc`, `UniqueMemoryDc`, `UniqueBitmap`, `ScopedGdiSelection`) in `src/win32/system/gdi_handles.hpp`
- [X] T004 [P] Create refactored kernel/COM/hook/memory RAII handles (`UniqueHandle`, `UniqueLocalMem`, `UniqueModule`, `UniqueHook`, `ComPtr`, `CoTaskMemPtr`, `ComInitializer`) in `src/win32/system/raii_handles.hpp`
- [X] T005 [P] Extract shared executable path resolver (`getCurrentExecutablePath`) into `src/win32/system/executable_path.hpp` and `src/win32/system/executable_path.cpp`

**Checkpoint**: Shared Win32 leaf infrastructure ready — user story tasks can proceed cleanly

---

## Phase 3: User Story 1 - Behavior Preservation & Test Suite Modularization (Priority: P1) 🎯 MVP

**Goal**: Preserve 100% of existing product behavior while refactoring and splitting the host unit test suite so every test file is `<= 250` lines and every test case is `<= 50` lines

**Independent Test**: `ctest --test-dir build-tests --output-on-failure -V` runs all refactored test suites with 100% pass rate and 0 compiler warnings

- [X] T006 [P] [US1] Create shared process-selector test helpers (`containsPid`, `containsHandle`) in `tests/unit/test_process_helpers.hpp` and clean up `tests/unit/test_runner.hpp` and `tests/unit/test_main.cpp`
- [X] T007 [P] [US1] Refactor `tests/unit/test_startup_policy.cpp`, `tests/unit/test_screenshot_naming.cpp`, `tests/unit/test_capture_destination.cpp`, `tests/unit/test_readme_content.cpp`, and `tests/unit/test_protected_processes.cpp` for naming, constants, blank-line rhythm, `<= 120` chars, and `<= 50`-line test cases
- [X] T008 [US1] Split oversized `tests/unit/test_process_selector.cpp` (368 lines) into `tests/unit/test_process_selector_windows.cpp` and `tests/unit/test_process_selector_tray_and_freeze.cpp` (each `<= 250` lines, every test `<= 50` lines, updated for `KillPlanRequest` and adding `process_tree` coverage) and remove `tests/unit/test_process_selector.cpp` (depends on T006, T012)

**Checkpoint**: Host unit test suite modularized, compliant with Stages 1–9, and validating all core behaviors

---

## Phase 4: User Story 2 - Core & Win32 Leaf-First Modularization, Constants & Function Design (Priority: P1)

**Goal**: Modularize all oversized and complex core and Win32 capture/termination files (`<= 250` lines/file, `<= 50` lines/function, `<= 3` params, zero magic strings, zero duplicated logic)

**Independent Test**: Line-length audit confirms all `src/core/`, `src/win32/capture/`, and `src/win32/termination/` files are `<= 250` lines with zero `CORE-01..06`, `NAME-01..04`, or `FUNC-01..04` findings, and `ctest` passes 100%

- [X] T009 [P] [US2] Refactor `src/core/startup_policy.hpp`, `src/core/startup_policy.cpp`, `src/core/screenshot_naming.hpp`, `src/core/screenshot_naming.cpp`, `src/core/capture_destination.hpp`, and `src/core/capture_destination.cpp` (extract named constants, expand abbreviations, enforce `FMT-01..06`)
- [X] T010 [P] [US2] Refactor `src/core/readme_content.hpp` and `src/core/readme_content.cpp` (extract UTF-8 BOM, Vietnamese/English guide text, and `kReadmeFileName` to top-level constants so functions stay `<= 20` lines while preserving byte-for-byte UTF-8 BOM CRLF output)
- [X] T011 [P] [US2] Refactor `src/core/protected_processes.hpp` and `src/core/protected_processes.cpp` (add `isConsoleHostProcess`, decompose `isProtectedDiskFreezeProcess` into `<= 30`-line helpers, hoist constant lookup tables, enforce `FMT-01..06`)
- [X] T012 [US2] Extract portable process-tree index and traversal logic into `src/core/process_tree.hpp` and `src/core/process_tree.cpp`, and refactor `src/core/process_selector.hpp` and `src/core/process_selector.cpp` to accept `KillPlanRequest` (1 param) with `<= 35`-line helpers (depends on T011)
- [X] T013 [P] [US2] Split `src/win32/screenshot_capture.cpp` (290 lines) leaf-first into `src/win32/capture/desktop_resolver.hpp`, `src/win32/capture/desktop_resolver.cpp`, `src/win32/capture/wic_png_writer.hpp`, `src/win32/capture/wic_png_writer.cpp` (with `BitmapSurface` struct), `src/win32/capture/screenshot_capture.hpp`, and `src/win32/capture/screenshot_capture.cpp` (using `ScopedGdiSelection`)
- [X] T014 [P] [US2] Split `src/win32/process_terminator.cpp` (287 lines) leaf-first into `src/win32/termination/window_enumerator.hpp`, `src/win32/termination/window_enumerator.cpp`, `src/win32/termination/tray_refresh.hpp`, `src/win32/termination/tray_refresh.cpp` (sharing `queryWindowClassName`, flattened nesting, named constants), `src/win32/termination/process_terminator.hpp`, and `src/win32/termination/process_terminator.cpp` (using `KillPlanRequest`)

**Checkpoint**: All core and Win32 capture/termination modules modularized under `<= 250` lines with clean parameter objects

---

## Phase 5: User Story 3 - Lifecycle Adapters, Error Handling, Flat Formatting & RAII Hardening (Priority: P2)

**Goal**: Harden all lifecycle adapters and entrypoint (`single_instance`, `elevation`, `readme_writer`, `hotkey_listener`, `main`) with 100% RAII cleanup, flattened nesting (`<= 3` levels), zero duplication, named constants, explicit WHY comments on silent `noexcept` catches, and updated build graph

**Independent Test**: Static audit confirms 0 `ERR-01..02`, `FMT-01..06`, `CMT-01..03`, `SEC-01..03`, and `PERF-02..03` findings across all `src/win32/` files and zero stale flat files left behind

- [X] T015 [P] [US3] Refactor `src/win32/lifecycle/single_instance.hpp`, `src/win32/lifecycle/single_instance.cpp`, `src/win32/lifecycle/elevation.hpp`, `src/win32/lifecycle/elevation.cpp`, `src/win32/lifecycle/readme_writer.hpp`, and `src/win32/lifecycle/readme_writer.cpp` (RAII `UniqueHandle`/`UniqueLocalMem`, shared `getCurrentExecutablePath`, named constants, guard clauses, WHY comments)
- [X] T016 [P] [US3] Refactor `src/win32/lifecycle/hotkey_listener.hpp` and `src/win32/lifecycle/hotkey_listener.cpp` (`HotkeyCallbacks` 2-param `initialize`, data-driven `std::array<HotkeyBinding, 3>` replacing 3x duplication, flattened `<= 3`-level nesting in `lowLevelKeyboardProc`)
- [X] T017 [US3] Refactor `src/win32/main.cpp` (RAII `UniqueModule`, named DPI/DLL constants, `HotkeyCallbacks`, updated `win32/<group>/` includes), remove superseded flat files in `src/win32/`, and update `CMakeLists.txt` with all new/moved source and test targets (depends on T003, T004, T005, T008, T012, T013, T014, T015, T016)

**Checkpoint**: Full codebase refactored with unified RAII resource hygiene, flat structure, and updated CMake build

---

## Phase 6: User Story 4 - Stage 10 Governance Docs & Stage 11 Verification Gate (Priority: P2)

**Goal**: Add Stage 10 module boundary documentation and ownership declarations, run full automated verification, and persist the Stage 11 Quality Audit Report with verdict `APPROVE` (0 Blockers, 0 Warnings)

**Independent Test**: Automated scripts pass with 0 errors and 0 warnings, host build + `ctest` pass with 0 warnings, and `specs/005-code-standards-refactor/audit-report.md` records `0 Blockers`, `0 Warnings`, and `✅ APPROVE`

- [X] T018 [P] [US4] Create module boundary docs in `src/core/README.md`, `src/win32/README.md`, and `tests/unit/README.md`, and ownership rules in `.github/CODEOWNERS`
- [X] T019 [US4] Reconfigure and build host targets (`window_kill_core`, `unit_tests`) with strict warnings (`-Wall -Wextra -Wpedantic`), run `ctest --test-dir build-tests --output-on-failure -V`, and execute automated 11-stage verification (file length `<= 250`, folder fan-out `<= 15` & depth `<= 5`, line length `<= 120`, formatting/braces/nesting/function-length/param-count/DAG checks) across `src/` and `tests/` (depends on T017, T018)
- [X] T020 [US4] Persist the standardized Stage 11 Quality Audit Report in `specs/005-code-standards-refactor/audit-report.md` with per-stage results, remediation evidence, automated check outputs, and `APPROVE` gate verdict (depends on T019)

**Checkpoint**: Governance deliverables and Stage 11 Quality Audit Report complete and verified

---

## Phase 7: Polish & Cross-Cutting Constitutional Verification

**Purpose**: Final cross-checks across build workflows, compatibility documentation, and clean-room verification

- [X] T021 [P] Verify `COMPATIBILITY.md` and `.github/workflows/build-windows.yml` remain aligned with refactored `CMakeLists.txt` targets and Windows 10/11 PE32 static binary requirements
- [X] T022 Run final clean host rebuild, `ctest --test-dir build-tests --output-on-failure -V`, and full automated static 11-stage audit to confirm 0 Blockers, 0 Warnings, and 0 regressions

---

## Dependencies & Execution Order

### Phase Dependencies

- **Phase 1 (Setup)**: Starts immediately.
- **Phase 2 (Foundational)**: Starts immediately after Phase 1 — creates `src/win32/system/` leaf headers required by Phases 4–5.
- **Phase 4 (`src/core/` tasks T009–T012)** and **Phase 3 (`tests/unit/` tasks T006–T007)** can run in parallel; `T008` depends on `T012` (`KillPlanRequest` & `process_tree` signature).
- **Phase 4 (`src/win32/capture/` T013, `src/win32/termination/` T014)** and **Phase 5 (`src/win32/lifecycle/` T015–T016)** depend on Phase 2 (`T003`–`T005`) and `T012` (`KillPlanRequest`), and can run in parallel with each other.
- **T017 (`main.cpp`, flat-file cleanup, `CMakeLists.txt`)** integrates Phases 2–5.
- **Phase 6 (US4: `T018`–`T020`)** completes Stage 10 governance docs and Stage 11 automated verification & `audit-report.md`.
- **Phase 7 (Polish: `T021`–`T022`)** performs final constitutional and CI alignment checks.

### Parallel Opportunities

- `T003`, `T004`, `T005` (Win32 leaf system files) run in parallel.
- `T009`, `T010`, `T011` (`src/core/` independent modules) + `T006`, `T007` (independent test files) run in parallel.
- `T013`, `T014`, `T015`, `T016` (independent `src/win32/` capability groups) run in parallel once Phase 2 and `T012` are complete.
- `T018` (governance READMEs + `CODEOWNERS`) runs independently in parallel with code tasks.

### Implementation Strategy

1. **MVP First**: Complete Phases 1–4 (`src/core/` + `tests/unit/` + `src/win32/` splits) and verify host `ctest` passes 100%.
2. **Full Hardening**: Complete Phase 5 (`lifecycle/`, `main.cpp`, `CMakeLists.txt`, remove superseded flat Win32 files).
3. **Governance & Gate**: Complete Phases 6–7 (`README.md`, `.github/CODEOWNERS`, full automated 11-stage checks, `audit-report.md`).
