# `src/win32` — Thin Native Windows Adapter Layer (`window-kill-app.exe`)

## Responsibility

Implements native Win32/COM/GDI/WIC integration for stealth background execution,
global hotkeys (`F1`, `F2`, `F11`), multi-monitor screenshot capture, forceful
process termination, and silent startup `readme.txt` persistence.

## Module Layout

- `main.cpp`: `wWinMain` entrypoint, `SetErrorMode`, DPI awareness, and STA COM lifecycle
- `system/`: Leaf RAII handle wrappers (`raii_handles.hpp`, `gdi_handles.hpp`) and executable path lookup
- `lifecycle/`: Single-instance mutex, UAC self-elevation, global hotkey listener, and `readme.txt` writer
- `capture/`: Interactive/OTS Desktop resolution, WIC PNG encoding, and virtual screen capture
- `termination/`: Top-level & `HWND_MESSAGE` window enumeration, ghost-icon sweep, and process terminator

## Allowed Dependencies

- **Allowed**: Built-in Windows SDK libraries, `src/core/`, and `src/win32/system/` (strict acyclic DAG).
- **Forbidden**: External third-party runtime libraries, visible UI/dialogs, or upward imports from `system/` into capability adapters.
