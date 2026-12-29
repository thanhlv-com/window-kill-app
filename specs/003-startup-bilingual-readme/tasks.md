---

description: "Actionable, dependency-ordered tasks for Startup Bilingual readme.txt Generator"
---

# Tasks: Startup Bilingual `readme.txt` Generator

**Input**: Design documents from `/specs/003-startup-bilingual-readme/`  
**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [readme-file-contract.md](contracts/readme-file-contract.md), [quickstart.md](quickstart.md)

**Tests**: Unit tests for portable content generation and sibling path derivation (`tests/unit/test_readme_content.cpp`) are included to maintain CTest coverage across macOS, Linux, and Windows.

**Organization**: Tasks are grouped by user story (in priority order from `spec.md`) so each increment can be implemented and validated independently.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies on incomplete tasks)
- **[Story]**: User story label (`US1`, `US2`, `US3`) — present on user story tasks only
- Every task includes exact repository-relative file path(s)

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Confirm baseline unit test health before modifying source files

- [X] T001 Verify existing host CMake build and baseline CTest unit test suite pass cleanly using `CMakeLists.txt`

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Compiler UTF-8 encoding configuration and CMake target registration shared across all stories

**⚠️ CRITICAL**: Complete before implementing user story code

- [X] T002 Update `CMakeLists.txt` to pass `/utf-8` on MSVC for `window_kill_core`, `window-kill-app`, and `unit_tests`, and register `src/core/readme_content.cpp`, `src/win32/readme_writer.cpp`, and `tests/unit/test_readme_content.cpp`

**Checkpoint**: Foundation ready — MSVC compiles UTF-8 Vietnamese literals cleanly and all new targets are registered

---

## Phase 3: User Story 1 - Tự động tạo tệp hướng dẫn song ngữ `readme.txt` khi mở ứng dụng (Priority: P1) 🎯 MVP

**Goal**: Generate a UTF-8 (with BOM + CRLF) `readme.txt` in the exact same directory as `window-kill-app.exe`, with complete Vietnamese usage instructions first and English instructions second.

**Independent Test**: Run `unit_tests` verifying UTF-8 BOM, CRLF-only line endings, Vietnamese-before-English order, full topic coverage, and sibling path derivation; launch `window-kill-app.exe` in a clean folder and verify `readme.txt` renders Vietnamese cleanly in Windows Notepad.

### Implementation for User Story 1

- [X] T003 [P] [US1] Implement `core::buildBilingualReadmeUtf8Bytes()` (UTF-8 BOM `0xEF 0xBB 0xBF`, CRLF `\r\n`, Vietnamese section first, English section second covering `F1`, `F2`, Virtual Desktops, stealth mode, UAC/fallback, and Task Manager End Task) and `core::buildSiblingReadmePath()` in `src/core/readme_content.hpp` and `src/core/readme_content.cpp`
- [X] T004 [P] [US1] Create unit tests verifying UTF-8 BOM prefix, zero bare LF characters, Vietnamese-before-English ordering, required topics in both languages, and Unicode/spaces/root/invalid path handling for `buildSiblingReadmePath()` in `tests/unit/test_readme_content.cpp` (depends on T003)
- [X] T005 [US1] Create `win32::writeBilingualReadmeNextToExe()` resolving the `.exe` directory via `GetModuleFileNameW` (dynamic buffer up to 32,768 chars) and writing all UTF-8 bytes via `CreateFileW` + `WriteFile` in `src/win32/readme_writer.hpp` and `src/win32/readme_writer.cpp` (depends on T003)

**Checkpoint**: User Story 1 complete — bilingual `readme.txt` content and Win32 sibling writer are implemented and core logic is unit-tested

---

## Phase 4: User Story 2 - Luôn ghi đè `readme.txt` nếu tệp đã tồn tại sẵn (Priority: P1)

**Goal**: Always truncate and overwrite any existing `readme.txt` next to the `.exe` without prompts, including clearing the Read-only file attribute when permitted.

**Independent Test**: Pre-create a modified or Read-only `readme.txt` next to `window-kill-app.exe`, launch the app, and confirm its content is completely replaced by the latest bilingual guide without prompts.

### Implementation for User Story 2

- [X] T006 [US2] Ensure unconditional overwrite via `CREATE_ALWAYS` and attempt clearing `FILE_ATTRIBUTE_READONLY` via `GetFileAttributesW`/`SetFileAttributesW` before opening `readme.txt` in `src/win32/readme_writer.cpp` (depends on T005)

**Checkpoint**: User Story 2 complete — existing or read-only `readme.txt` files are overwritten silently

---

## Phase 5: User Story 3 - Xử lý lỗi ghi tệp im lặng và giữ nguyên tính ẩn nền (Priority: P2)

**Goal**: Run `readme.txt` creation exactly once per authoritative startup (after single-instance check and elevation/fallback resolution) and silently ignore write failures without disrupting `F1`/`F2` or showing UI.

**Independent Test**: Launch `window-kill-app.exe` in both Admin and Standard fallback modes (plus from a read-only folder); verify zero error popups, no Notepad window opened, no race condition during UAC handoff, and `F1`/`F2` keep working normally.

### Implementation for User Story 3

- [X] T007 [US3] Invoke `win32::writeBilingualReadmeNextToExe()` in `src/win32/main.cpp` immediately after `singleInstance.tryAcquire()` succeeds (and after `enableDebugPrivilege()` when elevated), keeping errors non-fatal and silent before initializing `HotkeyListener` (depends on T005, T006)

**Checkpoint**: User Story 3 complete — startup lifecycle guarantees stealth, silence, and zero dual-write races

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: Final host verification and contract audit

- [X] T008 Build cleanly and execute `ctest --test-dir build-tests --output-on-failure -V` verifying all unit tests pass with zero warnings across `src/core/` and `tests/unit/`
- [X] T009 [P] Audit `src/win32/readme_writer.cpp`, `src/win32/main.cpp`, and `CMakeLists.txt` against `specs/003-startup-bilingual-readme/contracts/readme-file-contract.md` and `specs/003-startup-bilingual-readme/quickstart.md`

---

## Dependencies & Execution Order

- **Phase 1 (Setup)** → **Phase 2 (Foundational)** → **Phase 3 (US1)** → **Phase 4 (US2)** → **Phase 5 (US3)** → **Phase 6 (Polish)**.
- Within **US1**: `T004` (`test_readme_content.cpp`) and `T005` (`readme_writer.*`) can proceed in parallel once `T003` (`readme_content.*`) is complete.

## Parallel Example: User Story 1

```bash
# After T003 completes, run unit tests authoring and Win32 writer implementation in parallel:
Task T004: Add unit tests in tests/unit/test_readme_content.cpp
Task T005: Implement Win32 writer in src/win32/readme_writer.hpp and src/win32/readme_writer.cpp
```

## Implementation Strategy

- **MVP Scope**: Phase 1 + Phase 2 + Phase 3 (US1) + Phase 4 (US2) + Phase 5 (US3) — all 9 tasks are compact and cohesively deliver the full feature cleanly in one pass.
