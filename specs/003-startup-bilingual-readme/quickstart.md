# Quickstart & Verification Guide: Startup Bilingual `readme.txt`

**Feature**: `003-startup-bilingual-readme`  
**Date**: 2026-12-29

This guide verifies that `readme.txt` generation works end-to-end per [spec.md](spec.md), [data-model.md](data-model.md), and [readme-file-contract.md](contracts/readme-file-contract.md).

---

## 1. Host Unit Tests (macOS / Linux / Windows)

```bash
cmake -S . -B build-tests -DBUILD_TESTING=ON
cmake --build build-tests --parallel
ctest --test-dir build-tests --output-on-failure -V
```

**Expected**: All unit tests (including `test_readme_content.cpp`) pass with zero compiler warnings.

---

## 2. End-to-End Windows 10 / 11 Verification Scenarios

1. **Fresh Creation (`SC-001`, `SC-002`, `SC-003`)**:
   - Place `window-kill-app.exe` in a writable folder (including a path with spaces and Vietnamese characters, e.g., `D:\Tiện ích test\`).
   - Confirm no `readme.txt` exists, then launch `window-kill-app.exe`.
   - Verify no window/Notepad/popup opens, and `readme.txt` appears in the exact same folder within `<1s`.
   - Open `readme.txt` in default Windows **Notepad** (test on both Windows 10 and Windows 11): verify Vietnamese text with full diacritics appears at the top, English section follows below, line breaks render cleanly, and `F1`, `F2`, stealth mode, UAC/fallback, and Task Manager exit steps are clearly documented.
2. **Overwrite Existing File (`FR-003`)**:
   - End the running process in Task Manager.
   - Replace `readme.txt` with dummy content (`"old custom text"`) and optionally set its Read-only attribute.
   - Re-launch `window-kill-app.exe`: verify `readme.txt` is completely overwritten with the fresh bilingual guide without any prompt.
3. **Standard-User Fallback & UAC Launch (`FR-001`, `FR-008`)**:
   - Test both accepting UAC (Admin mode) and declining UAC / passing `--no-elevate` (Standard fallback mode): verify `readme.txt` is created/overwritten cleanly in both cases.
4. **Silent Failure on Unwritable Directory (`SC-004`)**:
   - Copy `window-kill-app.exe` to a read-only folder (or remove write permissions on the folder) and run in standard-user mode (`--no-elevate`).
   - Verify zero error popups appear and both `F1` and `F2` continue functioning normally.
