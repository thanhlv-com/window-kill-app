# Quickstart & Validation Guide: Stealth Hotkey Utility

**Feature**: `001-stealth-hotkey-utility`  
**Contract Reference**: [runtime-interface.md](contracts/runtime-interface.md)  
**Data Model Reference**: [data-model.md](data-model.md)

---

## 1. Prerequisites

### Option A — Native Windows Build (Recommended for final verification)
- Windows 10 or Windows 11 (64-bit)
- **CMake 3.20+**
- Either **Visual Studio 2022 / Build Tools for C++ (MSVC)** or **MinGW-w64 (GCC x86_64)**

### Option B — Cross-Compile Windows `.exe` + Run Unit Tests on macOS / Linux
- **CMake 3.20+** and native C++17 compiler (`clang++` or `g++`) for running portable unit tests
- **MinGW-w64** cross-compiler for producing the Windows `.exe`:
  - macOS: `brew install mingw-w64`
  - Ubuntu/Debian: `sudo apt-get install mingw-w64`

---

## 2. Build & Run Portable Unit Tests (Any OS: macOS / Linux / Windows)

```bash
cmake -S . -B build-tests -DBUILD_TESTING=ON
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

**Expected Outcome**: All unit tests for `startup_policy`, `protected_processes`, `process_selector` (UWP, multi-process trees, Explorer window separation, tray-only preservation, self/session protection), and `screenshot_naming` pass with 0 failures.

---

## 3. Build Standalone Windows `.exe`

### On Windows (MSVC)
```powershell
cmake -S . -B build-win -G "Visual Studio 17 2022" -A x64
cmake --build build-win --config Release
# Output: build-win\Release\window-kill-app.exe
```

### On macOS / Linux (Cross-Compile via MinGW-w64)
```bash
cmake -S . -B build-win64 \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/mingw-w64-x86_64.cmake \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=OFF
cmake --build build-win64
# Output: build-win64/window-kill-app.exe
```

**Verify standalone binary** (optional on macOS/Linux):
```bash
file build-win64/window-kill-app.exe
# Expected: PE32+ executable (GUI) x86-64, for MS Windows
```

---

## 4. End-to-End Validation Checklist on Windows 10 / 11

Copy `window-kill-app.exe` to a Windows 10/11 machine (no dev tools needed) and verify each scenario:

1. **Stealth & Admin Elevation (`SC-001`, `SC-005`)**:
   - Double-click `window-kill-app.exe` → accept Windows UAC prompt.
   - Verify: no visible window, no Taskbar icon, not in `Alt+Tab`, no System Tray icon (including overflow arrow), absent from Task Manager **Apps**, present once in Task Manager **Details** / **Background processes**.
   - Double-click `window-kill-app.exe` a second time → verify no UAC prompt appears, no error pops up, and still only 1 process exists in Task Manager.
2. **Standard-User Fallback (`SC-005`)**:
   - End the process in Task Manager → double-click `window-kill-app.exe` → click **No** on the UAC prompt.
   - Verify: no error dialog appears, process remains running silently in Task Manager **Details**, and `F1`/`F2` still respond.
3. **Instant Screenshot via `F1` (`SC-002`, `SC-003`)**:
   - Ensure `Desktop\image` does not exist (delete if present).
   - Focus any application (e.g., Notepad or browser) and press `F1`.
   - Verify: `Desktop\image` is created automatically with a valid crisp PNG matching all monitors, with zero popups or focus loss.
   - Press `F1` 5 times rapidly within 2 seconds → verify 5 distinct PNG files exist in `Desktop\image`.
4. **Force-Kill All Open Apps via `F2` (`SC-004`, `SC-006`)**:
   - Open at least 5 apps: Notepad with unsaved text, a multi-tab browser (Chrome/Edge), a File Explorer folder window, a Calculator (UWP) window, and an elevated Command Prompt (when testing elevated mode). Also leave a tray-only app (e.g., Unikey or minimized-to-tray chat app) running with no open window.
   - Press `F2`.
   - Verify within 2 seconds: all 5 open-window apps and the File Explorer folder window close immediately with zero "Save changes?" prompts; Desktop & Taskbar remain responsive; the tray-only app remains running; and `window-kill-app.exe` remains in Task Manager **Details** and still responds to a subsequent `F1` press.
5. **Clean Termination**:
   - Open Task Manager → Details → End Task on `window-kill-app.exe`.
   - Verify `F1` and `F2` immediately return to normal Windows behavior.
