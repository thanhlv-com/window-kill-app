# 📋 Code Standards Audit Report

## 1. Executive Summary

- **Phạm vi thẩm định (`Target Files`)**: Toàn bộ mã nguồn ứng dụng (`src/core/`, `src/win32/`) và toàn bộ bộ kiểm thử tự động (`tests/unit/`) — **49 tệp C++17 (`.hpp`/`.cpp`)** + `CMakeLists.txt`, `*/README.md`, `.github/CODEOWNERS` (loại trừ `build-tests/`, `.git/`, `.specify/`, `specs/`).
- **Chế độ Rule (`Selected Rules`)**: **Tất cả rules — Full 11 Stages** (Giai đoạn 10 tuân thủ ranh giới Hiến pháp dự án; các quy tắc không tồn tại trong miền sản phẩm C++17 cục bộ như `FUNC-05`, `PERF-01`, `PERF-04` được ghi nhận minh bạch `N/A`).
- **Ngôn ngữ / Framework**: C++17 (`CMAKE_CXX_STANDARD 17`, zero third-party runtime dependencies; static `window_kill_core` + native Win32 GUI executable + host CTest suite).
- **Kết quả thẩm định (Verdict)**: **`APPROVE`**
- **Tổng số phát hiện còn tồn đọng sau tái cấu trúc**:
  - 🔴 **Blockers**: `0` lỗi
  - 🟡 **Warnings**: `0` cảnh báo
  - 🟢 **Suggestions**: `0` đề xuất tồn đọng

---

## 2. Trạng Thái Toàn Bộ 11 Giai Đoạn (11-Stage Matrix)

| # | Giai Đoạn (Stage) | Quy Tắc | Trạng Thái | Tóm Tắt Kết Quả Sau Tái Cấu Trúc |
| --- | --- | --- | --- | --- |
| 1 | **Scope & File Length Scan** | `CORE-01` | ✅ PASS | 49/49 tệp đạt `<= 250` dòng (tệp dài nhất: `src/win32/system/raii_handles.hpp` = **243 dòng**; 0 tệp > 250, 0 tệp > 300). |
| 2 | **Core Architecture & Principles** | `CORE-02`–`06` | ✅ PASS | Tách `getCurrentExecutablePath()` (xóa trùng lặp `elevation`/`readme_writer`), dùng chung `queryWindowClassName()`, bảng `HotkeySlot[3]` xóa lặp 3x ở `HotkeyListener`, tách `process_tree`, `desktop_resolver`, `wic_png_writer`, `window_enumerator`. |
| 3 | **Naming & Identifier Inspection** | `NAME-01`–`04` | ✅ PASS | Chuẩn hóa tên biến đầy đủ (`timestamp`, `context`, `virtualLeft/Top/Width/Height`, `localTime`, `executeInfo`, `privileges`, `keyboardEvent`, `virtualDesktopManager`); tách 100% magic strings/numbers thành `constexpr`. |
| 4 | **Function & Method Design Audit** | `FUNC-01`–`04` (`FUNC-05`: `N/A`) | ✅ PASS | 100% hàm `<= 50` dòng; nhóm tham số >3 thành `KillPlanRequest`, `HotkeyCallbacks`, `BitmapSurface` (trừ chữ ký ABI Win32 bắt buộc bởi OS: `wWinMain`, `windowProc`, `lowLevelKeyboardProc`); `FUNC-05` ghi nhận `N/A` cho C++17. |
| 5 | **Error Handling & Resilience Audit** | `ERR-01`–`02` | ✅ PASS | Áp dụng Guard Clauses nhất quán đầu hàm; mọi khối `catch (...)` tại biên `noexcept` Win32 có giải thích WHY theo Hiến pháp III (vận hành ẩn, thất bại im lặng tuyệt đối). |
| 6 | **Formatting & Structure Audit** | `FMT-01`–`06` | ✅ PASS | 0 độ lồng > 3 tầng (đã làm phẳng `lowLevelKeyboardProc` và `tray_refresh`); 0 tab; 0 trailing space; 0 dòng trống kép; 100% ngoặc khối `{}` nhiều dòng; 0 dòng code > 120 ký tự; 0 chuỗi nối > 2 cấp. |
| 7 | **Comments & Hygiene Audit** | `CMT-01`–`03` | ✅ PASS | 0 Dead Code (không còn biến/hàm/include thừa hay mã bị comment-out); comment chỉ giải thích WHY (ràng buộc OS/privacy/stealth). |
| 8 | **Security & Resource Hygiene** | `SEC-01`–`03` | ✅ PASS | 0 hardcoded secrets; 100% tài nguyên dùng RAII (`UniqueHandle`, `UniqueLocalMem`, `UniqueModule`, `UniqueHook`, `UniqueScreenDc`, `UniqueMemoryDc`, `UniqueBitmap`, `ScopedGdiSelection`, `ComPtr`, `CoTaskMemPtr`, `ComInitializer`); kiểm tra đầy đủ đầu vào ngoại lai. |
| 9 | **Performance & Resource Efficiency** | `PERF-02`–`03` (`PERF-01`, `PERF-04`: `N/A`) | ✅ PASS | Tra cứu PID `O(1)` qua `ProcessIndex`, giới hạn duyệt `HWND_MESSAGE` (`kMaxMessageOnlyWindows = 4096`), không cấp phát lặp thừa trong vòng lặp nóng; `PERF-01` (DB/Network) & `PERF-04` (Frontend Render) là `N/A`. |
| 10 | **Folder & Module Structure Audit** | `DIR-01`–`05` | ✅ PASS | Giữ nguyên ranh giới Hiến pháp (`src/core/`, `src/win32/`, `tests/unit/`); phân nhóm `src/win32/` thành `system/`, `lifecycle/`, `capture/`, `termination/`; mọi thư mục `<= 15` mục, max depth = `3`, 0 junk-drawer, DAG 1 chiều sạch, bổ sung `src/core/README.md`, `src/win32/README.md`, `tests/unit/README.md`, `.github/CODEOWNERS`. |
| 11 | **Automated Verification & Gate** | `VERIFY-01`–`02` | ✅ PASS | Build host `-Wall -Wextra -Wpedantic -Werror` đạt 0 cảnh báo; `ctest` đạt **37/37 tests (100%)**; kiểm tra tự động 11 giai đoạn đạt **0 Errors, 0 Warnings**. |

