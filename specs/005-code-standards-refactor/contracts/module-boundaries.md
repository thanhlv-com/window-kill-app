# Module & Interface Contracts: Code Standards Refactoring

**Feature**: `005-code-standards-refactor` | **Date**: 2026-12-29

## 1. Strict Dependency DAG (`DIR-03` & Constitution Principle I)

```text
src/win32/main.cpp
  ├── src/win32/lifecycle/*   ──┐
  ├── src/win32/capture/*     ──┼──► src/win32/system/* (RAII handles & executable path)
  └── src/win32/termination/* ──┤
                                └──► src/core/* (100% portable C++17, ZERO <windows.h>)

tests/unit/* ──────────────────────► src/core/* (host-testable via CTest)
```

### Forbidden Import Edges (Verified Statically)

- `src/core/*` MUST NEVER include `<windows.h>` or any header under `src/win32/`.
- `src/win32/system/*` MUST NEVER include `src/win32/lifecycle/*`, `src/win32/capture/*`, or `src/win32/termination/*`.
- `src/win32/lifecycle/*`, `src/win32/capture/*`, and `src/win32/termination/*` MUST NOT depend cyclically on each other.
- `tests/unit/*` MUST NOT depend on `src/win32/*`.

## 2. Public Module Contracts

### `src/core/` (Static Library `window_kill_core`)

| Header | Exported Functions / Types | Parameter Count Cap |
| --- | --- | --- |
| `core/startup_policy.hpp` | `StartupContext`, `StartupDecision`, `decideInitialStartup(context)`, `decideAfterElevationAttempt(elevationSucceeded)` | ≤ 1 |
| `core/screenshot_naming.hpp` | `LocalTimestamp`, `FileExistsFn`, `formatScreenshotBaseName(timestamp)`, `buildUniqueScreenshotFilename(timestamp, existsFn, maxAttempts)` | ≤ 3 |
| `core/capture_destination.hpp` | `CaptureDestinationContext`, `appendImageSubdirectory(desktopDir)`, `resolveCaptureImageDirectory(context)`, `quoteWin32CommandLineArg(argument)` | ≤ 1 |
| `core/readme_content.hpp` | `buildBilingualReadmeUtf8Bytes()`, `buildSiblingReadmePath(executablePath)` | ≤ 1 |
| `core/protected_processes.hpp` | `toLowerAscii`, `isProtectedSystemProcess`, `isProtectedDiskFreezeProcess`, `isProtectedWindowsSystemPath`, `isGenericHostProcess`, `isUwpFrameHostProcess`, `isConsoleHostProcess`, `isShellDesktopWindowClass`, `isFileExplorerFolderClass` | ≤ 2 |
| `core/process_tree.hpp` | `ProcessIndex`, `buildProcessIndex`, `hasProtectedDiskFreezeAncestor`, `resolveMultiProcessRoots`, `expandDescendantTrees` | ≤ 3 |
| `core/process_selector.hpp` | `TerminationScope`, `WindowDescriptor`, `ProcessDescriptor`, `KillPlan`, `KillPlanRequest`, `buildKillPlan(request)` | ≤ 1 |

### `src/win32/` (Executable `window-kill-app.exe`)

| Module | Public Entry Points | Contract Guarantees |
| --- | --- | --- |
| `win32/system/raii_handles.hpp` | `UniqueHandle`, `UniqueLocalMem`, `UniqueModule`, `UniqueHook`, `ComPtr`, `CoTaskMemPtr`, `ComInitializer` | Non-copyable RAII cleanup on every exit path; `noexcept` destructors. |
| `win32/system/gdi_handles.hpp` | `UniqueScreenDc`, `UniqueMemoryDc`, `UniqueBitmap`, `ScopedGdiSelection` | Restores GDI objects & releases DCs/bitmaps unconditionally. |
| `win32/system/executable_path.hpp` | `getCurrentExecutablePath()` | Dynamic buffer growth up to extended Win32 path limit; returns empty on failure. |
| `win32/lifecycle/single_instance.hpp` | `SingleInstance::isAlreadyRunning()`, `SingleInstance::tryAcquire()` | Per-session `Local\` mutex; treats `ERROR_ACCESS_DENIED` as already running. |
| `win32/lifecycle/elevation.hpp` | `isProcessElevated()`, `hasNoElevateArg()`, `getDesktopDirArg()`, `requestSelfElevation(desktopDir)`, `enableDebugPrivilege()` | Silent `noexcept` boundaries; forwards `--desktop-dir` quoted safely. |
| `win32/lifecycle/hotkey_listener.hpp` | `HotkeyCallbacks`, `HotkeyListener::initialize(instance, callbacks)`, `runMessageLoop()` | `HWND_MESSAGE` host; `RegisterHotKey` with `WH_KEYBOARD_LL` fallback for `F1`/`F2`/`F11`. |
| `win32/lifecycle/readme_writer.hpp` | `writeBilingualReadmeNextToExe()` | Unconditional UTF-8 BOM CRLF write; clears read-only attribute best-effort; silent fail. |
| `win32/capture/desktop_resolver.hpp` | `resolveCurrentUserDesktopDirectory()`, `resolveDesktopImageDirectory(forwardedDesktopDir)` | Enforces interactive user Desktop under Over-the-Shoulder UAC; never falls back to Admin Desktop. |
| `win32/capture/wic_png_writer.hpp` | `BitmapSurface`, `saveBitmapAsPng(surface, fullPath)` | Built-in WIC PNG encoder; zero external runtime dependencies. |
| `win32/capture/screenshot_capture.hpp` | `captureScreenshotToDesktopImage(forwardedDesktopDir)` | Multi-monitor virtual screen capture to `<Desktop>\image\screenshot_*.png`; silent fail. |
| `win32/termination/tray_refresh.hpp` | `enumerateMessageOnlyWindows()`, `refreshNotificationAreaGhostIcons()` | Bounded `HWND_MESSAGE` scan; silent ghost-icon sweep without moving cursor or restarting shell. |
| `win32/termination/window_enumerator.hpp` | `queryWindowClassName(hwnd)`, `collectSessionWindows(imageByPid, virtualDesktopManager, includeHiddenWindows)` | Top-level + cross-Virtual-Desktop + UWP hosted child PID discovery. |
| `win32/termination/process_terminator.hpp` | `forceTerminateOpenApps()`, `forceTerminateOpenAndTrayApps()` | Atomic re-entrancy guard; Explorer `WM_CLOSE`; `TerminateProcess` for non-protected targets; silent fail. |

## 3. Quality Gate Contract (Stage 11)

- **Line Count**: 100% target files `≤ 250` lines (hard cap `300`, 0 files > 250).
- **Folder Structure**: Every directory `≤ 15` direct items, max depth `≤ 5`, 0 junk-drawer folders, module `README.md` in `src/core/`, `src/win32/`, `tests/unit/`, plus `.github/CODEOWNERS`.
- **Static Quality**: 0 compiler warnings (`-Wall -Wextra -Wpedantic` / `/W4 /permissive- /utf-8`), 0 Blocker, 0 Warning across all 11 stages.
- **Behavior & Tests**: 100% `ctest` unit tests pass + Windows CI PE32 (`0x014C`) and zero external CRT DLL verification pass.
