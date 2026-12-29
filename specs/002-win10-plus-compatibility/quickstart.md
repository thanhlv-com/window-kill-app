# Quickstart & Verification Guide: Universal Windows 10+ Compatibility

**Feature**: `002-win10-plus-compatibility`  
**Date**: 2026-12-29

This guide defines the build commands, portable unit-test checks, and end-to-end Windows 10/11 verification scenarios proving compliance with [spec.md](spec.md), [data-model.md](data-model.md), and [compatibility-interface.md](contracts/compatibility-interface.md).

---

## 1. Host Unit Tests (macOS / Linux / Windows)

Run all portable core unit tests (including Virtual Desktop selection, OTS-UAC desktop destination policy, and expanded Windows 10/11 protected processes):

```bash
cmake -S . -B build-tests -DBUILD_TESTING=ON
cmake --build build-tests --parallel
ctest --test-dir build-tests --output-on-failure -V
```

**Expected outcome**: 100% of unit tests pass with zero warnings.

---

## 2. Build Universal 32-bit (`x86`) Windows `.exe`

### Option A — Native Windows (MSVC x86 / Win32)

```powershell
cmake -S . -B build-win32 -A Win32 -DBUILD_TESTING=ON
cmake --build build-win32 --config Release --parallel
ctest --test-dir build-win32 -C Release --output-on-failure -V
```

*(Alternatively, inside an `x86` Visual Studio Developer PowerShell, build with `-G Ninja -DCMAKE_BUILD_TYPE=Release` to produce `build-win32\window-kill-app.exe` independently of the installed Visual Studio version.)*

Output binary: `build-win32\Release\window-kill-app.exe` (PE32 32-bit executable, static CRT `/MT`).

### Option B — Cross-Compile from macOS / Linux (MinGW-w64 i686)

```bash
cmake -S . -B build-mingw32 \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/mingw-w64-i686.cmake \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=OFF
cmake --build build-mingw32 --parallel
```

Output binary: `build-mingw32/window-kill-app.exe` (PE32 32-bit executable, static runtime).

---

## 3. Binary Verification Checks

Verify the produced `.exe` is a standalone 32-bit PE binary with no external CRT/MinGW DLL dependencies and architecture-neutral manifest:

```powershell
# On Windows (Developer PowerShell):
dumpbin /headers build-win32\Release\window-kill-app.exe | Select-String "machine"
dumpbin /dependents build-win32\Release\window-kill-app.exe
```

**Expected**:
- Machine header reports `x86` (32-bit).
- Imports contain ONLY built-in Windows OS DLLs (`KERNEL32.dll`, `USER32.dll`, `GDI32.dll`, `SHELL32.dll`, `ADVAPI32.dll`, `OLE32.dll`, `DWMAPI.dll`); ZERO `VCRUNTIME140.dll`, `MSVCP140.dll`, `libgcc`, or `libstdc++`.

---

## 4. End-to-End Windows 10+ Validation Scenarios

Validate the **same single `window-kill-app.exe`** across clean test VMs/machines:

1. **Multi-Architecture Launch (`SC-001`, `SC-002`)**:
   - Run on clean Windows 10 32-bit, Windows 10 64-bit (1507/LTSC & 22H2), Windows 11 64-bit (21H2–24H2+), and Windows 10/11 ARM64.
   - Verify startup `<1s`, zero UI/Taskbar/Tray/Task Manager Apps presence, visible only in Processes/Details.
2. **Cross-Bitness Force Kill (`FR-002`, `SC-001`)**:
   - On Windows 10/11 64-bit (and ARM64), open 64-bit/ARM64 apps (e.g., 64-bit Chrome/Edge, Notepad with unsaved text, VS Code) + UWP app (Calculator) + multi-tab File Explorer.
   - Press `F2`: verify all opened apps terminate `<2s`, File Explorer windows close, Desktop/Taskbar/Quick Settings remain 100% functional, and `window-kill-app.exe` stays alive.
3. **Multiple Virtual Desktops (`FR-005`, `SC-003`)**:
   - Create Virtual Desktop 2 (`Win+Ctrl+D`), open a browser and Notepad on Desktop 2, switch back to Desktop 1, open another app on Desktop 1, and keep a tray-only app running.
   - Press `F2` from Desktop 1: verify apps on **both Desktop 1 and Desktop 2** are terminated while the tray-only app and Windows shell remain intact.
4. **Over-the-Shoulder UAC Capture Path (`FR-006`, `SC-004`)**:
   - Sign in as Standard User **Account A**. Launch `window-kill-app.exe` and enter Admin **Account B** credentials in UAC (test both direct double-click auto-elevation and Right-Click → "Run as administrator").
   - Press `F1`: verify the PNG screenshot is saved inside **Account A's** `<Desktop>\image\` (including OneDrive Desktop if enabled) and **nothing** is created in Account B's Desktop.
5. **High-DPI Multi-Monitor Capture on Early Win10 & Win11 (`FR-003`)**:
   - Configure 125%–200% DPI scaling (or mixed-DPI dual monitors) on Windows 10 (1507–1607 / LTSC) and Windows 11.
   - Press `F1` 5 times rapidly: verify 5 distinct uncropped full-resolution PNG files are created in `<Desktop>\image\`.
6. **Optional Code Signing CI Gate (`FR-009`)**:
   - Run GitHub Actions workflow without signing secrets → verify build succeeds and publishes `window-kill-app.exe` + `SHA256SUMS.txt`.
   - Run with signing secrets configured → verify `signtool verify /pa` passes before checksum generation.
