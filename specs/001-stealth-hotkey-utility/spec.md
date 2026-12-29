# Feature Specification: Tiện ích Chạy nền Ẩn với Phím tắt Chụp màn hình (F1) và Ép đóng Ứng dụng (F2)

**Feature Branch**: `001-stealth-hotkey-utility`

**Created**: 2026-12-14

**Status**: Draft

**Input**: User description: "tôi muốn tạo một ứng dụng window file dạng exe với tính năng sau. 1. Ần F1 sẽ thực hiện chụp ảnh và lưu vào desktop/image. 2. Ấn F2 sẽ kill tất cả cấc app đang mở, ép kill bằng được nhé. 3. Ứng dụng này ẩn khỏi list app đang mở, ẩn khỏi khay stay, ẩn hết, chỉ hiển thị ở trong list process thôi. Yêu cầu bổ sung: viết bằng ngôn ngữ C hoặc C++."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Chạy nền ẩn hoàn toàn trên Windows (Priority: P1)

Người dùng chạy một tệp thực thi độc lập (`.exe`) trên máy tính Windows. Ngay sau khi khởi chạy, ứng dụng hoạt động hoàn toàn âm thầm ở chế độ nền: không mở bất kỳ cửa sổ nào, không xuất hiện trên thanh tác vụ (Taskbar), không có trong danh sách chuyển đổi cửa sổ (`Alt+Tab`), không có biểu tượng ở khay hệ thống (System Tray), và không xuất hiện trong mục danh sách ứng dụng đang mở (Apps). Người dùng hoặc quản trị viên chỉ có thể nhìn thấy ứng dụng này khi kiểm tra danh sách tiến trình (Processes / Details) của hệ thống.

**Why this priority**: Đây là điều kiện vận hành cốt lõi cho toàn bộ ứng dụng — đảm bảo tiện ích không gây cản trở giao diện làm việc và giữ trạng thái ẩn tuyệt đối đúng như yêu cầu trước khi kích hoạt bất kỳ phím tắt nào.

**Independent Test**: Khởi chạy tệp `.exe` trên Windows, sau đó kiểm tra màn hình chính, thanh Taskbar, tổ hợp phím `Alt+Tab`, khay hệ thống (bao gồm cả phần biểu tượng ẩn) và danh sách Apps so với danh sách Processes/Details trong trình quản lý tác vụ; xác nhận tiến trình đang chạy nhưng hoàn toàn không lộ diện ở các khu vực giao diện người dùng.

**Acceptance Scenarios**:

1. **Given** người dùng đang ở màn hình Desktop Windows và ứng dụng chưa chạy, **When** người dùng kích hoạt tệp `.exe` và đồng ý cấp quyền Quản trị (Administrator) tại hộp thoại xác nhận của hệ điều hành, **Then** ứng dụng khởi chạy thành công với quyền Quản trị ở chế độ ẩn nền: không hiển thị cửa sổ giao diện, không có mục trên Taskbar, không xuất hiện trong `Alt+Tab` và không tạo biểu tượng trong khay hệ thống (System Tray).
2. **Given** người dùng kích hoạt tệp `.exe` nhưng từ chối cấp quyền Quản trị (hoặc tài khoản hiện tại không có quyền Quản trị), **When** yêu cầu nâng quyền không được chấp thuận, **Then** ứng dụng không thoát hay báo lỗi mà tự động chuyển sang chạy nền ẩn với quyền người dùng thường, giữ đầy đủ khả năng lắng nghe `F1` và `F2`.
3. **Given** ứng dụng đang chạy nền (dù ở quyền Quản trị hay quyền người dùng thường), **When** người dùng mở trình quản lý tác vụ của Windows, **Then** ứng dụng không xuất hiện trong danh sách ứng dụng đang mở (Apps) mà chỉ hiển thị trong danh sách tiến trình (Background processes / Details).
4. **Given** ứng dụng đã đang chạy nền, **When** người dùng vô tình khởi chạy lại tệp `.exe` lần thứ hai, **Then** hệ thống không tạo thêm phiên chạy trùng lặp, giữ nguyên một tiến trình duy nhất đang hoạt động mà không hiển thị thông báo lỗi.
5. **Given** ứng dụng đang chạy nền, **When** người dùng chọn kết thúc tiến trình này trong danh sách tiến trình của hệ thống, **Then** ứng dụng dừng hẳn và giải phóng toàn bộ phím tắt đã đăng ký.

