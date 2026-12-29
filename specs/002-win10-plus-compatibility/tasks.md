---

description: "Actionable, dependency-ordered tasks for Universal Windows 10+ Compatibility"
---

# Tasks: Universal Windows 10+ Compatibility

**Input**: Design documents from `/specs/002-win10-plus-compatibility/`  
**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [compatibility-interface.md](contracts/compatibility-interface.md), [quickstart.md](quickstart.md)

**Tests**: Unit tests for all new/modified portable core modules in `src/core/` are included to maintain the project's existing CTest coverage across macOS, Linux, and Windows.

**Organization**: Tasks are grouped by user story (in priority order from `spec.md`) so each story can be implemented and validated independently.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies on incomplete tasks)
- **[Story]**: User story label (`US1`, `US2`, `US3`, `US4`) — present on user story tasks only
- Every task includes exact repository-relative file path(s)

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Confirm baseline health and add 32-bit cross-compilation toolchain support

- [X] T001 Verify existing host build and baseline CTest unit test suite pass cleanly using `CMakeLists.txt`
- [X] T002 [P] Create 32-bit universal MinGW-w64 cross-compilation toolchain file in `cmake/toolchains/mingw-w64-i686.cmake`

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Architecture-neutral manifest and build system registration shared by all user stories

**⚠️ CRITICAL**: Complete before starting user story implementation

- [X] T003 Update `resources/app.manifest` to change `processorArchitecture="amd64"` to `processorArchitecture="*"` while preserving `asInvoker`, Windows 10/11 `supportedOS` GUID, and `PerMonitorV2` DPI awareness
- [X] T004 Update `CMakeLists.txt` to include `src/core/capture_destination.cpp` in `window_kill_core`, add `tests/unit/test_capture_destination.cpp` to `unit_tests`, and verify static CRT flags for 32-bit MSVC (`/MT`) and MinGW-w64 (`-static -static-libgcc -static-libstdc++ -municode -mwindows`)

**Checkpoint**: Foundation ready — manifest is architecture-neutral and CMake targets are prepared for all user stories

---

## Phase 3: User Story 1 - Khởi chạy và vận hành ổn định bằng một tệp duy nhất trên mọi kiến trúc Windows 10 và Windows 11 (Priority: P1) 🎯 MVP

**Goal**: Produce a single universal 32-bit (`x86`) standalone `.exe` that runs with zero external DLLs across Windows 10 32-bit, Windows 10/11 64-bit (WOW64), and Windows 10/11 ARM64, including early Windows 10 (1507–1607) high-DPI fallback.

**Independent Test**: Build the single 32-bit `window-kill-app.exe`, verify PE32 `x86` header with zero non-OS DLL imports, and confirm stealth launch `<1s`, `F1` capture, and `F2` cross-bitness force-termination on Windows 10 (32-bit/64-bit/ARM) and Windows 11 (64-bit/ARM).

### Implementation for User Story 1

- [X] T005 [P] [US1] Upgrade `configurePerMonitorDpiAwareness()` in `src/win32/main.cpp` to try `user32!SetProcessDpiAwarenessContext(PER_MONITOR_AWARE_V2)` → dynamic `shcore!SetProcessDpiAwareness(PROCESS_PER_MONITOR_DPI_AWARE)` → `SetProcessDPIAware()` for Windows 10 1507–1607 compatibility
- [X] T006 [P] [US1] Audit and ensure 32-bit (`x86` / WOW64) handle/pointer safety and zero post-1507 static Win32 imports across `src/win32/process_terminator.cpp`, `src/win32/hotkey_listener.cpp`, and `src/win32/single_instance.cpp`
- [X] T007 [US1] Update `.github/workflows/build-windows.yml` to configure MSVC with `-A Win32` (universal 32-bit `.exe`), run `ctest`, and verify 32-bit PE header and OS-only DLL imports on the built binary

**Checkpoint**: User Story 1 complete — single universal 32-bit `.exe` builds cleanly with zero external runtime dependencies and early-Win10 DPI compatibility

---

## Phase 4: User Story 2 - Vận hành an toàn và đồng nhất trên mọi bản cập nhật Windows 10 (1507–22H2) và Windows 11 (21H2–24H2+) (Priority: P1)

**Goal**: Protect all Windows 10 (1507–22H2) and Windows 11 (21H2–24H2+) system/shell/input/security processes and terminate open user applications (Win32, UWP, and File Explorer) across **all Virtual Desktops** without harming Desktop, Taskbar, Quick Settings, or tray-only apps.

**Independent Test**: Run `unit_tests` verifying Win10/11 protected processes, Win11 shell window classes, and Virtual Desktop vs suspended-ghost window filtering; verify on Windows 10/11 with apps open across Desktop 1 & Desktop 2 plus multi-tab File Explorer.

### Implementation for User Story 2

