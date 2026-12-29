---

description: "Actionable, dependency-ordered task list for Stealth Hotkey Utility (Windows C++17 .exe)"
---

# Tasks: Stealth Hotkey Utility (Windows C/C++ `.exe`)

**Input**: Design documents from `/specs/001-stealth-hotkey-utility/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/runtime-interface.md](contracts/runtime-interface.md), [quickstart.md](quickstart.md)

**Tests**: Portable C++17 CTest unit tests for `src/core/` are included per `plan.md` and `quickstart.md` so all core logic can be verified directly on macOS, Linux, and Windows alongside end-to-end Windows `.exe` validation.

**Organization**: Tasks are grouped by user story (`US1`, `US2`, `US3`) to enable independent implementation and testing of each increment.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies on incomplete tasks)
- **[Story]**: User story label (`[US1]`, `[US2]`, `[US3]`) — used only in User Story phases
- Exact repository-relative file paths are included in every task

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Initialize CMake project structure, Windows manifest/resources, and MinGW-w64 cross-compilation toolchain

- [X] T001 Create repository directory structure (`src/core/`, `src/win32/`, `resources/`, `cmake/toolchains/`, `tests/unit/`) per `specs/001-stealth-hotkey-utility/plan.md`
- [X] T002 Create root CMake configuration building portable `window_kill_core` static library, CTest `unit_tests` target, and static-linked Windows x64 GUI executable `window-kill-app.exe` in `CMakeLists.txt`
- [X] T003 [P] Create MinGW-w64 x86_64 cross-compilation toolchain with static CRT/libgcc/libstdc++ and `-mwindows` GUI subsystem flags in `cmake/toolchains/mingw-w64-x86_64.cmake`
- [X] T004 [P] Create Windows application manifest declaring `asInvoker` execution level, `PerMonitorV2` DPI awareness, and Windows 10/11 compatibility GUIDs in `resources/app.manifest`
- [X] T005 [P] Create Windows resource script embedding `resources/app.manifest` and binary version metadata in `resources/app.rc`

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Shared test harness, Win32 RAII safety primitives, and global hotkey message-only window infrastructure required by all user stories

**⚠️ CRITICAL**: Complete Phase 2 before starting User Story phases.

- [X] T006 [P] Implement zero-dependency C++17 unit test registry, assertion macros, and test runner entrypoint in `tests/unit/test_runner.hpp` and `tests/unit/test_main.cpp`
- [X] T007 [P] Implement Win32 RAII resource wrappers (`UniqueHandle`, `UniqueDc`, `UniqueBitmap`, `UniqueHook`, `ComPtr`, `CoTaskMemPtr`, `ComInitializer`) in `src/win32/raii_handles.hpp`
- [X] T008 Implement hidden `HWND_MESSAGE` global hotkey listener (`RegisterHotKey` with `MOD_NOREPEAT` for `F1`/`F2`, automatic `WH_KEYBOARD_LL` fallback on registration conflict, callback dispatch, and silent message loop) in `src/win32/hotkey_listener.hpp` and `src/win32/hotkey_listener.cpp`

**Checkpoint**: Foundation ready — user story implementation can proceed in priority order or in parallel.

---

## Phase 3: User Story 1 - Chạy nền ẩn hoàn toàn trên Windows (Priority: P1) 🎯 MVP

**Goal**: Deliver a standalone Windows GUI `.exe` that launches completely hidden (no window, Taskbar, `Alt+Tab`, System Tray, or Task Manager **Apps** entry — visible only in **Background processes / Details**), enforces per-session single-instance execution across integrity levels, and requests Administrator elevation by default with automatic silent fallback to standard-user mode when declined or unavailable.

**Independent Test**: Run unit tests for `startup_policy` via CTest; on Windows 10/11 launch `window-kill-app.exe` (both approving and declining UAC, and double-launching a second time) and confirm stealth visibility, single process in Task Manager **Details**, zero popups/errors, and clean termination via Task Manager.

### Implementation & Unit Tests for User Story 1

- [X] T009 [P] [US1] Implement portable `StartupContext` and `StartupDecision` state machine (already-running exit, elevation request, elevated run, standard-user fallback, `--no-elevate` guard) in `src/core/startup_policy.hpp` and `src/core/startup_policy.cpp`
- [X] T010 [P] [US1] Implement per-session single-instance mutex guard (`Local\WindowKillApp_SingleInstance_v1`, handling both `ERROR_ALREADY_EXISTS` and cross-integrity `ERROR_ACCESS_DENIED`) in `src/win32/single_instance.hpp` and `src/win32/single_instance.cpp`
- [X] T011 [P] [US1] Implement Windows elevation helper (token `TokenElevation` query, `ShellExecuteExW` `runas` with `--no-elevate` and `SEE_MASK_FLAG_NO_UI`, and `SeDebugPrivilege` enablement) in `src/win32/elevation.hpp` and `src/win32/elevation.cpp`
- [X] T012 [US1] Implement `wWinMain` entrypoint wiring Per-Monitor V2 DPI fallback, `StartupPolicy`, `SingleInstance`, `Elevation`, silent error suppression, and `HotkeyListener` message loop in `src/win32/main.cpp`
- [X] T013 [P] [US1] Add unit tests covering all `StartupPolicy` transitions (duplicate launch, already elevated, UAC approved handoff, UAC declined fallback, `--no-elevate` flag) in `tests/unit/test_startup_policy.cpp`

**Checkpoint**: User Story 1 (stealth background `.exe` with single-instance + flexible elevation/fallback) is independently testable and constitutes the MVP foundation.

---

## Phase 4: User Story 2 - Chụp ảnh màn hình nhanh bằng phím F1 (Priority: P1)

**Goal**: Pressing global hotkey `F1` from any screen or focused application silently captures the full high-DPI multi-monitor virtual desktop and saves a unique timestamped PNG file into `<User Desktop>\image\`, auto-creating the folder when absent without interrupting focus or displaying any UI.

**Independent Test**: Run unit tests for `screenshot_naming` via CTest; on Windows 10/11 delete `Desktop\image`, focus any application, press `F1` once and then 5 times within 2 seconds, and verify `Desktop\image` is created with 6 distinct valid PNG captures and zero popups or focus loss.

### Implementation & Unit Tests for User Story 2

- [X] T014 [P] [US2] Implement deterministic local-timestamp PNG filename generator (`screenshot_YYYYMMDD_HHMMSS_mmm.png` with `_01`/`_02` same-millisecond collision suffixes and injectable file-exists predicate) in `src/core/screenshot_naming.hpp` and `src/core/screenshot_naming.cpp`
- [X] T015 [US2] Implement Win32 full virtual-desktop screenshot capture (`SHGetKnownFolderPath(FOLDERID_Desktop)` + `\image` auto-creation, multi-monitor `BitBlt(SRCCOPY | CAPTUREBLT)`, and WIC `IWICImagingFactory` PNG encoding with silent failure handling) in `src/win32/screenshot_capture.hpp` and `src/win32/screenshot_capture.cpp`
- [X] T016 [US2] Wire `F1` hotkey callback to silent screenshot capture in `src/win32/main.cpp`
- [X] T017 [P] [US2] Add unit tests for `ScreenshotNaming` (timestamp formatting, zero-padding, rapid same-millisecond bursts, existing-file collision suffixes) in `tests/unit/test_screenshot_naming.cpp`

**Checkpoint**: User Stories 1 and 2 work together cleanly — stealth `.exe` captures crisp multi-monitor PNG screenshots to `Desktop\image` on `F1`.

---

## Phase 5: User Story 3 - Ép buộc đóng tất cả ứng dụng đang mở bằng phím F2 (Priority: P2)

**Goal**: Pressing global hotkey `F2` immediately and forcefully terminates all open-window user applications (including minimized Taskbar windows, hung/unsaved apps, UWP hosted apps, multi-process browser trees) and closes open File Explorer folder windows while preserving Desktop/Taskbar, core Windows OS processes, tray-only background apps, and this utility itself.

**Independent Test**: Run unit tests for `protected_processes` and `process_selector` via CTest; on Windows 10/11 open 5+ apps (unsaved Notepad, multi-tab browser, File Explorer folder, UWP Calculator, elevated cmd.exe) plus a tray-only app, press `F2`, and confirm all open-window apps terminate within 2 seconds without dialogs while Desktop/Taskbar, the tray-only app, and `window-kill-app.exe` remain alive and responsive.

### Implementation & Unit Tests for User Story 3

- [X] T018 [P] [US3] Implement protected Windows OS/shell process allowlist, shell desktop/taskbar window-class filter, File Explorer window classifier (`CabinetWClass`/`ExploreWClass`), and generic-host classifier in `src/core/protected_processes.hpp` and `src/core/protected_processes.cpp`
- [X] T019 [US3] Implement portable `ProcessSelector` (`WindowDescriptor`, `ProcessDescriptor`, `KillPlan`: visible/minimized vs tray-only filtering, DWM cloaking exclusion, UWP `ApplicationFrameHost` child PID extraction, File Explorer window separation, same-image ancestor & full descendant tree expansion, self/Session-0/protected-list exclusion) in `src/core/process_selector.hpp` and `src/core/process_selector.cpp`
- [X] T020 [US3] Implement Win32 window/process enumerator and force-terminator (`EnumWindows`, `DwmGetWindowAttribute`, `EnumChildWindows`, `CreateToolhelp32Snapshot`, `ProcessIdToSessionId`, direct `TerminateProcess` with silent `ERROR_ACCESS_DENIED` skip, File Explorer `PostMessageW(WM_CLOSE)`, and atomic re-entrancy guard) in `src/win32/process_terminator.hpp` and `src/win32/process_terminator.cpp`
- [X] T021 [US3] Wire `F2` hotkey callback to non-overlapping force-termination sweep in `src/win32/main.cpp`
- [X] T022 [P] [US3] Add unit tests for `ProtectedProcesses` (OS process protection, ASCII case-insensitivity, generic host detection, shell vs Explorer window classes) in `tests/unit/test_protected_processes.cpp`
- [X] T023 [P] [US3] Add unit tests for `ProcessSelector` (multi-process browser trees, UWP `ApplicationFrameHost` child extraction, File Explorer vs Desktop/Taskbar separation, minimized Taskbar vs tray-only preservation, self-PID & Session-0 safety, generic-host boundary) in `tests/unit/test_process_selector.cpp`

**Checkpoint**: All 3 user stories are complete and independently testable.

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: Repository hygiene, compiler warning cleanup, cross-platform unit test verification, Windows `.exe` build verification, and final contract audit

- [X] T024 [P] Add `.gitignore` excluding build directories (`build*/`), object files, and generated binaries (`*.exe`, `*.obj`, `*.pdb`) in `.gitignore`
- [X] T025 Build and execute full CTest unit test suite on host (`cmake -S . -B build-tests -DBUILD_TESTING=ON && cmake --build build-tests && ctest --test-dir build-tests --output-on-failure`) and resolve any compiler warnings across `src/core/` and `tests/unit/`
- [ ] T026 Compile standalone Windows x64 `.exe` (`window-kill-app.exe`) using `cmake/toolchains/mingw-w64-x86_64.cmake` (or native Windows MSVC/MinGW-w64) and verify PE32+ GUI subsystem and static runtime linking with zero external DLL dependencies *(Blocked on this macOS host: `x86_64-w64-mingw32-g++` is not installed yet — install via `brew install mingw-w64` or build natively on Windows)*
- [X] T027 Audit all implementation files against `specs/001-stealth-hotkey-utility/contracts/runtime-interface.md` and `specs/001-stealth-hotkey-utility/quickstart.md` (silent operation `FR-009`, protected-process safety `FR-007`, file modularity, zero handle leaks)

---

## Dependencies & Execution Order

### Phase Dependencies

- **Phase 1 (Setup)**: No dependencies — starts immediately.
- **Phase 2 (Foundational)**: Depends on Phase 1 (`T001`–`T005`) — blocks all user story phases.
- **Phase 3 (US1 - P1 Stealth Background + Elevation/Fallback)**: Depends on Phase 2 (`T006`–`T008`).
- **Phase 4 (US2 - P1 `F1` Screenshot)**: Core (`T014`, `T017`) and Win32 capture (`T015`) depend only on Phase 2; `main.cpp` wiring (`T016`) depends on `T012` (US1).
- **Phase 5 (US3 - P2 `F2` Force-Kill)**: Core (`T018`, `T019`, `T022`, `T023`) and Win32 terminator (`T020`) depend only on Phase 2; `main.cpp` wiring (`T021`) depends on `T012` (US1).
- **Phase 6 (Polish & Verification)**: Depends on Phases 3–5 completion.

### Dependency Graph

```text
Phase 1 (T001 -> T002, T003||T004||T005)
   └──► Phase 2 (T006 || T007, T008)
           ├──► Phase 3 [US1] (T009 || T010 || T011 || T013) -> T012 (main.cpp)
           ├──► Phase 4 [US2] (T014 || T017) -> T015 -> T016 (wires into main.cpp)
           └──► Phase 5 [US3] (T018 || T022) -> T019 -> (T020 || T023) -> T021 (wires into main.cpp)
                   └──► Phase 6 (T024 || T025 -> T026 -> T027)