---

### User Story 2 - Chụp ảnh màn hình nhanh bằng phím F1 (Priority: P1)

Trong lúc đang sử dụng bất kỳ ứng dụng nào hoặc đang ở màn hình Desktop, người dùng chỉ cần nhấn phím `F1`. Ứng dụng tự động chụp lại toàn bộ hình ảnh đang hiển thị trên màn hình và lưu ngay thành tệp ảnh trong thư mục `Desktop/image` của người dùng hiện tại, hoàn toàn im lặng và không làm gián đoạn thao tác đang làm.

**Why this priority**: Đây là một trong hai chức năng thao tác trực tiếp cốt lõi của người dùng, mang lại giá trị sử dụng ngay lập tức và có thể kiểm thử độc lập với tính năng đóng ứng dụng.

**Independent Test**: Khởi chạy ứng dụng, mở một cửa sổ bất kỳ, nhấn phím `F1` nhiều lần liên tiếp và kiểm tra thư mục `Desktop/image` để xác nhận các tệp ảnh mới được lưu đầy đủ, đúng nội dung màn hình và không có bất kỳ thông báo bật lên nào.

**Acceptance Scenarios**:

1. **Given** ứng dụng đang chạy nền và thư mục `Desktop/image` chưa tồn tại, **When** người dùng nhấn phím `F1`, **Then** hệ thống tự động tạo thư mục `Desktop/image` và lưu tệp ảnh chụp toàn màn hình vào đó với tên tệp duy nhất.
2. **Given** ứng dụng đang chạy nền và người dùng đang thao tác bên trong một ứng dụng khác (ví dụ trình duyệt hoặc trình soạn thảo), **When** người dùng nhấn phím `F1`, **Then** ảnh chụp màn hình được lưu thành công vào `Desktop/image` mà không làm mất tiêu điểm (focus) của ứng dụng hiện tại, không hiện hộp thoại hay thông báo màn hình.
3. **Given** trong thư mục `Desktop/image` đã có ảnh chụp trước đó, **When** người dùng nhấn `F1` nhiều lần liên tiếp (kể cả trong cùng một giây), **Then** mỗi lần nhấn tạo ra một tệp ảnh riêng biệt theo mốc thời gian và không ghi đè lên các ảnh đã lưu trước đó.

---

### User Story 3 - Ép buộc đóng tất cả ứng dụng đang mở bằng phím F2 (Priority: P2)

Trong lúc đang có nhiều ứng dụng mở cửa sổ trên màn hình (kể cả những ứng dụng bị treo, ứng dụng đa tiến trình, cửa sổ thư mục File Explorer hoặc ứng dụng đang có dữ liệu chưa lưu hỏi xác nhận thoát), người dùng nhấn phím `F2`. Ứng dụng lập tức ép buộc chấm dứt toàn bộ các ứng dụng đang có cửa sổ mở (và các tiến trình con liên quan) mà không cần chờ xác nhận từ người dùng, đồng thời giữ nguyên màn hình Desktop, thanh Taskbar, các ứng dụng chỉ chạy ngầm ở khay hệ thống, các tiến trình lõi Windows và giữ chính tiện ích này tiếp tục chạy nền để dùng tiếp `F1`/`F2`.

**Why this priority**: Đây là chức năng thao tác cốt lõi thứ hai của người dùng, có thể phát triển và kiểm thử độc lập sau khi nền tảng chạy ẩn và lắng nghe phím tắt toàn cục đã sẵn sàng.

