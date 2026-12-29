# Tasks: F11 System Tray Termination & Disk-Freeze Protection

**Input**: Design documents from `/specs/004-f11-kill-system-tray/`

**Prerequisites**: `plan.md`, `spec.md`, `research.md`, `data-model.md`, `contracts/f11-tray-termination-contract.md`, `quickstart.md`

**Tests**: Per Constitution Principle V, deterministic zero-dependency unit tests in `tests/unit/` (run via `ctest`) are **MANDATORY** for all `src/core/` additions or modifications. Changes to `src/win32/` include Windows 10/11 verification steps in `quickstart.md` and compilation verification.

**Organization**: Tasks are grouped by user story in priority order (P1 → P1 → P2) so each story is independently implementable and testable.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies on incomplete tasks)
- **[Story]**: User story label (`[US1]`, `[US2]`, `[US3]`) — present on user story phases only
- Every task includes exact file paths

## Path Conventions

- **window-kill-app (C++17 / CMake)**: `src/core/` (portable domain logic, zero `<windows.h>`), `src/win32/` (thin Win32 adapters), `resources/` (manifest & `.rc`), `tests/unit/` (host CTest suite), `COMPATIBILITY.md`

---

## Phase 1: Setup (Build Registration)

**Purpose**: Register new Win32 tray helper source file in CMake build configuration

- [X] T001 Register `src/win32/tray_refresh.cpp` in the `window-kill-app` WIN32 target in `CMakeLists.txt`

---

## Phase 2: Foundational (Core Data Model & Protection API Contracts)

**Purpose**: Extend shared portable core interfaces (`TerminationScope`, `WindowDescriptor::isMessageOnly`, `ProcessDescriptor::executablePath`, disk-freeze & Windows system-path predicate declarations) that all user stories depend on

**⚠️ CRITICAL**: Complete before starting User Story phases

- [X] T002 [P] Declare `isProtectedDiskFreezeProcess()` and `isProtectedWindowsSystemPath()` in `src/core/protected_processes.hpp`
- [X] T003 [P] Add `TerminationScope` enum (`OpenWindowsOnly`, `OpenAndSystemTray`), `WindowDescriptor::isMessageOnly`, `ProcessDescriptor::executablePath`, and optional `scope` parameter on `buildKillPlan()` in `src/core/process_selector.hpp`

**Checkpoint**: Core API signatures ready — user story tests and implementations can proceed

---

## Phase 3: User Story 1 - F11 Force-Close Open Apps, System Tray Apps & Hidden User GUI Apps (Priority: P1) 🎯 MVP

**Goal**: Register global hotkey `F11` (with `WH_KEYBOARD_LL` fallback), enumerate both visible/hidden top-level windows and `HWND_MESSAGE` windows, terminate all eligible open + System Tray + hidden user-session GUI apps and their process trees while preserving Windows OS/shell/hidden System32+SystemApps helpers and self, and silently sweep System Tray ghost icons.

**Independent Test**: Run `ctest` verifying `TerminationScope::OpenAndSystemTray` kills open apps, visible/overflow System Tray apps, `HWND_MESSAGE` tray apps, tool windows, and their child trees while preserving Windows OS processes, hidden Windows system-path helpers, `explorer.exe`, suspended UWP ghosts, Session 0 services, other sessions, and self.

### Tests for User Story 1 (MANDATORY per Constitution Principle V)

> **NOTE: Write these unit tests first before implementing core selection & path guards**

- [X] T004 [P] [US1] Add unit tests for `isProtectedWindowsSystemPath()` and expanded Windows 10/11 hidden-window OS helpers in `tests/unit/test_protected_processes.cpp`
- [X] T005 [P] [US1] Add unit tests for `TerminationScope::OpenAndSystemTray` (`F11`) covering System Tray hidden windows, `HWND_MESSAGE` tray apps, third-party IME/driver/AV tray apps, child process trees, Windows system-path hidden helper protection, suspended UWP ghosts, File Explorer `WM_CLOSE`, Session 0, and self protection in `tests/unit/test_process_selector.cpp`

### Implementation for User Story 1

