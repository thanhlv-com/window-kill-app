# `tests/unit` — Host-Testable Core Unit Test Suite (`unit_tests`)

## Responsibility

Provides deterministic, zero-dependency C++17 unit tests covering every policy,
allowlist, naming algorithm, path resolver, process-tree traversal, and kill-plan
rule in `src/core/`. Runs via `ctest` on macOS, Linux, and Windows.

## Structure

- `test_runner.hpp`, `test_main.cpp`: Minimal self-registering test harness
- `test_process_helpers.hpp`: Shared PID/handle matchers and `KillPlanRequest` helper
- `test_startup_policy.cpp`, `test_screenshot_naming.cpp`, `test_capture_destination.cpp`, `test_readme_content.cpp`, `test_protected_processes.cpp`, `test_process_selector_windows.cpp`, `test_process_selector_tray_and_freeze.cpp`: Behavioral test suites

## Allowed Dependencies

- **Allowed**: Standard C++17 library and `src/core/` (`window_kill_core`).
- **Forbidden**: `src/win32/` or `<windows.h>`.
