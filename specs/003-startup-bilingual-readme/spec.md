# Feature Specification: Tự động Tạo Tệp Hướng dẫn Song ngữ `readme.txt` khi Khởi chạy

**Feature Branch**: `003-startup-bilingual-readme`

**Created**: 2026-12-29

**Status**: Draft

**Input**: User description: "khi mở ứng dụng, hãy tạo 1 file có đuổi .txt ở trong hướng dẫn cách sử dụng app này bằng tiếng việt và tiếng anh. Tiếng việt ở đầu. Nếu file đã có rồi thì ghi đè. Tên file là readme.txt"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Tự động tạo tệp hướng dẫn song ngữ `readme.txt` khi mở ứng dụng (Priority: P1)

Khi người dùng mở ứng dụng lần đầu tiên (ở cả chế độ quyền Quản trị hay chế độ dự phòng quyền người dùng thường), ứng dụng tự động tạo một tệp văn bản tên `readme.txt` tại **cùng thư mục chứa tệp thực thi `.exe` của ứng dụng** hoàn toàn âm thầm ở chế độ nền. Khi người dùng mở tệp `readme.txt` bằng trình đọc văn bản mặc định của Windows, phần hướng dẫn bằng **Tiếng Việt** hiển thị ở đầu tệp với đầy đủ dấu tiếng Việt rõ ràng, theo sau là phần hướng dẫn tương đương bằng **Tiếng Anh**, giúp bất kỳ người dùng nào cũng biết ngay cách dùng các phím tắt và cách dừng ứng dụng.

**Why this priority**: Vì ứng dụng chạy ẩn hoàn toàn không có giao diện hay biểu tượng khay hệ thống, tệp `readme.txt` tự sinh ra khi khởi chạy là kênh hướng dẫn duy nhất giúp người dùng biết cách sử dụng `F1`, `F2` và cách tắt tiện ích mà không làm phá vỡ trạng thái chạy ẩn.

**Independent Test**: Xóa sạch `readme.txt` (nếu có), khởi chạy ứng dụng, sau đó mở tệp `readme.txt` vừa được tạo ra bằng Notepad trên Windows để xác nhận tệp tồn tại, hiển thị đúng dấu tiếng Việt ở phần đầu, có đầy đủ phần tiếng Anh phía dưới và không hề tự mở cửa sổ hay popup nào lúc khởi chạy.

**Acceptance Scenarios**:

1. **Given** chưa có tệp `readme.txt` tại vị trí lưu và ứng dụng chưa chạy, **When** người dùng mở ứng dụng, **Then** hệ thống tự động tạo tệp `readme.txt` hoàn toàn im lặng trong vòng dưới 1 giây mà không mở cửa sổ văn bản hay hiển thị thông báo nào.
2. **Given** tệp `readme.txt` vừa được tạo, **When** người dùng mở tệp bằng trình xem văn bản mặc định trên Windows 10 hoặc Windows 11, **Then** toàn bộ nội dung hiển thị rõ ràng không lỗi ký tự dấu tiếng Việt, phần hướng dẫn Tiếng Việt nằm ở đầu tệp và phần hướng dẫn Tiếng Anh nằm ngay bên dưới.
3. **Given** người dùng đọc nội dung `readme.txt`, **When** đối chiếu với tính năng thực tế của ứng dụng, **Then** cả bản Tiếng Việt và bản Tiếng Anh đều hướng dẫn đầy đủ: công dụng phím `F1` (chụp toàn màn hình lưu vào `Desktop/image`), công dụng phím `F2` (ép buộc đóng toàn bộ ứng dụng đang mở trên tất cả màn hình ảo), hành vi chạy ẩn nền, cách dừng ứng dụng qua danh sách tiến trình (Task Manager) và lưu ý quyền Quản trị / chế độ dự phòng quyền thường.

---

### User Story 2 - Luôn ghi đè `readme.txt` nếu tệp đã tồn tại sẵn (Priority: P1)

