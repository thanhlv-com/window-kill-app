<!--
Sync Impact Report
- Version change: unratified template -> 1.0.0
- Modified principles:
  - Template Principle 1 -> I. Portable Core & Thin Win32 Separation
  - Template Principle 2 -> II. Zero-Dependency Universal Standalone Binary
  - Template Principle 3 -> III. Stealth Operation & Strictly Silent Resilience (NON-NEGOTIABLE)
  - Template Principle 4 -> IV. OS Safety, Process Protection & User Privacy
  - Template Principle 5 -> V. Host-Testable Core & CI Binary Verification
  - (added) -> VI. Simplicity & Focused Modularity
- Added sections:
  - Technical & Platform Constraints (populated from Template Section 2)
  - Development Workflow & Quality Gates (populated from Template Section 3)
- Removed sections: None
- Templates requiring updates:
  - ✅ updated: .specify/templates/plan-template.md (aligned Constitution Check gates with Principles I-VI)
  - ✅ updated: .specify/templates/spec-template.md (added stealth, OS safety, privacy & compatibility spec guidance)
  - ✅ updated: .specify/templates/tasks-template.md (updated mandatory src/core/ CTest policy, paths & binary verification tasks)
  - ✅ verified (no changes needed): .specify/templates/checklist-template.md
  - ✅ verified (no changes needed): .agents/skills/speckit-*/SKILL.md
  - ✅ verified (aligned): COMPATIBILITY.md
- Follow-up TODOs: None
-->

# window-kill-app Constitution

## Core Principles

### I. Portable Core & Thin Win32 Separation

All domain logic, state machines, process-protection allowlists, window/process selection rules,
screenshot naming, interactive capture-destination policies, path derivation, and embedded
document builders MUST reside in `src/core/` as portable C++17 with zero `<windows.h>` or
Windows-SDK dependencies so `window_kill_core` compiles and runs identically on macOS, Linux,
and Windows. All native Win32 API calls, COM interfaces, OS handles, and window interactions
MUST live in thin adapter modules under `src/win32/` and manage every kernel, GDI, hook, and
COM resource through RAII wrappers (`src/win32/raii_handles.hpp`).

*Rationale*: Isolating business and safety rules from Win32 primitives guarantees deterministic,
fast host unit testing on non-Windows machines and keeps OS-specific code minimal and auditable.

### II. Zero-Dependency Universal Standalone Binary

The shipped deliverable MUST be a single, standalone, static-linked universal 32-bit (`x86` /
PE32) native Windows executable (`window-kill-app.exe`) built in C++17 against built-in Windows
SDK libraries only (`kernel32`, `user32`, `gdi32`, `shell32`, `advapi32`, `ole32`, `uuid`,
`windowscodecs`, `dwmapi`). Third-party runtime libraries, external CRT DLLs (`VCRUNTIME*`,
`MSVCP*`, `UCRTBASE`, `libgcc`, `libstdc++`), `.NET`, installers, and external config files
MUST NOT be required at runtime. The binary MUST support Windows 10 (1507 RTM through 22H2 on
x86, x64, and ARM64) and Windows 11 (21H2 through 24H2+ on x64 and ARM64) via an
architecture-neutral `asInvoker` manifest (`processorArchitecture="*"`) and graceful runtime
API probing (such as Per-Monitor V2 -> Per-Monitor V1 `shcore` -> System DPI fallback).

*Rationale*: A single static PE32 binary executes natively on 32-bit Windows 10, via WOW64 on
64-bit Windows 10/11, and via built-in x86 emulation/Prism on Windows 10/11 ARM64 with zero
deployment prerequisites.

### III. Stealth Operation & Strictly Silent Resilience (NON-NEGOTIABLE)