- [X] T008 [P] [US2] Expand `isProtectedSystemProcess()` and `isShellDesktopWindowClass()` in `src/core/protected_processes.cpp` with Windows 10 (1809–1909 `TextInput.InputApp.exe`, `tabtip.exe`) and Windows 11 (21H2–24H2+ `shellhost.exe`, `securityhealthhost.exe`, `widgetboard.exe`, `crossdeviceresume.exe`, `crossdeviceservice.exe`, `credentialuibroker.exe`, `useroobebroker.exe`, `pickerhost.exe`, `backgroundtaskhost.exe`, plus Win11 Taskbar/Task View XAML shell classes)
- [X] T009 [P] [US2] Add `bool isOnOtherVirtualDesktop = false` to `core::WindowDescriptor` in `src/core/process_selector.hpp` and update `isOpenAppWindow()` in `src/core/process_selector.cpp` to allow `isCloaked && isOnOtherVirtualDesktop` while excluding suspended/app-cloaked windows
- [X] T010 [US2] Update `src/win32/process_terminator.cpp` to query `IVirtualDesktopManager` (`CLSID_VirtualDesktopManager::IsWindowOnCurrentVirtualDesktop` + `GetWindowDesktopId`) for `DWM_CLOAKED_SHELL` windows (with safe classic-Win32 fallback when COM shell is unavailable) and run `EnumChildWindows` on off-desktop `ApplicationFrameHost.exe` windows (depends on T009)
- [X] T011 [P] [US2] Add unit tests covering all new Windows 10/11 protected processes and Windows 11 shell window classes in `tests/unit/test_protected_processes.cpp` (depends on T008)
- [X] T012 [P] [US2] Add unit tests covering Win32, UWP, and File Explorer windows on other Virtual Desktops vs suspended/app-cloaked windows in `tests/unit/test_process_selector.cpp` (depends on T009)

**Checkpoint**: User Story 2 complete — `F2` safely covers all Virtual Desktops and protects all Windows 10 (1507–22H2) and Windows 11 (21H2–24H2+) system components

---

## Phase 5: User Story 3 - Lưu ảnh chụp đúng thư mục Desktop của người đang sử dụng khi nâng quyền qua tài khoản Quản trị khác (Priority: P2)

**Goal**: Ensure `F1` always saves PNG screenshots to the interactive logged-in user's `<Desktop>\image` (including OneDrive Desktop) even under Over-the-Shoulder (OTS) UAC elevation via a separate Admin account, and silently aborts without ever leaking screenshots to the Admin account's profile if writing fails.

**Independent Test**: Run `unit_tests` for `capture_destination` covering all 5 resolution paths; verify on Windows 10/11 by logging in as Standard User A, elevating via Admin B (both auto-elevation and "Run as administrator"), pressing `F1`, and confirming PNG appears only in User A's `<Desktop>\image`.

### Implementation for User Story 3

- [X] T013 [P] [US3] Create portable interactive-user capture destination policy (`CaptureDestinationContext`, `resolveCaptureImageDirectory()`, `quoteWin32CommandLineArg()`) in `src/core/capture_destination.hpp` and `src/core/capture_destination.cpp`
- [X] T014 [P] [US3] Create unit tests covering forwarded `--desktop-dir`, same-user/split-token Admin, OTS shell-token resolution, strict silent abort on OTS lookup failure (zero Admin fallback), and Win32 argument quoting edge cases in `tests/unit/test_capture_destination.cpp` (depends on T013)
- [X] T015 [US3] Add `kDesktopDirArg` (`--desktop-dir`), `getDesktopDirArg()`, and `requestSelfElevation(std::wstring_view desktopDir)` with proper argument quoting in `src/win32/elevation.hpp` and `src/win32/elevation.cpp` (depends on T013)
- [X] T016 [US3] Update `src/win32/screenshot_capture.hpp` and `src/win32/screenshot_capture.cpp` to resolve the current user's Desktop (`resolveCurrentUserDesktopDirectory()`) and resolve the interactive session's `explorer.exe` shell token (`GetShellWindow()` + SID comparison + `DuplicateTokenEx` + `SHGetKnownFolderPath(..., shellToken, ...)`) via `core::resolveCaptureImageDirectory()`
- [X] T017 [US3] Wire interactive Desktop forwarding before `requestSelfElevation()` and pass parsed `--desktop-dir` into `captureScreenshotToDesktopImage()` in `src/win32/main.cpp` (depends on T015, T016)

**Checkpoint**: User Story 3 complete — `F1` resolves and writes exclusively to the interactive logged-in user's Desktop under every UAC elevation scenario

---

## Phase 6: User Story 4 - Minh bạch phạm vi tương thích và sẵn sàng tin cậy trên các phiên bản Windows 10/11 có kiểm soát ứng dụng nghiêm ngặt (Priority: P3)

