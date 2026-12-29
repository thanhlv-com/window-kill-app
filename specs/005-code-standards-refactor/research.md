# Phase 0 Research: Code Standards 11-Stage Refactoring

**Feature**: `005-code-standards-refactor` | **Date**: 2026-12-29

## Baseline Codebase Inventory & Audit Findings

A full 11-stage inspection was performed across all 36 target files (12 in `src/core/`, 16 in `src/win32/`, 8 in `tests/unit/`, totaling 3,385 lines). Host unit tests currently pass (`1/1 core_unit_tests`).

### Decision 1: File-Length Split Strategy (`CORE-01`, ≤ 250 lines/file)

- **Decision**: Apply Leaf-First modularization to every file exceeding 250 lines (and any file approaching 250 lines after formatting/decomposition):
  1. `tests/unit/test_process_selector.cpp` (368 lines, 🔴 Blocker) → split by behavioral domain into `tests/unit/test_process_selector_windows.cpp` (F2/UWP/Virtual Desktop) and `tests/unit/test_process_selector_tray_and_freeze.cpp` (F11/System Tray/disk-freeze), sharing common test helpers in `tests/unit/test_process_helpers.hpp`.
  2. `src/win32/screenshot_capture.cpp` (290 lines, 🟡 Warning) → split leaf-first into `src/win32/capture/desktop_resolver.{hpp,cpp}` (interactive shell & OTS UAC Desktop lookup), `src/win32/capture/wic_png_writer.{hpp,cpp}` (WIC PNG encoding), and `src/win32/capture/screenshot_capture.{hpp,cpp}` (virtual desktop capture coordinator).
  3. `src/win32/process_terminator.cpp` (287 lines, 🟡 Warning) → split leaf-first into `src/win32/termination/window_enumerator.{hpp,cpp}` (top-level window, cloak status, UWP child PID & window class queries) and `src/win32/termination/process_terminator.{hpp,cpp}` (process snapshot & sweep coordinator).
  4. `src/core/process_selector.cpp` (225 lines; would exceed 250 lines after decomposing its 185-line `buildKillPlan`) → extract graph/tree traversal into `src/core/process_tree.{hpp,cpp}` so both files stay well below 200 lines.
  5. `src/win32/raii_handles.hpp` (214 lines; would exceed 250 lines after adding `UniqueLocalMem`, `UniqueModule`, `ScopedGdiSelection`) → split GDI handles into `src/win32/system/gdi_handles.hpp` while keeping kernel/COM/hook/memory handles in `src/win32/system/raii_handles.hpp`.
- **Rationale**: Every resulting file stays comfortably under 250 lines with single responsibility and zero artificial line compression.
- **Alternatives considered**: Keeping 251–300 line files untouched was rejected per Clarification Q3 (`Option A`: strict ≤ 250 lines target across all files).

### Decision 2: Folder Sub-Grouping Under Constitution Boundaries (`DIR-01`..`DIR-05`)