**Independent Test**: Mở đồng thời nhiều ứng dụng có cửa sổ (trình duyệt web có nhiều tab, trình soạn thảo có văn bản chưa lưu, cửa sổ thư mục File Explorer, ứng dụng chạy quyền Administrator khi tiện ích được cấp quyền), đồng thời giữ một ứng dụng chạy ẩn trong khay hệ thống; nhấn phím `F2` và xác nhận tất cả các ứng dụng đang có cửa sổ mở bị đóng lập tức mà không hiện hộp thoại hỏi lưu, trong khi Desktop/Taskbar, ứng dụng khay hệ thống và chính tiện ích này vẫn hoạt động bình thường.

**Acceptance Scenarios**:

1. **Given** người dùng đang mở nhiều ứng dụng có cửa sổ đồng thời (bao gồm ứng dụng đa tiến trình như trình duyệt web và các cửa sổ thư mục File Explorer), **When** người dùng nhấn phím `F2`, **Then** toàn bộ các ứng dụng đang có cửa sổ mở cùng các tiến trình con liên quan bị ép buộc đóng ngay lập tức, các cửa sổ thư mục File Explorer được đóng sạch, còn màn hình Desktop và thanh Taskbar vẫn hoạt động bình thường.
2. **Given** có một ứng dụng đang có nội dung chưa lưu (bình thường sẽ hiện hộp thoại "Save changes?" khi đóng) hoặc đang ở trạng thái không phản hồi (Not Responding), **When** người dùng nhấn phím `F2`, **Then** ứng dụng đó vẫn bị ép buộc chấm dứt ngay lập tức mà không bị chặn lại bởi hộp thoại xác nhận.
3. **Given** tiện ích đang chạy với quyền Quản trị (Administrator) và có một ứng dụng quyền Quản trị đang mở cửa sổ, **When** người dùng nhấn phím `F2`, **Then** ứng dụng quyền Quản trị đó cũng bị ép buộc chấm dứt ngay lập tức.
4. **Given** tiện ích đang chạy ở chế độ dự phòng quyền người dùng thường và có cả ứng dụng quyền thường lẫn ứng dụng quyền Quản trị đang mở cửa sổ, **When** người dùng nhấn phím `F2`, **Then** mọi ứng dụng quyền người dùng thường bị ép đóng ngay lập tức, còn ứng dụng quyền Quản trị không đủ quyền chấm dứt được bỏ qua an toàn mà không báo lỗi hay làm treo tiện ích.
5. **Given** thao tác nhấn `F2` vừa hoàn tất (hoặc không có ứng dụng nào đang mở), **When** người dùng kiểm tra trạng thái hệ thống và nhấn tiếp `F1` hoặc `F2` sau đó, **Then** các tiến trình lõi Windows và các ứng dụng chỉ chạy ngầm ở khay hệ thống vẫn an toàn, và chính tiện ích này vẫn tiếp tục chạy nền phản hồi bình thường với `F1`/`F2`.

---

### Edge Cases