Nếu tại vị trí lưu đã tồn tại sẵn một tệp tên `readme.txt` (từ phiên bản cũ, nội dung đã bị chỉnh sửa hoặc bị hỏng), mỗi khi người dùng khởi chạy ứng dụng, hệ thống tự động ghi đè toàn bộ nội dung tệp `readme.txt` bằng bản hướng dẫn song ngữ chuẩn mới nhất mà không hỏi xác nhận và không tạo thêm bản sao trùng tên.

**Why this priority**: Đáp ứng trực tiếp yêu cầu bắt buộc "nếu file đã có rồi thì ghi đè", đảm bảo người dùng luôn có bản hướng dẫn chính xác, đồng nhất với phiên bản ứng dụng đang chạy.

**Independent Test**: Tạo sẵn một tệp `readme.txt` chứa nội dung giả (ví dụ `"old content"`), khởi chạy ứng dụng, sau đó mở lại `readme.txt` để xác nhận nội dung cũ đã bị thay thế hoàn toàn bằng hướng dẫn song ngữ mới nhất.

**Acceptance Scenarios**:

1. **Given** đã có sẵn tệp `readme.txt` chứa nội dung cũ hoặc bị chỉnh sửa, **When** người dùng khởi chạy ứng dụng, **Then** tệp `readme.txt` được ghi đè hoàn toàn bằng nội dung hướng dẫn mới nhất (Tiếng Việt ở đầu, Tiếng Anh ở sau) mà không xuất hiện hộp thoại hỏi xác nhận ghi đè.
2. **Given** người dùng đã xóa `readme.txt` sau lần chạy trước và khởi chạy lại ứng dụng ở phiên mới, **When** ứng dụng khởi chạy lại, **Then** tệp `readme.txt` được tái tạo lại đầy đủ như ban đầu.

---

### User Story 3 - Xử lý lỗi ghi tệp im lặng và giữ nguyên tính ẩn nền (Priority: P2)

Khi ứng dụng được mở từ một vị trí không thể ghi tệp (ví dụ thư mục chỉ đọc, thiếu quyền ghi, ổ đĩa đầy hoặc tệp `readme.txt` đang bị khóa cứng bởi chương trình khác), ứng dụng không bị thoát, không hiện hộp thoại báo lỗi làm lộ tiến trình và vẫn tiếp tục chạy nền bình thường để phục vụ phím tắt `F1` và `F2`.

**Why this priority**: Giữ nguyên cam kết chạy ẩn tuyệt đối và không gián đoạn chức năng cốt lõi `F1`/`F2` ngay cả trong các điều kiện môi trường bất lợi.

**Independent Test**: Đặt thuộc tính chỉ đọc (Read-only) hoặc chạy ứng dụng trong thư mục bị chặn quyền ghi, mở ứng dụng và xác nhận không xuất hiện popup lỗi nào trong khi phím `F1` và `F2` vẫn hoạt động bình thường.

**Acceptance Scenarios**:

1. **Given** vị trí đích không có quyền ghi hoặc tệp `readme.txt` đang bị khóa không thể ghi đè, **When** người dùng mở ứng dụng, **Then** hệ thống bỏ qua lỗi ghi tệp một cách im lặng (không hiện cửa sổ lỗi hay thông báo) và vẫn đi vào chế độ chạy nền lắng nghe `F1`/`F2` bình thường.
2. **Given** ứng dụng nâng quyền Quản trị (UAC được chấp nhận) hoặc từ chối nâng quyền (chạy ở chế độ người dùng thường), **When** phiên chính thức khởi chạy xong, **Then** tệp `readme.txt` được tạo/ghi đè đúng một lần sạch sẽ mà không gây xung đột ghi đồng thời giữa tiến trình khởi mồi và tiến trình nâng quyền.

---

### Edge Cases

