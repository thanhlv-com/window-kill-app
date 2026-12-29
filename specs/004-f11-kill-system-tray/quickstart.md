# Quickstart & Validation Guide: F11 System Tray Termination & Disk-Freeze Protection

**Feature**: `004-f11-kill-system-tray` | **Date**: 2026-12-29

## 1. Host Build & Unit Tests (macOS / Linux / Windows)

Run portable core unit tests (covers `F2` regression, `F11` System Tray & hidden-window selection, `HWND_MESSAGE` apps, Deep Freeze / Shadow Defender / Toolwiz Time Freeze & peer protection, Windows System32/SystemApps hidden-helper safety, and bilingual `readme.txt` verification):

```bash
cmake -S . -B build-tests -DBUILD_TESTING=ON
cmake --build build-tests --parallel
ctest --test-dir build-tests --output-on-failure -V
```

**Expected**: Zero compiler warnings (`-Wall -Wextra -Wpedantic` or `/W4 /permissive- /utf-8`) and 100% of CTest unit test cases passing.

## 2. Optional Cross-Compilation Check (macOS / Linux with MinGW-w64 i686)

If `i686-w64-mingw32-g++` is installed locally, verify the universal 32-bit PE32 `.exe` compiles cleanly with zero warnings:

```bash
cmake -S . -B build-win32 \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/mingw-w64-i686.cmake \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=OFF
cmake --build build-win32 --parallel
```

On Windows CI (`.github/workflows/build-windows.yml`), verify Release x86 MSVC build, `ctest`, PE32 (`0x014C`) header check, and `dumpbin /dependents` zero-external-CRT check.

## 3. Windows 10 / Windows 11 End-to-End Verification Checklist

1. **Startup & Bilingual `readme.txt` (`FR-008`, `SC-005`)**:
   - Launch `window-kill-app.exe` in a writable folder (test both UAC-approved Admin mode and UAC-declined Standard-User fallback).
   - Confirm stealth operation (no window, Taskbar, `Alt+Tab`, System Tray icon, or Task Manager **Apps** entry; visible only in **Details / Background processes**).
   - Open sibling `readme.txt` in default Windows Notepad: verify Vietnamese section appears first, English section second, clean Vietnamese diacritics, and accurate documentation of `[F1]`, `[F2]`, and `[F11]` (including Deep Freeze / Shadow Defender / Toolwiz Time Freeze exemption).
2. **`F2` Backward Compatibility (`FR-002`, `SC-003`)**:
   - Open 3 visible user apps (e.g., browser, Notepad with unsaved text, File Explorer folder) and minimize 3 user apps to System Tray (e.g., Zalo, Telegram, UniKey — spanning both visible tray and `^` overflow).
   - Press `F2`: confirm all 3 open-window apps & File Explorer folder close immediately, while all 3 System Tray apps remain alive and untouched.
3. **`F11` Full Termination Including System Tray & Hidden Apps (`FR-001`, `FR-003`, `FR-006`, `SC-001`)**:
   - Re-open 3 visible apps + keep 3+ user apps in System Tray (both visible area and `^` overflow area).
   - Press `F11`: confirm all open-window apps AND all user System Tray apps terminate within `<2s` with zero confirmation prompts or error dialogs; confirm tray ghost icons clear silently without Desktop/Taskbar flicker.
4. **Disk-Freeze Protection (`FR-004`, `SC-002`)**:
   - On a Windows machine running **Deep Freeze**, **Shadow Defender**, or **Toolwiz Time Freeze** (with tray icon active and/or management window open) alongside normal user tray apps:
   - Press `F11` (and separately `F2`): confirm all normal user apps terminate while 100% of disk-freeze processes and tray icons remain running undisturbed.
5. **Stability & Repeated Invocation (`FR-005`, `FR-007`, `SC-004`)**:
   - Press `F11` 10 times consecutively on Windows 10 and Windows 11.
   - Verify Desktop, Taskbar, Windows Security tray icon, volume/network/clock shell components remain 100% stable and `window-kill-app.exe` continues responding to `F1`, `F2`, and `F11`.
   - In Standard-User fallback mode with an elevated user tray app open, confirm `F11` terminates all standard-user apps and skips the elevated app silently without dialogs or hanging.