- [X] T006 [P] [US1] Implement `isProtectedWindowsSystemPath()` and expand `isProtectedSystemProcess()` with Windows 10/11 hidden-window OS helpers in `src/core/protected_processes.cpp`
- [X] T007 [US1] Implement `TerminationScope::OpenAndSystemTray` selection logic (hidden, tool, owned, and `HWND_MESSAGE` windows with Windows system-path, `conhost.exe`, shell-class, and suspended UWP guards) in `src/core/process_selector.cpp`
- [X] T008 [P] [US1] Create `enumerateMessageOnlyWindows()` and `refreshNotificationAreaGhostIcons()` declarations in `src/win32/tray_refresh.hpp`
- [X] T009 [US1] Implement `FindWindowExW(HWND_MESSAGE, ...)` enumeration and WOW64-safe silent `WM_MOUSEMOVE` notification-area ghost-icon sweep in `src/win32/tray_refresh.cpp`
- [X] T010 [P] [US1] Extend `HotkeyListener` with `Callback onF11`, `kHotkeyF11Id`, `kMsgFallbackF11`, and `VK_F11` fallback/debounce state in `src/win32/hotkey_listener.hpp`
- [X] T011 [US1] Implement `VK_F11` `RegisterHotKey(MOD_NOREPEAT)`, `WH_KEYBOARD_LL` fallback, dispatch, and cleanup in `src/win32/hotkey_listener.cpp`
- [X] T012 [P] [US1] Declare `forceTerminateOpenAndTrayApps() noexcept` alongside `forceTerminateOpenApps() noexcept` in `src/win32/process_terminator.hpp`
- [X] T013 [US1] Populate `ProcessDescriptor::executablePath` via `QueryFullProcessImageNameW`, collect hidden + `HWND_MESSAGE` windows in `F11` mode, invoke `buildKillPlan(..., OpenAndSystemTray)`, and call `refreshNotificationAreaGhostIcons()` in `src/win32/process_terminator.cpp`
- [X] T014 [US1] Wire `F11` callback to `win32::forceTerminateOpenAndTrayApps()` inside `wWinMain` in `src/win32/main.cpp`

**Checkpoint**: `F11` end-to-end pipeline functional and host-tested for core selection and OS safety

---

## Phase 4: User Story 2 - Built-In Protection for Disk-Freeze Software (Priority: P1)

**Goal**: Guarantee zero-config built-in protection for **Deep Freeze**, **Shadow Defender**, **Toolwiz Time Freeze**, and common disk-freeze/rollback peers (matching image names, vendor prefixes, install paths, and parent-process chains) across both `F11` and `F2`.

**Independent Test**: Run `ctest` verifying Deep Freeze (`FrzState2k.exe`, `DFServ.exe`, install-path helpers), Shadow Defender (`ShadowDefender.exe`, `DefenderDaemon.exe`), Toolwiz Time Freeze (`ToolwizTimeFreeze.exe`, `TimeFreeze.exe`), peers (Reboot Restore Rx, RollBack Rx, Drive Vaccine, Returnil, ShadowUser, Comodo Time Machine, CleanSlate), and arbitrary child processes spawned by disk-freeze parents are 100% excluded in both `OpenAndSystemTray` (`F11`) and `OpenWindowsOnly` (`F2`).

### Tests for User Story 2 (MANDATORY per Constitution Principle V)

- [X] T015 [P] [US2] Add unit tests for `isProtectedDiskFreezeProcess()` covering Deep Freeze, Shadow Defender, Toolwiz Time Freeze, disk-freeze peers, versioned prefixes, install-path matching, case-insensitivity, and negative non-freeze cases in `tests/unit/test_protected_processes.cpp`
- [X] T016 [P] [US2] Add unit tests verifying disk-freeze tray icons, visible management consoles, install-path helpers, and child processes of disk-freeze parents are preserved under both `F11` (`OpenAndSystemTray`) and `F2` (`OpenWindowsOnly`) in `tests/unit/test_process_selector.cpp`

### Implementation for User Story 2

- [X] T017 [US2] Implement `isProtectedDiskFreezeProcess()` (exact allowlist, vendor-token matching, and normalized install-path matching) in `src/core/protected_processes.cpp`
- [X] T018 [US2] Enforce `isProtectedDiskFreezeProcess()` and `hasProtectedDiskFreezeAncestor()` inside `isEligible()` for both `F2` and `F11` in `src/core/process_selector.cpp`

**Checkpoint**: Both P1 stories (F11 tray/hidden kill + disk-freeze safety) are complete and verified via CTest

---

## Phase 5: User Story 3 - Preserve F2 Behavior & Synchronize Bilingual `readme.txt` (Priority: P2)