The application MUST execute exclusively as a Windows GUI-subsystem background process
(`HWND_MESSAGE` window, `/SUBSYSTEM:WINDOWS` or `-mwindows`) with zero console window, zero
visible UI, zero Taskbar button, zero `Alt+Tab` entry, zero System Tray icon, and zero Task
Manager **Apps** presence (visible only under **Background processes / Details**). Startup MUST
enforce per-session single-instance ownership (`Local\` mutex) around UAC handoff, attempt
programmatic `runas` self-elevation with automatic silent fallback to standard-user mode when
UAC is declined or unavailable, and maintain near-zero idle CPU via an event-driven message
loop. Every failure path—including UAC denial, read-only directories, locked files, DRM capture
exclusion, or inaccessible processes—MUST fail silently (`SetErrorMode` enforced on entry; no
popups, dialogs, console output, or uncaught exceptions escaping Win32 entry points).

*Rationale*: Any visible dialog, window flash, or unhandled error violates the utility's core
stealth contract and disrupts the active user session.

### IV. OS Safety, Process Protection & User Privacy

Force-termination (`F2`) MUST strictly preserve the Windows kernel, Session 0 services, Windows
10 and Windows 11 shell and Desktop/Taskbar hosts (`explorer.exe` shell, `ShellHost.exe`,
`SecurityHealthHost.exe`, critical OS processes, and shell window classes), tray-only
background applications, and the utility's own PID. File Explorer folder windows MUST be closed
gracefully (`WM_CLOSE` on folder handles only) without terminating the `explorer.exe` shell,
and cross-Virtual-Desktop sweeps MUST exclude suspended UWP ghost windows. Under
Over-the-Shoulder UAC (standard user elevating via a separate Administrator account), user
artifacts such as `F1` screenshots MUST resolve exclusively to the interactive logged-in user's
Desktop (via `--desktop-dir` handoff or shell-token lookup) and MUST NEVER write or fall back
to a separate Administrator account's Desktop.

*Rationale*: Elevated termination and capture carry high blast radius; deterministic allowlists
and strict user-profile isolation prevent OS instability and cross-account data leakage.

### V. Host-Testable Core & CI Binary Verification

Every policy, allowlist, selector, naming algorithm, path resolver, and content generator added
to or modified in `src/core/` MUST include deterministic, zero-dependency unit tests in
`tests/unit/` executed via `ctest` on the host OS before merge. All C++ targets MUST compile
cleanly with strict warnings (`/W4 /permissive- /utf-8` on MSVC; `-Wall -Wextra -Wpedantic` on
GCC/Clang/MinGW) and UTF-8 source encoding so multilingual content builds identically across all
locales. Automated Windows CI (`.github/workflows/build-windows.yml`) MUST build the Release
binary, run `ctest`, assert the PE32 x86 machine header (`0x014C`), verify zero external CRT
DLL dependencies via `dumpbin /dependents`, generate `SHA256SUMS.txt`, and support optional
non-blocking Authenticode signing.

*Rationale*: Host-runnable CTest coverage combined with automated PE and import-table audits
catches regressions early even when features are authored on macOS or Linux.

### VI. Simplicity & Focused Modularity

Code MUST remain concise, single-responsibility, and dependency-free: target under 300 lines
per source file, prefer standard C++17 and direct Win32 primitives, and avoid speculative
abstractions or dead code. OS-enforced platform limits and security caveats (such as Windows S
Mode, Smart App Control Enforcement on unsigned builds, WDAC/AppLocker, Windows Server Core,
and `WDA_EXCLUDEFROMCAPTURE` DRM windows) MUST be documented transparently in
`COMPATIBILITY.md` rather than bypassed with unsafe or undocumented hacks.

*Rationale*: A small, transparent codebase is easier to audit for OS safety, faster to build,
and keeps startup and hotkey latencies within strict sub-second budgets.

## Technical & Platform Constraints

- **Language & Build System**: C++17 (`CMAKE_CXX_STANDARD 17`, extensions disabled), CMake
  3.20+, MSVC (`-arch=x86`, static CRT `/MT`, `/utf-8`) for official Windows CI builds, and
  MinGW-w64 (`cmake/toolchains/mingw-w64-i686.cmake`) for cross-compilation.
- **Performance Budgets**: Stealth startup `<1s`; startup bilingual `readme.txt` write `<50ms`;
  `F1` multi-monitor high-DPI PNG screenshot capture & save `<1s` (supporting 5+ rapid captures
  in 2s with zero filename collisions); `F2` full cross-Virtual-Desktop termination sweep
  `<2s`; near-zero idle CPU.
- **Local Filesystem & Encoding Contracts**: `F1` writes on demand to
  `<Interactive User Known Desktop>\image\screenshot_YYYYMMDD_HHMMSS_mmm.png`. Authoritative
  startup writes `<exe-dir>\readme.txt` as UTF-8 with BOM and CRLF line endings (Vietnamese
  guide first, English guide second) silently without opening Notepad or blocking startup on
  read-only paths.
- **Packaging & Signing**: Release artifacts MUST publish `window-kill-app.exe`,
  `SHA256SUMS.txt`, and `COMPATIBILITY.md`. CI MUST apply SHA-256 + RFC 3161 Authenticode
  signing when `WINDOWS_SIGN_CERT_BASE64` and `WINDOWS_SIGN_CERT_PASSWORD` secrets are present
  and skip signing cleanly when omitted.

## Development Workflow & Quality Gates

- **Spec-Driven Delivery**: Every feature MUST progress through Spec Kit artifacts
  (`spec.md` -> `plan.md` with Constitution Check -> `tasks.md` -> implementation) under
  `specs/<###-feature-name>/`.
- **Mandatory Pre-Merge Gates**:
  1. All `src/core/` additions and modifications MUST pass `ctest --output-on-failure` locally
     with zero compiler warnings.
  2. Windows CI (`.github/workflows/build-windows.yml`) MUST pass Release x86 compilation,
     `ctest`, PE32 (`0x014C`) header verification, and `dumpbin /dependents` zero-external-CRT
     verification.
  3. Changes touching `src/win32/` or `resources/` MUST include updated Windows 10/11
     verification steps in the feature's `quickstart.md`, and any change to OS support, runtime
     caveats, or distribution policy MUST update `COMPATIBILITY.md`.
- **Exception Handling**: Any intentional deviation from Core Principles I-VI (such as adding a
  runtime dependency, altering target architecture, or introducing visible UI) MUST be recorded
  and justified in the feature's `plan.md` Complexity Tracking table before implementation.

## Governance

This constitution supersedes informal practices and ad-hoc conventions in the `window-kill-app`
repository.

- **Amendment Procedure**: Amendments MUST update `.specify/memory/constitution.md` with a
  refreshed Sync Impact Report, a semantic version bump with rationale, and a consistency audit
  across `.specify/templates/` and repository documentation (`COMPATIBILITY.md` and active
  feature guidance).
- **Versioning Policy**: Semantic Versioning (`MAJOR.MINOR.PATCH`):
  - `MAJOR`: Backward-incompatible governance changes, principle removals, or redefinitions.
  - `MINOR`: New principle or section added, or materially expanded mandatory guidance.
  - `PATCH`: Clarifications, wording improvements, typo fixes, or non-semantic refinements.
- **Compliance Review**: Every feature `plan.md` MUST pass a Constitution Check against
  Principles I-VI prior to Phase 0 research and again after Phase 1 design. Pull requests and
  code reviews MUST verify compliance before merge.

**Version**: 1.0.0 | **Ratified**: 2026-12-29 | **Last Amended**: 2026-12-29