```

### Parallel Opportunities

- **Setup**: `T003`, `T004`, `T005` can all be authored in parallel after `T001`.
- **Foundational**: `T006` and `T007` can run in parallel.
- **US1**: `T009`, `T010`, `T011`, and `T013` touch separate files and can run in parallel before `T012`.
- **US2**: `T014` and `T017` can run in parallel; `T015` follows `T014`.
- **US3**: `T018` and `T022` can run in parallel; `T020` and `T023` can run in parallel once `T019` defines the `ProcessSelector` API.
- **Cross-Story**: All core & Win32 adapter modules for `US1`, `US2`, and `US3` live in separate files and can be implemented concurrently, converging only on thin wiring edits in `src/win32/main.cpp` (`T012`, `T016`, `T021`).

---

## Parallel Example: User Story 1

```text
# Run these 4 tasks in parallel (separate files, zero overlap):
T009 [US1] src/core/startup_policy.hpp + src/core/startup_policy.cpp
T010 [US1] src/win32/single_instance.hpp + src/win32/single_instance.cpp
T011 [US1] src/win32/elevation.hpp + src/win32/elevation.cpp
T013 [US1] tests/unit/test_startup_policy.cpp

# Then wire together:
T012 [US1] src/win32/main.cpp
```

## Parallel Example: User Story 3

```text
# Step 1 (parallel):
T018 [US3] src/core/protected_processes.hpp + src/core/protected_processes.cpp
T022 [US3] tests/unit/test_protected_processes.cpp

# Step 2:
T019 [US3] src/core/process_selector.hpp + src/core/process_selector.cpp

# Step 3 (parallel):
T020 [US3] src/win32/process_terminator.hpp + src/win32/process_terminator.cpp
T023 [US3] tests/unit/test_process_selector.cpp

# Step 4:
T021 [US3] Wire F2 callback in src/win32/main.cpp
```

---

## Implementation Strategy

### MVP First (User Story 1)
1. Complete Phase 1 (Setup) and Phase 2 (Foundational).
2. Complete Phase 3 (`US1` — stealth hidden `.exe` + single-instance + Administrator elevation with standard-user fallback).
3. Validate `US1` unit tests and Windows stealth launch behavior before layering hotkeys.

### Incremental Delivery
1. **Increment 1 (`US1`)**: Stealth background `.exe` lifecycle & elevation fallback.
2. **Increment 2 (`US2`)**: Add `F1` instant high-DPI multi-monitor screenshot capture to `Desktop\image`.
3. **Increment 3 (`US3`)**: Add `F2` surgical force-termination of all open-window apps with full OS/tray/self protection.
4. **Final Polish (Phase 6)**: Clean warnings, run full CTest suite, verify standalone static PE32+ `.exe`, and complete Windows validation checklist.