**Goal**: Keep `F2` strictly scoped to open windows (preserving System Tray apps) and synchronize the embedded startup bilingual `readme.txt` (Vietnamese first, English second, UTF-8 BOM + CRLF) with accurate `F1`, `F2`, and `F11` instructions and disk-freeze exemptions.

**Independent Test**: Run `ctest` confirming existing `F2` tray-preservation tests pass unchanged and `test_readme_content.cpp` validates UTF-8 BOM, CRLF, Vietnamese-first ordering, and `[F1]`/`[F2]`/`[F11]` + Deep Freeze / Shadow Defender / Toolwiz Time Freeze coverage in both languages.

### Tests for User Story 3 (MANDATORY per Constitution Principle V)

- [X] T019 [P] [US3] Update `tests/unit/test_readme_content.cpp` to verify `[F11]`, System Tray termination scope, `F2` vs `F11` distinction, and Deep Freeze / Shadow Defender / Toolwiz Time Freeze notes in both Vietnamese and English sections

### Implementation for User Story 3

- [X] T020 [US3] Update Vietnamese (first) and English (second) guides in `src/core/readme_content.cpp` to document `[F11]`, clarify `[F2]` preserves System Tray apps, note disk-freeze exemptions, and reference `F1`, `F2`, and `F11` in the elevation/fallback section

**Checkpoint**: All 3 user stories implemented and host-tested

---

## Phase 6: Polish & Cross-Cutting Verification

**Purpose**: Documentation alignment, host & cross-compilation verification, and constitutional modularity audit

- [X] T021 [P] Update `COMPATIBILITY.md` Runtime Behavior Notes to document `F11` (System Tray + hidden user GUI apps across Win10 1507+ & Win11 21H2–24H2+, silent ghost-icon refresh, built-in disk-freeze protection, and silent skipping of kernel-protected/elevated apps in standard-user mode)
- [X] T022 Build and run host unit tests (`cmake -S . -B build-tests -DBUILD_TESTING=ON && cmake --build build-tests && ctest --test-dir build-tests --output-on-failure -V`) verifying zero compiler warnings and 100% pass rate
- [X] T023 Cross-compile verification of universal 32-bit PE32 `.exe` (`cmake -S . -B build-win32 -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/mingw-w64-i686.cmake -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF && cmake --build build-win32`, if `i686-w64-mingw32-g++` is available on host) and audit every modified/created source file stays under the 300-line target in Constitution Principle VI

---

## Dependencies & Execution Order

### Phase Dependencies

- **Phase 1 (Setup)** & **Phase 2 (Foundational)**: Complete first (`T001`–`T003`) — defines shared build & header contracts.
- **Phase 3 (US1 - P1)** & **Phase 4 (US2 - P1)**: Depend on Phase 2; `T004`/`T005`/`T008`/`T010`/`T012` run in parallel; `US2` builds directly on `protected_processes.cpp` and `process_selector.cpp` after `US1` core edits.
- **Phase 5 (US3 - P2)**: Independent of `src/win32/` (`readme_content.cpp` and `test_readme_content.cpp`); can run in parallel with Win32 tasks.
- **Phase 6 (Polish)**: Depends on Phases 1–5 completion.

### Implementation Strategy

1. Complete Phase 1 & 2 (`T001`–`T003`) to establish build & header contracts.
2. Execute Phase 3 (`US1`) + Phase 4 (`US2`) + Phase 5 (`US3`) following TDD (tests added before/alongside core logic, verified with `ctest`).
3. Execute Phase 6 verification (`ctest`, warning-free build, cross-compile check if toolchain installed, line-count modularity audit, `COMPATIBILITY.md` sync).

---

## Phase 7: Convergence

- [X] T024 Wait briefly (`Sleep(120)`) after `TerminateProcess` before calling `refreshNotificationAreaGhostIcons()` in `src/win32/process_terminator.cpp` so asynchronous kernel `HWND` teardown completes before ghost-icon sweep per FR-006 (partial)
- [X] T025 Add `L"\\shadowuser"` install-path marker in `src/core/protected_processes.cpp` and cover it with a unit test in `tests/unit/test_protected_processes.cpp` per FR-004 / research.md (partial)
- [X] T026 Populate `executablePath` for Session 0 parent processes in `snapshotProcesses()` in `src/win32/process_terminator.cpp` and add a Session-0 disk-freeze service parent -> Session-1 child protection test in `tests/unit/test_process_selector.cpp` per FR-004 / data-model.md (partial)