- **Thư mục `Desktop/image` chưa tồn tại hoặc vừa bị xóa**: Hệ thống tự động tạo mới thư mục trước mỗi lần lưu ảnh khi nhấn `F1`.
- **Lỗi ghi tệp khi chụp màn hình (ổ đĩa đầy, thiếu quyền ghi hoặc đường dẫn Desktop bị thay đổi/chuyển hướng sang OneDrive)**: Hệ thống tự xác định đúng thư mục Desktop hiện hành của người dùng; nếu ghi thất bại, ứng dụng xử lý lỗi âm thầm (không hiện popup lỗi làm lộ ứng dụng) và vẫn tiếp tục lắng nghe phím tắt.
- **Hệ thống nhiều màn hình hoặc tỉ lệ phóng đại hiển thị (DPI scaling > 100%)**: Ảnh chụp khi nhấn `F1` phải ghi nhận chính xác hình ảnh thực tế không bị cắt xén hay lệch độ phân giải.
- **Nhấn `F1` hoặc `F2` liên tục / nhấn giữ phím**: Hệ thống xử lý từng lệnh an toàn, tránh lỗi trùng tên tệp khi nhấn `F1` nhanh và tránh xung đột khi lệnh `F2` đang thực thi dở.
- **Chuyển đổi quyền khi khởi chạy (UAC được chấp nhận hoặc bị từ chối)**: Nếu người dùng chấp nhận cấp quyền Quản trị, tiến trình ban đầu phải thoát ngay để chỉ còn duy nhất 1 tiến trình quyền Quản trị chạy nền; nếu người dùng từ chối UAC hoặc máy không có quyền Quản trị, tiến trình hiện tại tự động tiếp tục chạy ngay ở chế độ quyền người dùng thường mà không hỏi lại UAC liên tục và không tạo tiến trình trùng lặp.
- **Ứng dụng mục tiêu chạy quyền Quản trị (Administrator) khi tiện ích đang ở chế độ quyền người dùng thường**: Hệ thống bỏ qua an toàn các ứng dụng vượt quá quyền hạn hiện tại mà không bị treo hay hiện thông báo lỗi, đồng thời tiếp tục ép đóng triệt để tất cả ứng dụng có cửa sổ mở còn lại.
- **Ứng dụng đang thu nhỏ (Minimized) trên thanh Taskbar so với ứng dụng chỉ chạy ngầm ở khay hệ thống (System Tray)**: Ứng dụng đang mở cửa sổ (kể cả khi đang thu nhỏ xuống thanh Taskbar) đều nằm trong phạm vi bị ép đóng khi nhấn `F2`; ứng dụng không có cửa sổ mở và chỉ chạy ngầm ở khay hệ thống (như bộ gõ tiếng Việt, tiện ích nền) không bị đóng nhầm.
- **Cửa sổ File Explorer đang mở khi nhấn `F2`**: Các cửa sổ duyệt thư mục bị đóng nhưng không làm sập hoàn toàn môi trường Desktop và thanh Taskbar của Windows (hoặc nếu cần làm mới thì môi trường Desktop vẫn hoạt động bình thường).
- **Chạy trên máy Windows sạch không cài sẵn môi trường lập trình**: Tệp `.exe` phải chạy được trực tiếp mà không yêu cầu người dùng cài đặt thêm bộ công cụ hay thư viện phụ trợ phức tạp.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Hệ thống MUST được phát triển bằng ngôn ngữ **C hoặc C++** (theo yêu cầu chỉ định trực tiếp của người dùng) và đóng gói thành một tệp thực thi Windows gốc độc lập (`.exe`) có thể khởi chạy trực tiếp trên máy tính Windows mà không cần cài thêm runtime ngoài.
- **FR-002**: Hệ thống MUST chạy hoàn toàn ở chế độ ẩn nền: không tạo cửa sổ hiển thị, không xuất hiện trên thanh tác vụ (Taskbar), không xuất hiện trong danh sách `Alt+Tab`, không hiển thị biểu tượng trong khay hệ thống (System Tray), và không xuất hiện trong danh sách ứng dụng đang mở (Apps); chỉ hiển thị trong danh sách tiến trình của hệ thống (Processes / Details).
- **FR-003**: Hệ thống MUST đảm bảo chỉ có tối đa một phiên tiến trình duy nhất chạy tại một thời điểm cho mỗi phiên đăng nhập người dùng; nếu người dùng chạy lại tệp `.exe` khi tiến trình đã tồn tại, phiên mới phải tự thoát âm thầm.
- **FR-004**: Hệ thống MUST lắng nghe phím tắt toàn cục `F1` và `F2` bất kể người dùng đang tập trung (focus) vào cửa sổ ứng dụng nào hay đang ở màn hình Desktop.
- **FR-005**: Khi người dùng nhấn phím `F1`, hệ thống MUST chụp toàn bộ màn hình hiển thị hiện tại và lưu thành tệp ảnh (định dạng PNG) vào thư mục `image` bên trong thư mục Desktop của người dùng hiện tại (`<Desktop>/image/`), tự động tạo thư mục nếu chưa có và đặt tên tệp duy nhất theo dấu thời gian để không bao giờ ghi đè ảnh cũ.
- **FR-006**: Khi người dùng nhấn phím `F2`, hệ thống MUST ép buộc chấm dứt ngay lập tức tất cả các ứng dụng người dùng đang có cửa sổ mở (bao gồm cửa sổ đang hiển thị, cửa sổ đang thu nhỏ xuống thanh Taskbar, toàn bộ các tiến trình con liên quan của chúng và các cửa sổ thư mục File Explorer), bỏ qua mọi hộp thoại xác nhận lưu và xử lý cả ứng dụng bị treo, trong khi vẫn giữ nguyên màn hình Desktop/Taskbar, không đóng các ứng dụng chỉ chạy ngầm ở khay hệ thống và giữ chính tiện ích này tiếp tục chạy nền để nhận các lệnh `F1`/`F2` tiếp theo.
- **FR-007**: Khi thực hiện lệnh ép đóng bằng phím `F2`, hệ thống MUST bảo vệ tuyệt đối các tiến trình cốt lõi của hệ điều hành Windows và chính tiến trình của tiện ích này để không gây mất ổn định hệ thống, sập máy, đăng xuất phiên người dùng hay tự tắt tiện ích.
- **FR-008**: Hệ thống MUST hỗ trợ cơ chế nâng quyền linh hoạt với dự phòng an toàn: mặc định khi khởi chạy (nếu chưa có quyền Quản trị), ứng dụng MUST yêu cầu nâng lên quyền Quản trị (Administrator) để đủ thẩm quyền ép đóng triệt để cả các ứng dụng chạy quyền Quản trị; nếu không thể cấp quyền Quản trị (người dùng từ chối xác nhận UAC hoặc tài khoản bị hạn chế quyền), ứng dụng MUST tự động tiếp tục chạy ở chế độ quyền người dùng thường (ép đóng toàn bộ ứng dụng quyền người dùng thường và bỏ qua an toàn các ứng dụng quyền Quản trị) mà không lặp lại yêu cầu nâng quyền hay báo lỗi.
- **FR-009**: Hệ thống MUST thực hiện mọi thao tác vận hành (`F1`, `F2`, chạy trùng lặp, xử lý lỗi, chuyển sang chế độ quyền người dùng thường) hoàn toàn im lặng — không hiển thị thông báo nổi (toast/notification), hộp thoại riêng của ứng dụng, cửa sổ dòng lệnh (console) hay phát âm thanh (ngoại trừ hộp thoại xác nhận nâng quyền tiêu chuẩn của hệ điều hành Windows một lần duy nhất lúc khởi chạy khi chưa có quyền Quản trị).