- **Tệp `readme.txt` hiện có bị đặt thuộc tính chỉ đọc (Read-only)**: Nếu hệ điều hành từ chối ghi đè hoặc cần xử lý, hệ thống không được hiện lỗi hay dừng ứng dụng; vẫn ưu tiên ghi đè khi có đủ quyền hoặc bỏ qua im lặng nếu bị chặn.
- **Đường dẫn chứa dấu cách hoặc ký tự tiếng Việt (Unicode)**: Tệp `readme.txt` vẫn phải được tạo và ghi đè chính xác khi đường dẫn thư mục chứa dấu cách, ký tự có dấu tiếng Việt hoặc nằm trên thư mục đồng bộ OneDrive.
- **Mở tệp `readme.txt` trên Windows 10 đời đầu (1507–1809) và Windows 11**: Nội dung tiếng Việt có dấu phải hiển thị đúng trên Notepad mặc định ở cả các bản Windows 10 cũ lẫn Windows 11 mới (không bị lỗi chữ có dấu hoặc mất xuống dòng).
- **Chạy tệp `.exe` từ thư mục bị hạn chế quyền ghi (như `Program Files` ở chế độ người dùng thường hoặc USB chỉ đọc)**: Nếu thư mục chứa tệp `.exe` không thể ghi, hệ thống bỏ qua lỗi tạo/ghi đè `readme.txt` hoàn toàn im lặng và vẫn vận hành bình thường các phím tắt `F1`/`F2`.
- **Người dùng vô tình mở tệp `.exe` lần thứ hai khi ứng dụng đã đang chạy nền**: Phiên chạy trùng lặp vẫn tự thoát âm thầm theo cơ chế chống chạy trùng lặp mà không gây treo hoặc hỏng tệp `readme.txt`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Mỗi khi phiên ứng dụng chính thức khởi chạy (ở cả chế độ quyền Quản trị lẫn chế độ dự phòng quyền người dùng thường), hệ thống MUST tự động tạo tệp hướng dẫn sử dụng có tên chính xác là `readme.txt`.
- **FR-002**: Hệ thống MUST lưu tệp `readme.txt` vào **cùng thư mục chứa tệp thực thi `.exe` của ứng dụng** (độc lập với thư mục làm việc hiện hành lúc gọi chạy ứng dụng).
- **FR-003**: Nếu tệp `readme.txt` đã tồn tại tại vị trí lưu, hệ thống MUST tự động ghi đè toàn bộ nội dung tệp bằng nội dung hướng dẫn mới nhất mà không hỏi xác nhận người dùng và không tạo tệp trùng tên khác.
- **FR-004**: Nội dung tệp `readme.txt` MUST trình bày song ngữ đầy đủ với thứ tự cố định: phần hướng dẫn **Tiếng Việt** đặt ở đầu tệp, phân tách rõ ràng với phần hướng dẫn **Tiếng Anh** nằm ngay bên dưới.
- **FR-005**: Cả hai phần Tiếng Việt và Tiếng Anh trong `readme.txt` MUST cung cấp đầy đủ, chính xác và thống nhất các hướng dẫn sử dụng cốt lõi của ứng dụng:
  - Tổng quan ứng dụng chạy ẩn nền (không hiện cửa sổ, Taskbar, `Alt+Tab`, System Tray; chỉ hiển thị trong danh sách tiến trình Task Manager).
  - Hướng dẫn phím **`F1`**: chụp toàn màn hình (hỗ trợ nhiều màn hình, không làm mất tiêu điểm) và tự động lưu ảnh PNG không trùng tên vào thư mục `Desktop/image`.
  - Hướng dẫn phím **`F2`**: ép buộc đóng lập tức tất cả ứng dụng đang có cửa sổ mở trên mọi màn hình ảo (kể cả app treo hoặc chưa lưu), đồng thời giữ nguyên Desktop/Taskbar, tiến trình hệ thống và các ứng dụng chỉ chạy ngầm ở khay hệ thống.
  - Hướng dẫn quyền Quản trị (UAC) và chế độ dự phòng quyền người dùng thường.
  - Hướng dẫn cách tắt/dừng ứng dụng hoàn toàn thông qua Task Manager (Processes / Details → End Task).
