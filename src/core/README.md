# `src/core` — Portable Domain Core (`window_kill_core`)

## Responsibility

Houses all platform-independent business policies, process-protection allowlists,
window/process selection rules, process-tree traversal, screenshot naming, capture
destination policies, and bilingual `readme.txt` content generation.

## Public Entry Points

- `startup_policy.hpp`: Single-instance & UAC elevation startup state machine
- `capture_destination.hpp`: Interactive Desktop path & Over-the-Shoulder UAC quoting
- `screenshot_naming.hpp`: Collision-free `screenshot_YYYYMMDD_HHMMSS_mmm.png` naming
- `readme_content.hpp`: UTF-8 BOM CRLF Vietnamese-first/English-second guide builder
- `protected_processes.hpp`: Windows 10/11 OS, shell, and disk-freeze allowlists
- `process_tree.hpp`: Process snapshot index, ancestor protection, and descendant expansion
- `process_selector.hpp`: `F2` (`OpenWindowsOnly`) and `F11` (`OpenAndSystemTray`) kill planning

## Allowed Dependencies

- **Allowed**: Standard C++17 library headers and sibling headers inside `src/core/`.
- **Forbidden**: `<windows.h>`, any Windows SDK header, or any header under `src/win32/`.