---

## 3. Chi Tiết Các Vi Phạm Đã Phát Hiện & Khắc Phục (Resolved Findings)

### 🔴 Blockers Đã Khắc Phục (7/7 → 0 còn lại)

1. **`CORE-01` — `tests/unit/test_process_selector.cpp` (368 dòng > 300)**:
   - **Khắc phục**: Tách Leaf-First thành `tests/unit/test_process_helpers.hpp` (38 dòng), `tests/unit/test_process_selector_windows.cpp` (167 dòng) và `tests/unit/test_process_selector_tray_and_freeze.cpp` (163 dòng).
2. **`FUNC-03` — `core::buildKillPlan` (5 tham số rời rạc)**:
   - **Khắc phục**: Gom thành tham số đối tượng `core::KillPlanRequest` (`src/core/process_selector.hpp`).
3. **`FUNC-03` — `win32::HotkeyListener::initialize` (4 tham số rời rạc)**:
   - **Khắc phục**: Gom 3 callback thành `win32::HotkeyCallbacks` (`src/win32/lifecycle/hotkey_listener.hpp`).
4. **`FUNC-03` — `win32::saveBitmapAsPng` (4 tham số rời rạc)**:
   - **Khắc phục**: Gom `bitmap`/`width`/`height` thành `win32::BitmapSurface` (`src/win32/capture/wic_png_writer.hpp`).
5. **`FMT-01` — `HotkeyListener::lowLevelKeyboardProc` (lồng điều kiện 4 tầng)**:
   - **Khắc phục**: Làm phẳng bằng Guard Clause và bảng `HotkeySlot[3]` + `handleFallbackKeyEvent` (độ lồng tối đa 2 tầng).
6. **`FUNC-01` — `core::buildKillPlan` (185 dòng gộp chỉ mục, lọc cửa sổ, leo gốc đa tiến trình, duyệt BFS)**:
   - **Khắc phục**: Tách rõ `src/core/process_tree.{hpp,cpp}` (chỉ mục & duyệt cây tiến trình) và `src/core/process_selector.{hpp,cpp}` (thu thập hạt giống từ cửa sổ).
7. **`SEC-02` / `PERF-02` — Giải phóng tài nguyên thủ công (`LocalFree`, `FreeLibrary`, `CloseHandle`, `SelectObject`)**:
   - **Khắc phục**: Bọc toàn bộ bằng `UniqueLocalMem`, `UniqueModule`, `UniqueHandle`, và `ScopedGdiSelection` trong `src/win32/system/raii_handles.hpp` và `src/win32/system/gdi_handles.hpp`.

### 🟡 Warnings Đã Khắc Phục (Toàn Bộ → 0 còn lại)

