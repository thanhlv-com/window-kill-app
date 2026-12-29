# Data Model: Startup Bilingual `readme.txt` Generator

**Feature**: `003-startup-bilingual-readme`  
**Date**: 2026-12-29

This feature adds a deterministic, embedded bilingual guide artifact generated on startup with zero persistent state or configuration files.

## 1. Entities

### 1.1 `BilingualReadmeDocument` (Embedded Content Payload)
Immutable UTF-8 text payload constructed by `core::buildBilingualReadmeUtf8Bytes()` (`FR-004`, `FR-005`, `FR-006`).

| Attribute | Format / Constraint | Validation Rule |
| --------- | ------------------- | --------------- |
| `bomPrefix` | 3 bytes (`0xEF 0xBB 0xBF`) | MUST appear at byte offset `0` so Windows 10 (1507+) & Windows 11 Notepad render Vietnamese diacritics accurately |
| `lineEnding` | CRLF (`\r\n`) | Every line break MUST be `\r\n`; zero bare `\n` characters |
| `vietnameseSection` | UTF-8 Vietnamese with full diacritics | MUST appear FIRST (before English section); covers stealth mode, `F1`, `F2` (all Virtual Desktops & Explorer/tray safety), UAC/fallback, and Task Manager End Task |
| `sectionSeparator` | Visual divider (`====...`) | Clearly separates Vietnamese and English sections |
| `englishSection` | UTF-8 English | MUST appear AFTER Vietnamese section with equivalent coverage of all core features |

---

### 1.2 `SiblingReadmePath`
Derived target path computed by `core::buildSiblingReadmePath(executablePath)` (`FR-002`).

| Input / Output | Type | Rules |
| -------------- | ---- | ----- |
| `executablePath` | `std::wstring_view` | Full path to running `.exe` (e.g., `D:\Tools\window-kill-app.exe` or `C:\Users\Thành\Desktop\app.exe`) |
| `outputPath` | `std::wstring` | Parent directory of `executablePath` + `readme.txt` (e.g., `D:\Tools\readme.txt`); empty string if `executablePath` has no directory separator |

**Path Derivation Rules**:
```text
"D:\Tools\window-kill-app.exe"         → "D:\Tools\readme.txt"
"C:\window-kill-app.exe"               → "C:\readme.txt"
"C:/My Apps/Việt Nam/app.exe"          → "C:/My Apps/Việt Nam/readme.txt"
"window-kill-app.exe" (no dir)         → "" (invalid — skip silently)
""                                     → "" (invalid — skip silently)
```

---

### 1.3 Startup Write Lifecycle
State transition integrated into `wWinMain` (`FR-001`, `FR-007`, `FR-008`):

```text
[SingleInstance::tryAcquire() == true]
   ├── (Optional) enableDebugPrivilege() if RunElevated
   ├── win32::writeBilingualReadmeNextToExe()
   │     ├── GetModuleFileNameW → core::buildSiblingReadmePath()
   │     ├── Clear FILE_ATTRIBUTE_READONLY if set
   │     ├── CreateFileW(CREATE_ALWAYS) + WriteFile(UTF-8 BOM + CRLF bytes)
   │     └── On any error → return false silently (zero UI, never abort startup)
   └── HotkeyListener::initialize() → runMessageLoop()
```