### Key Entities *(include if feature involves data)*

- **Tệp ảnh chụp màn hình (Captured Screenshot)**: Tệp ảnh định dạng PNG lưu tại `<Desktop>/image/`, gồm nội dung hình ảnh toàn màn hình tại thời điểm nhấn `F1` và tên tệp chứa mốc thời gian chi tiết (đến mili-giây hoặc kèm bộ đếm) đảm bảo tính duy nhất.
- **Danh sách tiến trình được bảo vệ (Protected Process List)**: Tập hợp các tiến trình lõi của hệ điều hành Windows và chính tiến trình của tiện ích này luôn được loại trừ khỏi thao tác ép đóng khi nhấn `F2`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Sau khi khởi chạy tệp `.exe`, 100% các khu vực giao diện người dùng (màn hình Desktop, thanh Taskbar, `Alt+Tab`, khay hệ thống System Tray và mục Apps) không hiển thị sự tồn tại của ứng dụng, trong khi tiến trình của ứng dụng hiển thị rõ trong danh sách tiến trình (Details/Processes) trong vòng dưới 1 giây.
- **SC-002**: 100% các lần nhấn phím `F1` trong điều kiện hoạt động bình thường tạo ra tệp ảnh hợp lệ, rõ nét, đúng nội dung màn hình trong thư mục `Desktop/image` trong vòng dưới 1 giây kể từ lúc nhấn phím, không làm mất tiêu điểm cửa sổ hiện hành.
- **SC-003**: Nhấn `F1` liên tiếp 5 lần trong vòng 2 giây tạo ra đủ 5 tệp ảnh riêng biệt trong `Desktop/image` mà không mất hoặc ghi đè bất kỳ tệp nào.
- **SC-004**: Khi có ít nhất 5 ứng dụng người dùng khác nhau đang mở cửa sổ (bao gồm cả ứng dụng bị treo giả lập hoặc có tài liệu chưa lưu, cửa sổ thư mục File Explorer và ứng dụng đa tiến trình), nhấn phím `F2` ép buộc chấm dứt 100% ứng dụng có cửa sổ mở trong phạm vi quyền hiện tại trong vòng dưới 2 giây mà không xuất hiện hộp thoại xác nhận, đồng thời tiện ích vẫn tiếp tục chạy nền và phản hồi ở lần nhấn `F1`/`F2` kế tiếp.
- **SC-005**: Trong cả hai kịch bản khởi chạy (được cấp quyền Quản trị và từ chối cấp quyền Quản trị), 100% trường hợp ứng dụng đều đi vào trạng thái chạy nền ổn định với đúng 1 tiến trình duy nhất mà không hiện thông báo lỗi.
- **SC-006**: Sau khi thực hiện thao tác `F2` 10 lần liên tiếp trong các kịch bản khác nhau, hệ điều hành Windows duy trì 100% tính ổn định (không sập máy, không đăng xuất, thanh Taskbar và màn hình Desktop vẫn phản hồi bình thường, các ứng dụng chỉ chạy ngầm ở khay hệ thống không bị đóng nhầm).

