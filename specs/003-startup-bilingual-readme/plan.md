# Implementation Plan: Startup Bilingual `readme.txt` Generator

**Branch**: `003-startup-bilingual-readme` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)  
**Input**: Feature specification from `/specs/003-startup-bilingual-readme/spec.md`

## Summary

Automatically create or overwrite a UTF-8 (with BOM, CRLF) bilingual usage guide named `readme.txt` in the exact same directory as `window-kill-app.exe` on every authoritative startup (both Elevated Administrator and Standard-User Fallback modes). The file places the **Vietnamese guide first** and the **English guide second**, renders Vietnamese diacritics cleanly in default Windows Notepad across all Windows 10 (1507+) and Windows 11 builds, executes completely silently (never opens Notepad or shows error dialogs), and never blocks or aborts startup if the folder is read-only or locked.

## Technical Context

**Language/Version**: C++17 (portable content & path-derivation logic in `src/core/`; thin native Win32 file writer in `src/win32/`)  
**Primary Dependencies**: Windows OS built-in `kernel32` APIs only (`GetModuleFileNameW`, `GetFileAttributesW`, `SetFileAttributesW`, `CreateFileW`, `WriteFile`); zero third-party libraries; `/utf-8` compiler flag added for MSVC to guarantee identical UTF-8 string encoding across all build locales  
**Storage**: Local Windows filesystem (`<exe-directory>\readme.txt`, created/overwritten on startup)  
**Testing**: CTest + zero-dependency C++17 unit tests (`tests/unit/test_readme_content.cpp`) verifying UTF-8 BOM, CRLF line endings, Vietnamese-first ordering, required content coverage in both languages, and sibling path derivation edge cases on macOS/Linux/Windows  
**Target Platform**: Single universal 32-bit (`x86`) Windows `.exe` targeting Windows 10 (1507–22H2) and Windows 11 (21H2–24H2+)  
**Project Type**: Standalone Windows desktop background utility  
**Performance Goals**: File creation/overwrite completes in `<50ms` (well under `<1s` startup budget) with zero UI flash  
**Constraints**: Zero external runtime DLLs; 100% stealth & silent failure on read-only/locked targets; runs once per authoritative startup after single-instance acquisition and elevation resolution; full Vietnamese diacritics support in classic Win10 1507 Notepad and Win11 Notepad  
**Scale/Scope**: 2 new portable core files (`readme_content.hpp/cpp`), 2 new Win32 adapter files (`readme_writer.hpp/cpp`), 1 new unit test file (`test_readme_content.cpp`), minimal wiring in `src/win32/main.cpp` and `CMakeLists.txt`

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **Status**: `.specify/memory/constitution.md` remains the unfilled default template (no ratified project-specific constitution rules yet).
- **Pre-Research & Post-Design Gate Evaluation**:
  - **Simplicity & Minimal Dependencies**: PASS — Pure embedded UTF-8 content + built-in Win32 `CreateFileW`/`WriteFile`; zero new libraries.
  - **Modularity & Testability**: PASS — Bilingual payload builder and sibling path derivation live in portable `src/core/readme_content.*` and are unit-tested on any host OS via CTest, separated from thin Win32 file I/O in `src/win32/readme_writer.*`.
  - **Safety & Stealth**: PASS — Runs only after single-instance acquisition (no dual-write race during UAC handoff), clears read-only attribute only when permitted, and fails completely silently on write errors without disrupting `F1`/`F2`.
  - **Violations**: None.

## Project Structure

### Documentation (this feature)

```text
specs/003-startup-bilingual-readme/
├── plan.md                          # This file (/speckit-plan output)
├── research.md                      # Phase 0 encoding, path, overwrite & lifecycle decisions
├── data-model.md                    # Phase 1 document & path model + startup transition
├── quickstart.md                    # Phase 1 test & end-to-end verification guide
├── contracts/
│   └── readme-file-contract.md      # Phase 1 filesystem & content contract
├── checklists/
│   └── requirements.md              # Spec quality checklist (16/16 passing)
└── tasks.md                         # Phase 2 output (created by /speckit-tasks)
```

### Source Code Changes (repository root)

```text
CMakeLists.txt                       # Add /utf-8 for MSVC; register readme_content.cpp, readme_writer.cpp & test_readme_content.cpp

src/
├── core/
│   ├── readme_content.hpp           # NEW: buildBilingualReadmeUtf8Bytes(), buildSiblingReadmePath()
│   └── readme_content.cpp           # NEW: Embedded UTF-8 BOM + CRLF Vietnamese-first + English guide & path helper
└── win32/
    ├── readme_writer.hpp            # NEW: writeBilingualReadmeNextToExe() noexcept
    ├── readme_writer.cpp            # NEW: GetModuleFileNameW + clear read-only + CreateFileW(CREATE_ALWAYS) + WriteFile
    └── main.cpp                     # Invoke win32::writeBilingualReadmeNextToExe() right after singleInstance.tryAcquire()

tests/unit/
└── test_readme_content.cpp          # NEW: Verify BOM, CRLF, Vietnamese-first order, required topics & sibling path edge cases
```

**Structure Decision**: Follows the project's established `src/core/` (portable, host-testable) vs `src/win32/` (thin native Windows I/O) architecture, keeping each module concise (<200 lines) and independently testable.

## Complexity Tracking

No Constitution Check violations; table not required.