- **FR-006**: Tệp `readme.txt` MUST được ghi ở định dạng văn bản thuần tương thích Windows (hỗ trợ đầy đủ ký tự tiếng Việt có dấu và định dạng xuống dòng chuẩn Windows) để hiển thị chính xác ngay khi mở bằng trình đọc văn bản mặc định trên mọi phiên bản Windows 10 (từ 1507) và Windows 11.
- **FR-007**: Quá trình tạo hoặc ghi đè `readme.txt` MUST diễn ra hoàn toàn im lặng ở chế độ nền — không tự động mở tệp lên màn hình, không hiện thông báo hay hộp thoại lỗi. Nếu việc ghi tệp thất bại (thư mục chỉ đọc, thiếu quyền, ổ đầy, tệp bị khóa), ứng dụng MUST bỏ qua im lặng và vẫn tiếp tục vận hành đầy đủ `F1`/`F2`.
- **FR-008**: Việc tạo/ghi đè `readme.txt` MUST chỉ thực hiện bởi phiên tiến trình chính thức sau khi đã qua bước kiểm tra chống chạy trùng lặp và hoàn tất bước quyết định quyền khởi chạy (nâng quyền hoặc dự phòng), tránh xung đột ghi đồng thời giữa tiến trình khởi mồi và tiến trình nâng quyền.

### Key Entities *(include if feature involves data)*

- **Tệp Hướng dẫn Song ngữ (`readme.txt`)**: Tệp văn bản thuần chứa tài liệu hướng dẫn sử dụng ứng dụng gồm hai phần có cấu trúc rõ ràng (phần 1: Tiếng Việt, phần 2: Tiếng Anh), luôn được làm mới (tạo mới hoặc ghi đè) mỗi khi ứng dụng khởi chạy.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% các lần khởi chạy ứng dụng trên thư mục có quyền ghi (cả khi chưa có tệp lẫn khi đã có tệp `readme.txt` cũ) tạo mới hoặc ghi đè thành công tệp `readme.txt` trong vòng dưới 1 giây mà không mở bất kỳ cửa sổ hay thông báo nào.
- **SC-002**: 100% nội dung trong `readme.txt` hiển thị đúng dấu tiếng Việt và đúng bố cục xuống dòng khi mở bằng Notepad mặc định trên Windows 10 (từ bản 1507) và Windows 11, với phần Tiếng Việt xuất hiện trước phần Tiếng Anh.
- **SC-003**: 100% các tính năng chính của ứng dụng (`F1`, `F2`, chạy ẩn nền, nâng quyền/dự phòng và cách dừng ứng dụng qua Task Manager) được mô tả rõ ràng, đồng nhất ở cả hai ngôn ngữ để người dùng mới có thể sử dụng đúng ngay sau khi đọc tệp.
- **SC-004**: Trong 100% kịch bản vị trí đích bị chặn quyền ghi hoặc tệp bị khóa, ứng dụng không báo lỗi, không bị thoát và vẫn đáp ứng bình thường cả `F1` và `F2`.

## Assumptions

- **Không tự mở tệp sau khi tạo**: Để giữ trọn vẹn nguyên tắc chạy ẩn tuyệt đối của ứng dụng (không lộ cửa sổ giao diện khi khởi chạy), hệ thống chỉ tạo/ghi đè `readme.txt` trên ổ đĩa chứ không tự bật cửa sổ Notepad.
- **Chạy trùng lặp**: Khi người dùng mở thêm tệp `.exe` lúc một phiên đã đang chạy nền sẵn, phiên mới thoát im lặng theo cơ chế single-instance hiện tại mà không cần ghi lại tệp.
- **Ngôn ngữ & tính đồng bộ nội dung**: Nội dung hướng dẫn được tích hợp sẵn bên trong ứng dụng để hoạt động hoàn toàn độc lập không cần kết nối mạng hay tệp ngoài kèm theo.