**Goal**: Publish an unambiguous Windows 10+ compatibility matrix (covering native, WOW64, ARM, S Mode, Smart App Control, and Server Core) and integrate optional Authenticode code signing in CI so signed releases are drop-in ready without blocking unsigned builds.

**Independent Test**: Verify `COMPATIBILITY.md` classifies every Windows 10/11 edition/architecture clearly, and validate `.github/workflows/build-windows.yml` runs cleanly without signing secrets while supporting `WINDOWS_SIGN_CERT_BASE64` / `WINDOWS_SIGN_CERT_PASSWORD` when present.

### Implementation for User Story 4

- [X] T018 [P] [US4] Create root Windows 10+ compatibility matrix, SmartScreen/Smart App Control guidance, and OS policy boundary documentation in `COMPATIBILITY.md`
- [X] T019 [US4] Add optional Authenticode signing step (`signtool.exe sign /fd SHA256 /tr http://timestamp.digicert.com /td SHA256` + `signtool.exe verify /pa` + guaranteed temporary PFX cleanup when `WINDOWS_SIGN_CERT_BASE64` & `WINDOWS_SIGN_CERT_PASSWORD` secrets are set, non-blocking skip when unset) and bundle `COMPATIBILITY.md` in release artifacts in `.github/workflows/build-windows.yml` (depends on T007, T018)

**Checkpoint**: User Story 4 complete — distribution pipeline and compatibility documentation are production-ready

---

## Phase 7: Polish & Cross-Cutting Concerns

**Purpose**: Final build verification, warning-free compilation, and full contract compliance check

- [X] T020 Run clean host CMake configure, build, and `ctest --test-dir build-tests --output-on-failure -V` verifying all unit tests pass with zero warnings across `src/core/` and `tests/unit/`
- [X] T021 [P] Verify MinGW-w64 32-bit cross-compilation (`cmake/toolchains/mingw-w64-i686.cmake` if toolchain is available locally) and validate all modified `src/win32/` and CI files against `specs/002-win10-plus-compatibility/contracts/compatibility-interface.md` and `specs/002-win10-plus-compatibility/quickstart.md`

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: No dependencies — starts immediately.
- **Foundational (Phase 2)**: Depends on Setup — blocks all user stories (`T003`, `T004`).
- **User Story 1 (Phase 3 — P1)**, **User Story 2 (Phase 4 — P1)**, **User Story 3 (Phase 5 — P2)**, and **User Story 4 (Phase 6 — P3)**: All depend on Foundational completion.
  - Note: `T019` (US4 CI signing) builds on `T007` (US1 CI Win32 build).
  - Note: `T017` (US3 wiring in `main.cpp`) coordinates cleanly after `T005` (US1 DPI fallback in `main.cpp`).
- **Polish (Phase 7)**: Depends on completion of Phases 3–6.

### Parallel Opportunities

- **Phase 1–2**: `T002`, `T003` can run in parallel once `T001` confirms baseline.
- **User Story 1**: `T005` (`main.cpp`) and `T006` (`process_terminator.cpp` / `hotkey_listener.cpp` / `single_instance.cpp`) can run in parallel before `T007`.
- **User Story 2**: `T008` (`protected_processes.cpp`) and `T009` (`process_selector.*`) can run in parallel; then `T010`, `T011`, and `T012` can run in parallel.
- **User Story 3**: `T013` (`capture_destination.*`) unblocks `T014`, `T015`, and `T016` in parallel before `T017`.
- **User Story 4**: `T018` (`COMPATIBILITY.md`) can be authored in parallel with earlier stories before wiring `T019`.

### Parallel Example: User Story 2

```bash
# Step 1 (parallel core updates):
Task T008: Expand Win10/Win11 protected processes & shell classes in src/core/protected_processes.cpp
Task T009: Add isOnOtherVirtualDesktop handling in src/core/process_selector.hpp & src/core/process_selector.cpp

# Step 2 (parallel Win32 adapter + unit tests):
Task T010: Integrate IVirtualDesktopManager & off-desktop UWP child enumeration in src/win32/process_terminator.cpp
Task T011: Add Win10/11 protected-process tests in tests/unit/test_protected_processes.cpp
Task T012: Add Virtual Desktop selection tests in tests/unit/test_process_selector.cpp
```

---

## Implementation Strategy

### MVP First (User Story 1 + User Story 2)

1. Complete Phase 1 (Setup) & Phase 2 (Foundational).
2. Complete Phase 3 (User Story 1 — single universal 32-bit `.exe` + early Win10 DPI fallback).
3. Complete Phase 4 (User Story 2 — Win10/11 protected processes + all Virtual Desktops `F2` coverage).
4. Validate via host CTest + Windows 10/11 quickstart checks.

### Full Delivery

5. Complete Phase 5 (User Story 3 — OTS UAC interactive Desktop resolution).
6. Complete Phase 6 (User Story 4 — `COMPATIBILITY.md` + optional CI Authenticode signing).
7. Complete Phase 7 (Polish & verification).