## Assumptions

- **Hệ điều hành mục tiêu**: Máy tính chạy Windows 10 hoặc Windows 11 (phiên bản 64-bit phổ biến).
- **Đường dẫn Desktop**: Thư mục `Desktop/image` được hiểu là thư mục con tên `image` nằm trong thư mục Desktop thực tế của tài khoản Windows đang đăng nhập (hỗ trợ tự động nhận diện kể cả khi Desktop được đồng bộ qua OneDrive).
- **Định dạng và vùng chụp ảnh**: Mặc định lưu định dạng ảnh PNG (không mất chất lượng, phổ biến trên Windows) và chụp toàn bộ vùng màn hình ảo đang hiển thị (bao gồm tất cả màn hình nếu người dùng dùng nhiều màn hình).
- **Cách dừng tiện ích**: Vì ứng dụng ẩn hoàn toàn khỏi giao diện và chỉ hiện trong danh sách tiến trình, người dùng sẽ dừng tiện ích khi cần thông qua danh sách tiến trình trong Task Manager (End Task).
- **Hành vi phím tắt `F1` và `F2`**: Khi ứng dụng đang chạy, phím `F1` và `F2` được đăng ký ở mức toàn hệ thống để thực thi chức năng của tiện ích (không kích hoạt chức năng mặc định như mở cửa sổ Help của ứng dụng khác).
- **Không yêu cầu tự khởi động cùng Windows**: Phiên bản đầu tiên chỉ chạy khi người dùng chủ động mở tệp `.exe`; việc tự khởi động cùng Windows (startup) nằm ngoài phạm vi trừ khi người dùng yêu cầu bổ sung.
