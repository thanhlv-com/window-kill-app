#include "core/readme_content.hpp"

namespace core {

std::string buildBilingualReadmeUtf8Bytes() {
    std::string out;
    out.reserve(3200);

    // UTF-8 BOM (EF BB BF) ensures Windows 10 (1507+) & Windows 11 Notepad render Vietnamese diacritics cleanly.
    out.append("\xEF\xBB\xBF", 3);

    out.append(
        u8"========================================================================\r\n"
        u8"HƯỚNG DẪN SỬ DỤNG - WINDOW KILL APP (TIẾNG VIỆT)\r\n"
        u8"========================================================================\r\n"
        u8"\r\n"
        u8"1. TỔNG QUAN\r\n"
        u8"- Ứng dụng chạy hoàn toàn ẩn ở chế độ nền trên Windows 10 và Windows 11:\r\n"
        u8"  không mở cửa sổ, không xuất hiện trên thanh Taskbar, không hiện trong\r\n"
        u8"  Alt+Tab, không có biểu tượng ở khay hệ thống (System Tray) và không\r\n"
        u8"  hiển thị trong mục Apps của Task Manager.\r\n"
        u8"- Bạn chỉ nhìn thấy tiến trình này trong danh sách tiến trình\r\n"
        u8"  (Processes / Details) của Task Manager với tên: window-kill-app.exe.\r\n"
        u8"- Mỗi phiên đăng nhập chỉ chạy tối đa 1 tiến trình duy nhất; mở lại\r\n"
        u8"  file .exe khi ứng dụng đang chạy sẽ tự thoát im lặng.\r\n"
        u8"\r\n"
        u8"2. PHÍM TẮT TOÀN CỤC\r\n"
        u8"- Phím [F1] - Chụp ảnh toàn màn hình:\r\n"
        u8"  * Chụp toàn bộ màn hình hiển thị (hỗ trợ nhiều màn hình và độ phóng\r\n"
        u8"    đại DPI cao) hoàn toàn im lặng, không làm mất tiêu điểm cửa sổ.\r\n"
        u8"  * Tự động lưu thành tệp ảnh PNG không trùng tên theo mốc thời gian\r\n"
        u8"    vào thư mục: Desktop\\image\\ (tự tạo thư mục nếu chưa có, hỗ trợ\r\n"
        u8"    cả Desktop đồng bộ OneDrive).\r\n"
        u8"\r\n"
        u8"- Phím [F2] - Ép buộc đóng tất cả ứng dụng đang mở:\r\n"
        u8"  * Ép đóng lập tức mọi ứng dụng người dùng đang có cửa sổ mở trên\r\n"
        u8"    TẤT CẢ các màn hình ảo (Virtual Desktops), bao gồm ứng dụng đa\r\n"
        u8"    tiến trình (trình duyệt), ứng dụng UWP/Store, cửa sổ đang thu nhỏ\r\n"
        u8"    trên Taskbar, ứng dụng bị treo hoặc có dữ liệu chưa lưu (bỏ qua\r\n"
        u8"    hộp thoại hỏi lưu), và các cửa sổ thư mục File Explorer.\r\n"
        u8"  * Giữ nguyên màn hình Desktop, thanh Taskbar, các tiến trình lõi\r\n"
        u8"    Windows, các ứng dụng chỉ chạy ngầm ở khay hệ thống (System Tray)\r\n"
        u8"    và giữ chính tiện ích này tiếp tục chạy nền.\r\n"
        u8"\r\n"
        u8"3. QUYỀN QUẢN TRỊ (ADMINISTRATOR) & CHẾ ĐỘ DỰ PHÒNG\r\n"
        u8"- Khi khởi chạy, ứng dụng đề nghị nâng quyền Quản trị (UAC) một lần\r\n"
        u8"  để đủ thẩm quyền ép đóng cả các ứng dụng chạy quyền Administrator.\r\n"
        u8"- Nếu bạn từ chối UAC (hoặc tài khoản không có quyền Quản trị), ứng\r\n"
        u8"  dụng tự động chạy nền ở chế độ quyền người dùng thường: vẫn dùng\r\n"
        u8"  được F1 và F2 cho mọi ứng dụng quyền thường, bỏ qua an toàn các\r\n"
        u8"  ứng dụng quyền Administrator mà không báo lỗi.\r\n"
        u8"\r\n"
        u8"4. CÁCH DỪNG / THOÁT ỨNG DỤNG\r\n"
        u8"- Nhấn tổ hợp phím Ctrl + Shift + Esc để mở Task Manager.\r\n"
        u8"- Chuyển sang tab Details (hoặc Background processes trong Processes).\r\n"
        u8"- Chọn tiến trình window-kill-app.exe và bấm End Task.\r\n"
        u8"\r\n"
        u8"========================================================================\r\n"
        u8"USER GUIDE - WINDOW KILL APP (ENGLISH)\r\n"
        u8"========================================================================\r\n"
        u8"\r\n"
        u8"1. OVERVIEW\r\n"
        u8"- This utility runs completely hidden in the background on Windows 10\r\n"
        u8"  and Windows 11: no visible window, no Taskbar entry, no Alt+Tab\r\n"
        u8"  entry, no System Tray icon, and hidden from Task Manager's Apps list.\r\n"
        u8"- It is visible only in Task Manager's process list (Processes /\r\n"
        u8"  Details) as: window-kill-app.exe.\r\n"
        u8"- Only one instance runs per logon session; launching the .exe again\r\n"
        u8"  while already running exits silently.\r\n"
        u8"\r\n"
        u8"2. GLOBAL HOTKEYS\r\n"
        u8"- [F1] - Capture Full-Screen Screenshot:\r\n"
        u8"  * Silently captures the entire virtual screen (multi-monitor and\r\n"
        u8"    high-DPI aware) without stealing focus from your active window.\r\n"
        u8"  * Saves a unique timestamped PNG file into: Desktop\\image\\\r\n"
        u8"    (automatically creates the folder if missing and supports\r\n"
        u8"    OneDrive-redirected Desktop).\r\n"
        u8"\r\n"
        u8"- [F2] - Force-Close All Open Applications:\r\n"
        u8"  * Immediately force-terminates all open-window user applications\r\n"
        u8"    across ALL Virtual Desktops, including multi-process apps\r\n"
        u8"    (browsers), UWP/Store apps, minimized Taskbar windows, hung apps,\r\n"
        u8"    apps with unsaved changes (bypassing save prompts), and File\r\n"
        u8"    Explorer folder windows.\r\n"
        u8"  * Preserves the Windows Desktop, Taskbar, core OS processes,\r\n"
        u8"    background tray-only apps (System Tray), and this utility itself.\r\n"
        u8"\r\n"
        u8"3. ADMINISTRATOR ELEVATION & STANDARD FALLBACK\r\n"
        u8"- On launch, the utility requests Administrator elevation (UAC) once\r\n"
        u8"  so F2 can also terminate elevated Administrator applications.\r\n"
        u8"- If UAC is declined or unavailable, it automatically continues in\r\n"
        u8"  standard-user mode: F1 and F2 still work for all standard-user apps,\r\n"
        u8"  safely skipping elevated apps without showing errors.\r\n"
        u8"\r\n"
        u8"4. HOW TO STOP / EXIT\r\n"
        u8"- Press Ctrl + Shift + Esc to open Task Manager.\r\n"
        u8"- Open the Details tab (or Background processes under Processes).\r\n"
        u8"- Select window-kill-app.exe and click End Task.\r\n");

    return out;
}

std::wstring buildSiblingReadmePath(std::wstring_view executablePath) {
    const size_t sep = executablePath.find_last_of(L"\\/");
    if (sep == std::wstring_view::npos) {
        return {};
    }

    std::wstring result(executablePath.substr(0, sep + 1));
    result += L"readme.txt";
    return result;
}

}  // namespace core
