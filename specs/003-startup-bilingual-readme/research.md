# Technical Research: Startup Bilingual `readme.txt` Generator

**Feature**: `003-startup-bilingual-readme`  
**Date**: 2026-12-29

## 1. File Encoding & Line-Ending Compatibility Across Windows 10 (1507+) & Windows 11 (`FR-004`, `FR-006`)

- **Decision**: Generate `readme.txt` as **UTF-8 with BOM (`0xEF 0xBB 0xBF`)** using **Windows CRLF (`\r\n`)** line endings, and enable `/utf-8` on MSVC in `CMakeLists.txt` (using `u8"..."` C++17 string literals in `src/core/readme_content.cpp`).
- **Rationale**:
  - Classic Windows Notepad on **Windows 10 1507–1809** defaults to the system ANSI codepage when opening a `.txt` file without a BOM, which corrupts Vietnamese diacritics (`ă`, `â`, `đ`, `ê`, `ô`, `ơ`, `ư`, tone marks). Prepending the 3-byte UTF-8 BOM guarantees 100% accurate Vietnamese rendering in Notepad from Windows 10 1507 RTM through Windows 11 24H2+, as well as VS Code and modern editors.
  - Classic Notepad prior to Windows 10 1809 did not treat bare LF (`\n`) as a line break. Emitting CRLF (`\r\n`) guarantees clean readability on every Windows 10 and Windows 11 build.
  - Passing `/utf-8` to MSVC prevents source-encoding drift on Windows runners or developer workstations with non-UTF-8 locales.
- **Alternatives considered**:
  - *UTF-8 without BOM*: Fails Vietnamese rendering in Windows 10 1507–1803 Notepad.
  - *UTF-16LE with BOM*: Doubles file size and can confuse simple CLI text tools (`type`, grep) compared to UTF-8 with BOM.

## 2. Executable-Sibling Path Resolution (`FR-002`)

- **Decision**: Determine the exact directory of the running `.exe` via `GetModuleFileNameW(nullptr, ...)` (using a dynamically resizing buffer up to 32,768 characters to support long Unicode paths and spaces), extract its parent directory using portable `core::buildSiblingReadmePath(exePath)`, and append `readme.txt`.
- **Rationale**:
  - Never relies on Current Working Directory (`GetCurrentDirectoryW` or relative `"readme.txt"`), which frequently points elsewhere when launched via shortcuts, `ShellExecuteExW(runas)`, or external launchers.
  - Handles spaces, Vietnamese Unicode folder names, and OneDrive paths cleanly because all Win32 calls use wide Unicode APIs (`GetModuleFileNameW`, `CreateFileW`, `GetFileAttributesW`, `SetFileAttributesW`).
- **Alternatives considered**:
  - *Relative path `L"readme.txt"`*: Fragile whenever working directory differs from the `.exe` folder.

## 3. Atomic-Style Overwrite, Read-Only Handling & Silent Failure (`FR-003`, `FR-007`)

- **Decision**:
  - Inspect existing attributes via `GetFileAttributesW`; if `readme.txt` exists and has `FILE_ATTRIBUTE_READONLY`, attempt `SetFileAttributesW(path, attrs & ~FILE_ATTRIBUTE_READONLY)` before opening.
  - Open with `CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr)` to create or completely truncate and overwrite without prompts.
  - Write all bytes in a complete `WriteFile` loop and close cleanly via `UniqueHandle`.
  - Wrap the entire operation in `noexcept` + `try/catch (...)`; on any error (read-only directory such as `Program Files` in standard-user mode, locked file, disk full), return `false` silently and never show UI or abort startup.
- **Rationale**:
  - Satisfies strict overwrite (`FR-003`) and stealth silence (`FR-007`) guarantees with zero external libraries.
- **Alternatives considered**:
  - *`std::ofstream` with narrow `std::string` path*: Fails on Unicode paths containing Vietnamese characters under Windows ANSI codepages; native `CreateFileW` handles full UTF-16 Unicode paths reliably.

## 4. Startup Lifecycle Placement (`FR-001`, `FR-008`)

- **Decision**: Execute `win32::writeBilingualReadmeNextToExe()` in `src/win32/main.cpp` immediately **after** `singleInstance.tryAcquire()` succeeds (and after `enableDebugPrivilege()` when elevated), right before initializing `HotkeyListener`.
- **Rationale**:
  - Duplicate launches exit before reaching this step (no race or redundant writes).
  - Non-elevated bootstrap launchers that hand off via `runas` exit before reaching this step (so only the single authoritative running instance writes `readme.txt` once cleanly).
  - Runs in both `RunElevated` and `RunStandardFallback` modes so the file is always created/overwritten whenever the utility launches.
- **Alternatives considered**:
  - *Writing before elevation check*: Would cause both the bootstrap process and the elevated process to race writing `readme.txt` simultaneously.