- **`CORE-01` (251–300 dòng)**: Tách `screenshot_capture.cpp` (290 dòng) → `desktop_resolver.{hpp,cpp}` + `wic_png_writer.{hpp,cpp}` + `screenshot_capture.{hpp,cpp}`; tách `process_terminator.cpp` (287 dòng) → `window_enumerator.{hpp,cpp}` + `process_terminator.{hpp,cpp}`; tách `raii_handles.hpp` → `raii_handles.hpp` (243 dòng) + `gdi_handles.hpp` (131 dòng).
- **`CORE-02` (DRY)**: Hợp nhất `getCurrentExecutablePath()` vào `src/win32/system/executable_path.{hpp,cpp}`; dùng chung `queryWindowClassName()` giữa `window_enumerator.cpp` và `tray_refresh.cpp`; thay lặp 3 lần F1/F2/F11 bằng `std::array<HotkeySlot, 3>`.
- **`NAME-03` / `NAME-04`**: Thay toàn bộ chuỗi/hằng số cố định (`L"image"`, `L"conhost.exe"`, `L"readme.txt"`, `L"screenshot_"`, `L".png"`, `L"runas"`, tên DLL/Proc DPI, tên lớp cửa sổ khay hệ thống, PID hệ thống `4`, độ trễ quét `120ms`) bằng `constexpr`; mở rộng toàn bộ viết tắt không chuẩn (`ts`, `ctx`, `vx/vy/vw/vh`, `st`, `sei`, `tp`, `wc`, `kb`, `vdm`, `cs`, `sep`, `tmp`, `tc`).
- **`FUNC-02` (Hàm > 50 dòng)**: Tách `buildBilingualReadmeUtf8Bytes`, `isProtectedDiskFreezeProcess`, `HotkeyListener::initialize`, `inspectInteractiveShellDesktop`, `saveBitmapAsPng`, `captureScreenshotToDesktopImage`, `executeTerminationSweep`, `enumTopLevelWindowsProc` và các `TEST_CASE` dài xuống `<= 50` dòng.
- **`FMT-03` / `FMT-05` / `FMT-06`**: Chuẩn hóa dòng trống tách đoạn, bọc toàn bộ dòng > 120 ký tự, tách 4 biểu thức nối dài > 2 cấp (`process_selector.cpp`, `process_tree.cpp`, `window_enumerator.cpp`).
- **`DIR-02` / `DIR-05`**: Giảm mật độ `src/win32/` từ 16 mục xuống 6 mục (4 thư mục năng lực `system/`, `lifecycle/`, `capture/`, `termination/`, mỗi thư mục `4–8` mục); bổ sung `src/core/README.md`, `src/win32/README.md`, `tests/unit/README.md` và `.github/CODEOWNERS`.

---

## 4. Kết Quả Kiểm Tra Tự Động (Automated Checks)

- [x] **Độ dài tệp (`CORE-01`)**: 49/49 tệp `<= 250` dòng (**0 errors, 0 warnings**; Max file: **243 dòng** tại `src/win32/system/raii_handles.hpp`).
- [x] **Cấu trúc thư mục (`DIR-02`, `DIR-04`, `DIR-05`)**: **0 errors, 0 warnings** (`src/core`: 15 items, `src/win32`: 6 items, `src/win32/*`: 4–8 items, `tests/unit`: 11 items; Max depth: `3`; 0 junk-drawer).
- [x] **Ranh giới DAG (`DIR-03` & Constitution I)**: **0 vi phạm** (0 `<windows.h>`/`win32/` trong `src/core/` và `tests/unit/`; 0 phụ thuộc ngược từ `src/win32/system/`; 0 include không phân giải được).
- [x] **Định dạng & Vệ sinh (`FMT-01`–`06`, `FUNC-02`, `SEC-01`)**: **0 errors, 0 warnings**.
- [x] **Biên dịch nghiêm ngặt (`-Wall -Wextra -Wpedantic -Werror`)**: **Pass sạch 0 cảnh báo, 0 lỗi**.
- [x] **Unit Tests (`ctest --test-dir build-tests --output-on-failure -V`)**: **37/37 Passed (100%)**.
- [x] **Windows CI & Runtime Verification**: Đường dẫn `CMakeLists.txt` đồng bộ với `.github/workflows/build-windows.yml` (MSVC Release x86 `/W4 /permissive- /utf-8`, kiểm tra PE32 `0x014C` và `dumpbin /dependents` zero external CRT); các bước kiểm thử thực tế trên Windows 10/11 đã ghi nhận tại [quickstart.md](quickstart.md).

---

## 5. Quyết Định Cổng Nghiệm Thu (Gate Decision)

- **Quyết định**: **`✅ APPROVE`** (0 Blockers, 0 Warnings, 100% Automated Checks & Unit Tests Passed).
