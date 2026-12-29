# Data Model: Code Standards 11-Stage Refactoring

**Feature**: `005-code-standards-refactor` | **Date**: 2026-12-29

This feature is a behavior-preserving refactor. It introduces three compact parameter-object/domain structs to eliminate >3-parameter functions (`FUNC-03`) and separate process-tree traversal (`CORE-01`/`SRP`), alongside the audit governance entities specified in `spec.md`.

## 1. Core Domain Data Structures (`src/core/`)

### `core::KillPlanRequest` (New Parameter Object in `src/core/process_selector.hpp`)

Groups the 5 former positional inputs of `buildKillPlan` into a single explicit request object (`FUNC-03`).

| Field | Type | Constraints / Validation |
| --- | --- | --- |
| `windows` | `const std::vector<WindowDescriptor>*` (or `const std::vector<WindowDescriptor>&` in value/ref struct) | Non-empty for any window-driven termination; empty produces empty `KillPlan`. |
| `processes` | `const std::vector<ProcessDescriptor>&` | Snapshot of active OS processes; empty produces empty `KillPlan`. |
| `currentPid` | `uint32_t` | Utility's own PID; always excluded from termination. |
| `currentSessionId` | `uint32_t` | Active user logon session; Session `0` and other sessions are always excluded. |
| `scope` | `TerminationScope` | Defaults to `TerminationScope::OpenWindowsOnly` (`F2`); `TerminationScope::OpenAndSystemTray` for `F11`. |

### `core::ProcessIndex` (New Internal Value Object in `src/core/process_tree.hpp`)

Indexed representation of a process snapshot for `O(1)` lookup and descendant expansion (`PERF-03`).

| Field | Type | Purpose |
| --- | --- | --- |
| `byPid` | `std::unordered_map<uint32_t, const ProcessDescriptor*>` | `O(1)` lookup from PID to `ProcessDescriptor`. |
| `childrenByParent` | `std::unordered_map<uint32_t, std::vector<uint32_t>>` | Adjacency list for BFS descendant tree expansion (`parentPid != 0 && parentPid != pid`). |

### Existing Preserved Core Entities (Unchanged Semantics)

- `core::StartupContext` & `core::StartupDecision` (`src/core/startup_policy.hpp`)
- `core::LocalTimestamp` (`src/core/screenshot_naming.hpp`)
- `core::CaptureDestinationContext` (`src/core/capture_destination.hpp`)
- `core::WindowDescriptor`, `core::ProcessDescriptor`, `core::KillPlan`, `core::TerminationScope` (`src/core/process_selector.hpp`)

## 2. Win32 Adapter Parameter Objects (`src/win32/`)

### `win32::HotkeyCallbacks` (New Parameter Object in `src/win32/lifecycle/hotkey_listener.hpp`)

Groups the 3 hotkey action handlers so `HotkeyListener::initialize(HINSTANCE, HotkeyCallbacks)` accepts only 2 parameters (`FUNC-03`).

| Field | Type | Validation |
| --- | --- | --- |
| `onF1` | `Callback` | Optional functor invoked on `F1` (`VK_F1`). |
| `onF2` | `Callback` | Optional functor invoked on `F2` (`VK_F2`). |
| `onF11` | `Callback` | Optional functor invoked on `F11` (`VK_F11`). |

### `win32::BitmapSurface` (New Parameter Object in `src/win32/capture/wic_png_writer.hpp`)

Groups captured GDI bitmap handle and dimensions so `saveBitmapAsPng(const BitmapSurface&, const std::wstring&)` accepts 2 parameters (`FUNC-03`).

| Field | Type | Validation |
| --- | --- | --- |
| `bitmap` | `HBITMAP` | Must be non-null. |
| `width` | `UINT` | Must be `> 0`. |
| `height` | `UINT` | Must be `> 0`. |

### `win32::InteractiveShellDesktop` (New Result Object in `src/win32/capture/desktop_resolver.hpp`)

Replaces two out-parameters in `inspectInteractiveShellDesktop` with a single return value (`FUNC-04` clarity).

| Field | Type | Meaning |
| --- | --- | --- |
| `isCrossAccountElevation` | `bool` | `true` when Shell token SID differs from current process token SID (Over-the-Shoulder UAC). |
| `shellUserDesktopDir` | `std::wstring` | Resolved Known Desktop path for the interactive shell user token (empty if unavailable). |

## 3. Audit Governance Entities (`specs/005-code-standards-refactor/audit-report.md`)

- **Refactor Target Scope**: All `.hpp`/`.cpp` files under `src/core/`, `src/win32/`, and `tests/unit/`; excludes build outputs, `.git/`, `.specify/`, and `specs/`.
- **Standards Violation Finding**: Rule ID (`CORE-01`..`VERIFY-02`), file path & line range, severity (`Blocker` / `Warning` / `Suggestion`), before/after remediation summary.
- **Quality Audit Report**: Persisted at `specs/005-code-standards-refactor/audit-report.md` with per-stage status across all 11 stages, automated verification logs, and final verdict (`APPROVE` only at 0 Blockers & 0 Warnings).