- **Decision**: Preserve top-level `src/core/`, `src/win32/`, `tests/unit/` per Constitution Principle I, and organize `src/win32/` (currently 16 direct items — already exceeding `DIR-02`'s >15 warning threshold) into 4 capability subdirectories:
  - `src/win32/system/` (`raii_handles.hpp`, `gdi_handles.hpp`, `executable_path.{hpp,cpp}`)
  - `src/win32/lifecycle/` (`single_instance.{hpp,cpp}`, `elevation.{hpp,cpp}`, `hotkey_listener.{hpp,cpp}`, `readme_writer.{hpp,cpp}`)
  - `src/win32/capture/` (`desktop_resolver.{hpp,cpp}`, `wic_png_writer.{hpp,cpp}`, `screenshot_capture.{hpp,cpp}`)
  - `src/win32/termination/` (`tray_refresh.{hpp,cpp}`, `window_enumerator.{hpp,cpp}`, `process_terminator.{hpp,cpp}`)
  - `src/win32/main.cpp` and `src/win32/README.md` remain at `src/win32/` root (6 direct items total).
  - Add `src/core/README.md`, `src/win32/README.md`, `tests/unit/README.md`, and `.github/CODEOWNERS`.
- **Rationale**: Keeps every directory at ≤ 15 direct items (max 15 in `src/core/`, 8 in `src/win32/lifecycle/`, 11 in `tests/unit/`), max depth = 3 (limit ≤ 5), avoids generic junk-drawer names (`common/`, `utils/`), maintains a strict acyclic DAG (`src/win32/*` → `src/core/*`; never reverse), and achieves 0 `DIR-01..05` Warnings.
- **Alternatives considered**: Moving to `apps/` + `domains/` + `libs/` was rejected because Constitution Principle I explicitly mandates `src/core/`, `src/win32/`, `tests/unit/` and Clarification Q2 requires Stage 10 to respect Constitution boundaries.

### Decision 3: Function Signatures & Parameter Objects (`FUNC-01`..`FUNC-05`)

- **Decision**:
  - Group `core::buildKillPlan`'s 5 parameters into `core::KillPlanRequest` (`windows`, `processes`, `currentPid`, `currentSessionId`, `scope`) → 1 parameter (`FUNC-03`).
  - Group `win32::HotkeyListener::initialize`'s 3 callbacks into `win32::HotkeyCallbacks` (`onF1`, `onF2`, `onF11`) → 2 parameters (`FUNC-03`).
  - Group `win32::saveBitmapAsPng`'s bitmap metadata into `win32::BitmapSurface` (`bitmap`, `width`, `height`) → 2 parameters (`FUNC-03`).
  - Replace repeated F1/F2/F11 state and branches in `HotkeyListener` with a 3-element `std::array<HotkeyBinding, 3>` table, eliminating 3x duplication (`CORE-02`) and flattening 4-level nesting in `lowLevelKeyboardProc` (`FMT-01`).
  - Decompose all functions > 50 lines (including `buildKillPlan`, `buildBilingualReadmeUtf8Bytes`, `isProtectedDiskFreezeProcess`, `HotkeyListener::initialize`, `inspectInteractiveShellDesktop`, `saveBitmapAsPng`, `captureScreenshotToDesktopImage`, `executeTerminationSweep`, `enumTopLevelWindowsProc`, and long `TEST_CASE` bodies) into focused ≤ 50-line functions.
  - Note: C++17 does not natively support named function arguments (`FUNC-05` is N/A for C++17; using descriptive Parameter Object structs provides equivalent call-site clarity). Win32 OS callback signatures (`wWinMain`, `windowProc`, `lowLevelKeyboardProc`) have OS-mandated 4-parameter ABIs and are documented as platform ABI constraints.
- **Rationale**: Eliminates all `FUNC-01..03` Blockers/Warnings while improving readability and testability.
- **Alternatives considered**: Keeping positional 4–5 parameter APIs was rejected because `FUNC-03` is a 🔴 Blocker.

### Decision 4: DRY Extraction, Magic-String Constants, Resource RAII & Silent Error Handling (`CORE-02`, `NAME-03..04`, `ERR-01..02`, `SEC-02`)

- **Decision**:
  - Extract duplicated `getCurrentExecutablePath()` / `getRunningExecutablePath()` from `elevation.cpp` and `readme_writer.cpp` into `src/win32/system/executable_path.{hpp,cpp}`.
  - Share `queryWindowClassName(HWND)` between `window_enumerator.cpp` and `tray_refresh.cpp` without duplicating fixed buffers.
  - Extract all hardcoded magic strings and numbers (`L"image"`, `L"conhost.exe"`, `L"readme.txt"`, `L"screenshot_"`, `L".png"`, `L"runas"`, `L"user32.dll"`, `"SetProcessDpiAwarenessContext"`, `L"shcore.dll"`, `"SetProcessDpiAwareness"`, `L"windows.ui.core.corewindow"`, `L"Shell_TrayWnd"`, `L"TrayNotifyWnd"`, `L"SysPager"`, `L"ToolbarWindow32"`, `L"NotifyIconOverflowWindow"`, system PID `4`, buffer limits, sweep delay) into descriptive `constexpr` constants.
  - Rename non-standard abbreviations (`ts` → `timestamp`, `ctx` → `context`, `vx/vy/vw/vh` → `virtualLeft/virtualTop/virtualWidth/virtualHeight`, `st` → `localTime`, `sei` → `executeInfo`, `tp` → `privileges`, `wc` → `windowClass`, `kb` → `keyboardEvent`, `vdm` → `virtualDesktopManager`, `cs` → `createStruct`, `sep` → `separatorIndex`, `tmp` → `releasedHandle`, `tc` → `testCase`).
  - Wrap manual `LocalFree` (`CommandLineToArgvW`), `FreeLibrary` (`shcore.dll`), `CloseHandle` (`OpenMutexW`), and `SelectObject` restore in RAII types (`UniqueLocalMem`, `UniqueModule`, `UniqueHandle`, `ScopedGdiSelection`) so 0 manual cleanup sites remain (`SEC-02`, `PERF-02`).
  - Document every `catch (...)` boundary at Win32 `noexcept` entry points with explicit WHY comments explaining Constitution Principle III's zero-UI silent-failure guarantee (`ERR-02`, `CMT-02`).
- **Rationale**: Achieves 0 Blockers and 0 Warnings across Stages 2–9 while reinforcing Constitution Principles III and VI.

### Decision 5: Non-Applicable Rules & Automated Verification (`PERF-01`, `PERF-04`, `VERIFY-01..02`)

- **Decision**:
  - Mark `PERF-01` (Database & Network), `PERF-04` (Frontend/Web/Mobile UI Render), and `FUNC-05` (Named Arguments in C++17) explicitly as `N/A` in the persisted Audit Report (`specs/005-code-standards-refactor/audit-report.md`).
  - Verify all automated checks locally on macOS (`cmake --build` with `-Wall -Wextra -Wpedantic`, `ctest --output-on-failure -V`, plus automated line-count, folder-structure, line-width, formatting, nesting, function-length, and DAG-include audits) and document Windows 10/11 MSVC x86 CI + runtime checks in `quickstart.md`.
- **Rationale**: Matches `code-standards` Stage 11 and Constitution Principle V without introducing external tool dependencies.
