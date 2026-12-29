# Windows 10+ Compatibility Matrix — `window-kill-app.exe`

`window-kill-app.exe` is distributed as a **single universal 32-bit (`x86`) standalone Windows executable** with static C/C++ runtime linking (zero external DLLs, no Visual C++ Redistributable, no .NET, no installer required).

---

## 1. Supported & Restricted Windows 10+ Matrix

| OS Family | Builds / Versions | Architecture | Editions / Modes | Status | Notes |
|---|---|---|---|---|---|
| **Windows 10** | 1507 (RTM) – 22H2 | `x86` (32-bit) | Home, Pro, Enterprise, Education, LTSC / LTSB | **Supported (Native)** | Runs natively with zero external dependencies; dynamic Per-Monitor DPI fallback for 1507–1607 |
| **Windows 10** | 1507 (RTM) – 22H2 | `x64` (64-bit) | Home, Pro, Enterprise, Education, LTSC / LTSB | **Supported (WOW64)** | Runs via built-in 32-bit compatibility layer; terminates both 32-bit and 64-bit user applications |
| **Windows 11** | 21H2 – 24H2+ | `x64` (64-bit) | Home, Pro, Enterprise, Education, LTSC | **Supported (WOW64)** | Protects Windows 11 shell hosts (`ShellHost.exe`, `SecurityHealthHost.exe`, Taskbar XAML islands), closes multi-tab File Explorer cleanly, and covers all Virtual Desktops |
| **Windows 10** | 1709 – 21H2 | `ARM64` | Home, Pro, Enterprise, Education | **Supported (x86 Emulation)** | Uses Windows 10 ARM's built-in 32-bit x86 emulation (64-bit x64 binaries cannot run on Windows 10 ARM) |
| **Windows 11** | 21H2 – 24H2+ | `ARM64` | Home, Pro, Enterprise, Education | **Supported (Prism / WOW64)** | Runs cleanly; terminates 32-bit, x64, and ARM64 user applications |
| **Windows Server** | 2016 / 2019 / 2022 / 2025 (Desktop Experience) | `x64` | Standard, Datacenter (with Desktop UI) | **Supported (Best Effort)** | Works when interactive Desktop Experience is installed |
| **Windows 11** | 22H2 – 24H2+ | `x64` / `ARM64` | **Smart App Control = On (Enforcement)** | **Requires Code Signing** | Unsigned `.exe` files are blocked by Windows when Smart App Control is enforced; deploy a release signed with a trusted Authenticode certificate |
| **Windows 10 / 11** | All builds | All | **S Mode** (Home / Pro in S Mode) | **Unsupported (OS Policy)** | Microsoft blocks all non-Microsoft-Store `.exe` binaries at the kernel level; switch out of S Mode to run standalone `.exe` utilities |
| **Windows Enterprise** | All builds | All | **WDAC / AppLocker** strict policy | **Requires Allowlist / Signing** | Administrator must allowlist the binary hash (`SHA256SUMS.txt`) or trusted publisher certificate |
| **Windows Server Core / IoT Core** | All builds | All | Headless (no Desktop shell) | **Unsupported** | No interactive Desktop/Window Manager environment |

---

## 2. Runtime Behavior Notes

- **SmartScreen & Antivirus on Unsigned Builds**:
  - On standard Windows 10/11 machines (without Smart App Control Enforcement), downloaded unsigned builds may display the one-time **Windows Defender SmartScreen** prompt (*"More info" → "Run anyway"*).
  - Because the utility runs completely hidden (`HWND_MESSAGE`), captures the screen (`F1`), listens for global hotkeys (`F1`/`F2`), and terminates processes (`F2`), some antivirus engines may flag unsigned builds heuristically; allowlist or sign releases when distributing widely.
- **Over-the-Shoulder UAC (Standard User + Separate Admin Account)**:
  - When a standard user launches `window-kill-app.exe` and approves UAC using a different Administrator account's credentials, `F1` screenshots are still saved exclusively to the **interactive logged-in user's** `<Desktop>\image` folder (including OneDrive-redirected Desktop). If writing to that folder fails due to permissions, the utility fails silently and **never** writes screenshots into the separate Administrator account's Desktop.
- **Multiple Virtual Desktops (`F2`)**:
  - Pressing `F2` closes open user applications (Win32, UWP, and File Explorer folders) across **all Virtual Desktops** in the current logon session while preserving Windows shell components, core OS processes, built-in disk-freeze utilities, and tray-only background applications.
- **System Tray & Hidden User Apps (`F11`) & Disk-Freeze Protection**:
  - Pressing `F11` closes everything covered by `F2` **plus** all non-Windows user applications in the **System Tray** (both visible and overflow `^` areas) and hidden user-session GUI applications (including `HWND_MESSAGE` tray hosts) across Windows 10 (1507–22H2) and Windows 11 (21H2–24H2+), then silently sweeps stale tray ghost icons without restarting `explorer.exe`.
  - Built-in zero-config protection automatically skips **Deep Freeze**, **Shadow Defender**, **Toolwiz Time Freeze**, and common disk-freeze/rollback peers (Reboot Restore Rx, RollBack Rx, Drive Vaccine, Returnil, ShadowUser, Comodo Time Machine, CleanSlate) — along with their child processes — on both `F2` and `F11`.
  - Third-party applications protected by OS kernel self-defense or running elevated while `window-kill-app.exe` is in standard-user fallback mode are skipped silently without dialogs or hangs.
- **DRM / Capture-Protected Windows (`F1`)**:
  - Windows 10 (2004+) and Windows 11 applications using OS-level capture exclusion (`WDA_EXCLUDEFROMCAPTURE`) appear blank/black inside captured PNGs by OS design; screenshot saving continues silently without errors.

---

## 3. Optional Authenticode Code Signing (CI/CD)

The GitHub Actions workflow (`.github/workflows/build-windows.yml`) automatically signs and verifies `window-kill-app.exe` with SHA-256 + RFC 3161 timestamping when both repository secrets are configured:

- `WINDOWS_SIGN_CERT_BASE64`: Base64-encoded PKCS#12 (`.pfx`) code-signing certificate
- `WINDOWS_SIGN_CERT_PASSWORD`: Password for the `.pfx` certificate

When these secrets are not set, the workflow skips signing cleanly and publishes the unsigned universal 32-bit `window-kill-app.exe` alongside `SHA256SUMS.txt` and this compatibility guide.
