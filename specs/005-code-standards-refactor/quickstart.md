# Quickstart & Verification Guide: Code Standards Refactoring

**Feature**: `005-code-standards-refactor` | **Date**: 2026-12-29

## 1. Prerequisites

- **Host build & unit tests (macOS / Linux / Windows)**: CMake 3.20+, C++17 compiler (Clang / GCC / MSVC), `ctest`, Python 3.
- **Windows release verification**: Visual Studio Build Tools (`-arch=x86`), Windows 10 (1507–22H2) and/or Windows 11 (21H2–24H2+).

## 2. Host Build & Unit Tests (macOS / Linux / Windows)

```bash
cmake -S . -B build-tests -DBUILD_TESTING=ON
cmake --build build-tests --parallel
ctest --test-dir build-tests --output-on-failure -V
```

**Expected outcome**:
- Compiles `window_kill_core` and `unit_tests` with **0 compiler warnings** under `-Wall -Wextra -Wpedantic` (or `/W4 /permissive- /utf-8` on MSVC).
- `100% tests passed, 0 tests failed`.

## 3. Automated Code-Standards Verification (Stages 1, 6, 10, 11)

Run the file-length, folder-structure, formatting, and dependency-DAG checks across `src/` and `tests/`:

1. **File Length (`CORE-01`)**: Confirm 100% of `.hpp`/`.cpp` files in `src/` and `tests/` are `<= 250` lines (0 errors, 0 warnings).
2. **Folder Structure (`DIR-02`, `DIR-04`, `DIR-05`)**: Confirm every directory under `src/` and `tests/` has `<= 15` direct items, nesting depth `<= 5`, 0 junk-drawer folders, `README.md` present in `src/core/`, `src/win32/`, `tests/unit/`, and `.github/CODEOWNERS` present.
3. **Strict DAG (`DIR-03` & Constitution Principle I)**: Confirm zero `<windows.h>` or `win32/` includes in `src/core/` and `tests/unit/`, and zero upward includes from `src/win32/system/` into sibling adapters.
4. **Formatting & Hygiene (`FMT-01`..`FMT-06`, `CMT-03`)**: Confirm 0 lines > 120 chars (excluding unbreakable string literals), 0 tabs, 0 trailing whitespace, 0 consecutive blank lines, 0 single-line control statements without braces, nesting depth `<= 3`, and 0 dead/commented-out code.
5. **Audit Report (`VERIFY-02`)**: Inspect `specs/005-code-standards-refactor/audit-report.md` and confirm `0 Blockers`, `0 Warnings`, and verdict `✅ APPROVE`.

## 4. Windows 10/11 End-to-End Verification (Required for `src/win32/` Changes)

Run on Windows 10 (1507–22H2) and Windows 11 (21H2–24H2+) using the CI-built `window-kill-app.exe` (x86 PE32):

1. **Binary Integrity (CI / Local MSVC x86)**:
   - Confirm `.github/workflows/build-windows.yml` builds Release x86 cleanly with `/W4 /permissive- /utf-8`, passes `ctest`, asserts PE32 machine header `0x014C`, and reports zero external CRT DLLs (`VCRUNTIME*`, `MSVCP*`, `UCRTBASE`, `libgcc`, `libstdc++`) via `dumpbin /dependents`.
2. **Stealth Startup & Bilingual `readme.txt`**:
   - Launch `window-kill-app.exe` in a writable directory. Confirm zero window, zero Taskbar button, zero Alt+Tab entry, zero System Tray icon, zero Task Manager **Apps** presence (only **Background processes / Details**), and `readme.txt` created with UTF-8 BOM + CRLF (Vietnamese first, English second).
   - Launch a second copy while running; confirm it exits silently.
   - Test both UAC accepted and UAC declined (standard-user fallback) — zero error dialogs in both cases.
3. **`F1` Screenshot Capture**:
   - Press `F1` across multi-monitor / high-DPI displays (and 5+ rapid presses within 2 seconds). Confirm unique `screenshot_YYYYMMDD_HHMMSS_mmm.png` files in `<Interactive User Desktop>\image\` within `< 1s`, including Over-the-Shoulder UAC isolation.
4. **`F2` Open-Window Termination**:
   - Open standard Win32 apps, multi-process browser, UWP app, File Explorer folder, apps on Virtual Desktop 2, and a System Tray-only app. Press `F2`. Confirm all open apps and folder windows close within `< 2s`, while Desktop/Taskbar, System Tray-only app, disk-freeze software, and `window-kill-app.exe` remain intact.
5. **`F11` Extended System Tray Termination & Disk-Freeze Protection**:
   - With open apps, visible & overflow (`^`) System Tray apps, and protected disk-freeze software running, press `F11`. Confirm all user apps (open + tray + hidden) terminate within `< 2s`, ghost icons clear silently, and Windows OS/shell, disk-freeze software, and `window-kill-app.exe` remain completely intact.
