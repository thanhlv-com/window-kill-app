# Feature Specification: Tương thích Toàn diện trên Mọi Phiên bản Windows từ Windows 10 trở lên

**Feature Branch**: `002-win10-plus-compatibility`

**Created**: 2026-12-29

**Status**: Draft

**Input**: User description: "dựa trên spect hiện tại và code đánh giá nó có thệ chạy được trên tất cả các phiên bản winddow từ 10 trở lên không ?"

## Clarifications

### Session 2026-12-29

- Q: Bạn muốn dự án phát hành bộ tệp thực thi `.exe` theo phương án kiến trúc phần cứng nào để bao phủ các máy Windows từ 10 trở lên? → A: Phát hành duy nhất 1 tệp thực thi 32-bit (x86) dùng chung cho tất cả máy Windows 10 và Windows 11 (chạy trực tiếp trên Windows 10 32-bit và chạy qua lớp tương thích trên Windows 10/11 64-bit và ARM).
- Q: Khi người dùng nhấn phím `F2` trên Windows 10/11 đang mở nhiều màn hình ảo (Virtual Desktops), bạn muốn ứng dụng đóng các cửa sổ ở phạm vi nào? → A: Ép đóng toàn bộ ứng dụng người dùng đang mở trên tất cả các màn hình ảo trong phiên đăng nhập hiện tại (vẫn giữ nguyên ứng dụng chỉ chạy ngầm ở System Tray và các tiến trình hệ thống).
- Q: Khi người dùng đăng nhập bằng tài khoản tiêu chuẩn nhưng nhập mật khẩu của một tài khoản Quản trị khác để nâng quyền, nếu việc ghi ảnh `F1` vào thư mục `Desktop/image` của người dùng đang ngồi trước màn hình bị thất bại, hệ thống nên xử lý thế nào? → A: Chỉ lưu vào `Desktop/image` của người dùng đang đăng nhập trên màn hình; nếu không ghi được thì bỏ qua im lặng và tuyệt đối không lưu dự phòng sang hồ sơ của tài khoản Quản trị khác.
- Q: Bạn muốn quy trình đóng gói và phát hành xử lý phần ký số (code signing) cho tệp `.exe` ở mức độ nào để giảm rủi ro bị Windows 11 Smart App Control hoặc SmartScreen chặn? → A: Ký số tùy chọn — quy trình phát hành tự động ký số khi có chứng thư số được cấu hình sẵn; khi không có chứng thư vẫn xuất đầy đủ tệp thực thi `.exe` kèm mã kiểm tra toàn vẹn và ma trận tương thích rõ ràng.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Khởi chạy và vận hành ổn định bằng một tệp duy nhất trên mọi kiến trúc Windows 10 và Windows 11 (Priority: P1)

Người dùng sao chép **duy nhất một tệp thực thi 32-bit (x86)** của tiện ích sang bất kỳ máy tính nào đang chạy Windows 10 hoặc Windows 11 — bao gồm máy tính Windows 10 32-bit, Windows 10 64-bit, Windows 11 64-bit và Windows 10/11 dùng bộ xử lý ARM — kể cả máy cài mới sạch chưa cài thêm công cụ hay thư viện bổ sung. Khi mở tệp thực thi duy nhất này, tiện ích khởi chạy ẩn nền thành công ngay lập tức và thực hiện đầy đủ các chức năng chụp màn hình (`F1`) và ép đóng toàn bộ ứng dụng đang mở (kể cả ứng dụng 64-bit và ARM) bằng phím `F2`.

**Why this priority**: Phiên bản hiện tại chỉ chạy được trên kiến trúc 64-bit phổ thông, khiến người dùng trên Windows 10 32-bit và Windows 10 ARM không thể khởi chạy tệp thực thi. Dùng duy nhất một tệp thực thi 32-bit dùng chung giúp phân phối đơn giản tối đa (không cần chọn đúng bản theo CPU) mà vẫn bao phủ toàn bộ kiến trúc Windows 10 trở lên.

**Independent Test**: Chạy thử cùng một tệp thực thi 32-bit duy nhất trên 4 môi trường sạch (Windows 10 32-bit, Windows 10 64-bit, Windows 11 64-bit và Windows 10/11 ARM), xác nhận ứng dụng khởi chạy ẩn nền không báo lỗi thiếu thành phần hệ thống, chụp ảnh thành công khi nhấn `F1` và ép đóng được cả ứng dụng 32-bit, 64-bit lẫn ARM khi nhấn `F2`.

**Acceptance Scenarios**:

1. **Given** máy tính chạy Windows 10 32-bit sạch (chưa cài thêm gói phần mềm phụ trợ), **When** người dùng chạy tệp thực thi duy nhất, **Then** ứng dụng khởi chạy ẩn nền hoàn toàn trong vòng dưới 1 giây và lắng nghe chính xác cả `F1` và `F2`.
2. **Given** máy tính chạy Windows 10 64-bit hoặc Windows 11 64-bit sạch (bất kỳ bản phát hành nào từ Windows 10 1507 đến Windows 11 mới nhất) và đang mở cả ứng dụng 32-bit lẫn 64-bit, **When** người dùng chạy cùng tệp thực thi duy nhất đó và nhấn `F1`, `F2`, **Then** ứng dụng chạy ẩn nền ổn định qua lớp tương thích 32-bit của Windows, chụp ảnh đúng độ phân giải và ép đóng triệt để cả các ứng dụng 64-bit đang mở.
3. **Given** máy tính chạy Windows 10 ARM hoặc Windows 11 ARM, **When** người dùng chạy cùng tệp thực thi duy nhất đó, **Then** ứng dụng khởi chạy ẩn nền thành công qua lớp tương thích 32-bit tích hợp sẵn của Windows, chụp ảnh đúng tỷ lệ hiển thị khi nhấn `F1` và ép đóng toàn bộ ứng dụng đang mở khi nhấn `F2`.

---

### User Story 2 - Vận hành an toàn và đồng nhất trên mọi bản cập nhật Windows 10 (1507–22H2) và Windows 11 (21H2–24H2+) (Priority: P1)

Người dùng sử dụng tiện ích trên các bản Windows 10 đời đầu, bản dài hạn doanh nghiệp (LTSC), bản cập nhật mới nhất của Windows 10 và các bản cập nhật của Windows 11 (bao gồm hệ thống có giao diện vỏ mới, File Explorer nhiều thẻ, nhiều màn hình với tỷ lệ phóng đại khác nhau và nhiều màn hình ảo). Khi nhấn `F1`, ảnh chụp luôn đúng kích thước thật không bị cắt xén; khi nhấn `F2`, toàn bộ ứng dụng người dùng đang mở đều bị ép đóng sạch trong khi các thành phần hệ thống đặc thù của từng đời Windows 10/11 vẫn hoạt động bình thường.

**Why this priority**: Cấu trúc vỏ hệ điều hành, danh sách tiến trình nền của hệ điều hành và hành vi cửa sổ thay đổi đáng kể giữa Windows 10 đời đầu và các bản Windows 11 mới nhất; nếu không bao phủ đầy đủ các biến thể này, thao tác `F2` có thể gây lỗi giao diện hệ thống hoặc bỏ sót ứng dụng đang mở.

**Independent Test**: Thực hiện chuỗi kiểm thử lặp lại `F1` (với nhiều màn hình và tỷ lệ phóng đại 125%–200%) và `F2` (khi mở đồng thời ứng dụng cổ điển, ứng dụng hiện đại, cửa sổ File Explorer nhiều thẻ và ứng dụng đặt trên màn hình ảo thứ hai) trên cả Windows 10 bản cũ/LTSC và Windows 11 bản mới nhất; kiểm tra không sót ứng dụng và không lỗi giao diện hệ thống.

**Acceptance Scenarios**:

1. **Given** máy tính chạy Windows 10 phiên bản cũ (từ bản phát hành đầu tiên 1507 đến 1909) hoặc bản doanh nghiệp dài hạn (LTSC), **When** người dùng khởi chạy tiện ích, nhấn `F1` trên màn hình có phóng đại hiển thị và nhấn `F2` khi đang mở nhiều ứng dụng, **Then** ảnh chụp được lưu đủ khung hình không bị cắt góc, các ứng dụng đang mở bị đóng sạch và bộ nhập liệu cùng vỏ hệ thống của Windows 10 vẫn ổn định.
2. **Given** máy tính chạy Windows 11 (bao gồm các bản cập nhật mới có File Explorer nhiều thẻ, Widgets và các thành phần vỏ hệ thống mới), **When** người dùng nhấn `F2` lúc đang mở nhiều ứng dụng và cửa sổ File Explorer nhiều thẻ, **Then** mọi ứng dụng người dùng và cửa sổ thư mục đều được đóng sạch trong khi Desktop, thanh tác vụ, menu Start, trung tâm điều khiển nhanh và dịch vụ bảo mật Windows vẫn phản hồi bình thường.
3. **Given** người dùng đang mở ứng dụng trên nhiều màn hình ảo (Virtual Desktops) trong cùng một phiên đăng nhập Windows 10 hoặc Windows 11, **When** người dùng nhấn `F2` từ bất kỳ màn hình ảo nào, **Then** các ứng dụng đang mở trên tất cả màn hình ảo của người dùng đó đều được ép đóng đồng bộ mà không làm ảnh hưởng đến ứng dụng chỉ chạy ngầm ở khay hệ thống.

---

### User Story 3 - Lưu ảnh chụp đúng thư mục Desktop của người đang sử dụng khi nâng quyền qua tài khoản Quản trị khác (Priority: P2)

Người dùng đang đăng nhập Windows 10/11 bằng tài khoản tiêu chuẩn (không có quyền Quản trị sẵn). Khi mở tiện ích và nhập thông tin của một tài khoản Quản trị riêng biệt tại hộp thoại xác nhận nâng quyền của hệ điều hành, tiện ích chạy ở quyền Quản trị để ép đóng được mọi ứng dụng, đồng thời khi nhấn `F1` vẫn lưu tệp ảnh vào đúng thư mục `Desktop/image` của người dùng đang ngồi thao tác (bao gồm cả khi Desktop đó đồng bộ với OneDrive), thay vì lưu nhầm sang thư mục Desktop của tài khoản Quản trị.

**Why this priority**: Trên các máy tính gia đình, trường học hoặc doanh nghiệp chạy Windows 10/11, việc đăng nhập bằng tài khoản tiêu chuẩn và nhập mật khẩu Quản trị khi nâng quyền rất phổ biến; lỗi lưu nhầm sang hồ sơ người dùng khác khiến người dùng tưởng chức năng `F1` bị hỏng.

**Independent Test**: Đăng nhập bằng tài khoản người dùng tiêu chuẩn trên Windows 10/11, mở tiện ích và nhập tài khoản Quản trị khác tại hộp thoại nâng quyền, nhấn `F1` rồi kiểm tra thư mục `Desktop/image` của chính tài khoản tiêu chuẩn đang đăng nhập để xác nhận tệp ảnh xuất hiện đúng vị trí.

**Acceptance Scenarios**:

1. **Given** người dùng đang đăng nhập bằng tài khoản tiêu chuẩn (tài khoản A) và đã nâng quyền tiện ích bằng thông tin đăng nhập của tài khoản Quản trị (tài khoản B), **When** người dùng nhấn `F1`, **Then** tệp ảnh chụp màn hình được lưu vào thư mục `Desktop/image` của tài khoản A đang tương tác trên màn hình.
2. **Given** người dùng đang đăng nhập bằng tài khoản có quyền Quản trị trực tiếp (tự nâng quyền trên cùng tài khoản) hoặc từ chối nâng quyền để chạy ở chế độ dự phòng, **When** người dùng nhấn `F1`, **Then** tệp ảnh chụp màn hình vẫn được lưu vào đúng thư mục `Desktop/image` của tài khoản đang đăng nhập (kể cả khi thư mục Desktop được đồng bộ qua OneDrive).

---

### User Story 4 - Minh bạch phạm vi tương thích và sẵn sàng tin cậy trên các phiên bản Windows 10/11 có kiểm soát ứng dụng nghiêm ngặt (Priority: P3)

Người dùng hoặc quản trị viên triển khai tiện ích trên nhiều biến thể Windows 10/11 khác nhau (Home, Pro, Enterprise, Education, LTSC, S Mode hoặc Windows 11 có bật cơ chế kiểm soát ứng dụng thông minh) có đầy đủ thông tin rõ ràng về phạm vi hỗ trợ của từng phiên bản, và gói phát hành đáp ứng điều kiện tin cậy (ký số phát hành khi phân phối chính thức) để giảm tối đa nguy cơ bị hệ điều hành chặn nhầm khi khởi chạy.

**Why this priority**: Một số biến thể Windows 10/11 áp đặt chính sách bảo mật ở mức hệ điều hành (chặn hoàn toàn ứng dụng ngoài cửa hàng ở S Mode, hoặc chặn ứng dụng chưa ký số khi bật kiểm soát ứng dụng nghiêm ngặt). Xác định rõ ranh giới và chuẩn bị khả năng tin cậy phát hành giúp người dùng tránh bất ngờ khi triển khai thực tế.

**Independent Test**: Đối chiếu bảng ma trận tương thích với kết quả chạy thử nghiệm trên các phiên bản Home/Pro/Enterprise/Education/LTSC, xác minh quy trình ký số tệp phát hành (khi có chứng thư số) và xác nhận tài liệu hướng dẫn nêu rõ các giới hạn cố định của S Mode / chính sách quản trị doanh nghiệp.

**Acceptance Scenarios**:

1. **Given** quản trị viên xem tài liệu tương thích trước khi triển khai, **When** tra cứu theo phiên bản Windows (Home, Pro, Enterprise, Education, LTSC, S Mode, 32-bit, 64-bit, ARM), **Then** xác định ngay được biến thể nào chạy trực tiếp được bằng tệp thực thi duy nhất và biến thể nào bị hệ điều hành giới hạn.
2. **Given** máy tính Windows 11 bật chế độ kiểm soát ứng dụng yêu cầu tệp phát hành có chữ ký số hợp lệ, **When** người dùng triển khai bản phát hành đã được ký số hợp lệ, **Then** hệ điều hành nhận diện được nhà phát hành mà không tự động chặn tệp chỉ vì thiếu chữ ký số.

---

### Edge Cases

- **Windows 10/11 ở chế độ S Mode**: Hệ điều hành chặn mọi ứng dụng không phát hành qua Microsoft Store trước khi tệp được phép khởi chạy; ứng dụng không thể tự vượt qua chính sách này và phạm vi giới hạn phải được công bố rõ.
- **Windows 11 bật Smart App Control (chế độ cưỡng chế) hoặc môi trường doanh nghiệp bật chính sách chặn ứng dụng chưa cấp phép**: Tệp phát hành không có chữ ký số tin cậy sẽ bị hệ điều hành từ chối chạy; cần hỗ trợ quy trình ký số phát hành hoặc hướng dẫn quản trị viên đưa vào danh sách cho phép.
- **Nội dung được bảo vệ bản quyền hoặc chống chụp màn hình (Windows 10 bản 2004 trở lên và Windows 11)**: Một số cửa sổ ứng dụng bật cơ chế chống chụp ở mức hệ điều hành sẽ hiển thị vùng trống/đen trong ảnh chụp `F1`; tiện ích vẫn phải lưu tệp ảnh hợp lệ mà không treo hay báo lỗi.
- **Màn hình bật chế độ dải tương phản động cao (HDR) hoặc cấu hình nhiều màn hình có tỷ lệ phóng đại khác nhau**: Thao tác `F1` vẫn phải chụp đủ toàn bộ không gian màn hình đang hiển thị mà không gây lỗi lưu ảnh.
- **Ứng dụng có đặc quyền nâng cao đang được chọn (focus) khi tiện ích chạy ở chế độ dự phòng quyền thường**: Nếu phím tắt chính bị ứng dụng khác chiếm và tiện ích phải chuyển sang cơ chế dự phòng mức thấp, cơ chế cô lập quyền của Windows 10/11 có thể ngăn phím tắt kích hoạt trong lúc cửa sổ quyền Quản trị đang đứng trước; khi người dùng chuyển về cửa sổ thường hoặc Desktop, `F1`/`F2` phải tiếp tục hoạt động bình thường.
- **Tài khoản người dùng tiêu chuẩn nhập tài khoản Quản trị khác lúc nâng quyền nhưng tài khoản Quản trị không có quyền ghi vào thư mục Desktop đồng bộ đám mây của người dùng**: Hệ thống phải xử lý lỗi ghi im lặng nếu không thể ghi, không làm lộ cửa sổ lỗi và tiếp tục lắng nghe phím tắt.
- **Tương tác từ tiến trình 32-bit sang ứng dụng 64-bit hoặc ARM trên Windows 64-bit/ARM**: Khi chạy dưới lớp tương thích 32-bit trên Windows 64-bit hoặc ARM, tiện ích vẫn phải liệt kê đủ cửa sổ, nhận diện đúng cây tiến trình của các ứng dụng 64-bit/ARM và ép đóng được chúng bằng phím `F2` mà không bị giới hạn hoặc bỏ sót do khác biệt kiến trúc tiến trình.
- **Windows Server (2016/2019/2022/2025) không có giao diện Desktop (Server Core)**: Nằm ngoài phạm vi hỗ trợ do không có môi trường màn hình Desktop người dùng.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Hệ thống MUST hỗ trợ khởi chạy trực tiếp không cần cài đặt thêm thư viện ngoài trên toàn bộ các phiên bản Windows máy tính cá nhân từ Windows 10 bản phát hành đầu tiên (1507) trở lên đến Windows 11 mới nhất thuộc các ấn bản Home, Pro, Enterprise, Education và LTSC/LTSB.
- **FR-002**: Hệ thống MUST phát hành **duy nhất một tệp thực thi 32-bit (x86)** dùng chung cho mọi kiến trúc bộ xử lý trên Windows 10 và Windows 11 (chạy trực tiếp trên Windows 10 32-bit và chạy qua lớp tương thích 32-bit tích hợp sẵn trên Windows 10/11 64-bit và Windows 10/11 ARM), không bị lỗi khởi chạy do khai báo kiến trúc cố định sai lệch và vẫn liệt kê, ép đóng đầy đủ cả các ứng dụng 64-bit lẫn ARM đang mở.
- **FR-003**: Hệ thống MUST duy trì tương thích ngược toàn diện với các phiên bản Windows 10 đời đầu (1507, 1511, 1607) trong khi vẫn khai thác đầy đủ khả năng hiển thị sắc nét theo từng màn hình trên Windows 10 bản mới (1703+) và Windows 11; khi một khả năng hệ thống chỉ có trên bản Windows mới hơn không tồn tại trên máy, tiện ích MUST tự động chuyển sang phương án tương thích thay vì lỗi khởi chạy.
- **FR-004**: Khi thực hiện thao tác ép đóng (`F2`), danh sách bảo vệ tiến trình hệ thống MUST bao phủ đầy đủ các tiến trình lõi, tiến trình vỏ giao diện, bộ nhập liệu và thành phần bảo mật đặc thù của cả Windows 10 (từ 1507 đến 22H2) và Windows 11 (từ 21H2 đến 24H2+), đảm bảo không gây mất thanh tác vụ, hỏng menu Start, hỏng bộ gõ/bàn phím hệ thống hay mất ổn định hệ điều hành.
- **FR-005**: Khi người dùng nhấn `F2` trên Windows 10 hoặc Windows 11 đang sử dụng nhiều màn hình ảo (Virtual Desktops), hệ thống MUST ép đóng đồng bộ các ứng dụng người dùng đang có cửa sổ mở trên tất cả các màn hình ảo thuộc phiên đăng nhập hiện tại (phân biệt rõ cửa sổ thật ở màn hình ảo khác với cửa sổ nền đã bị hệ điều hành tạm ngưng), trong khi vẫn giữ nguyên các ứng dụng chỉ chạy ngầm ở khay hệ thống và các tiến trình hệ thống.
- **FR-006**: Khi người dùng đang đăng nhập bằng tài khoản tiêu chuẩn nhưng nâng quyền tiện ích bằng thông tin đăng nhập của một tài khoản Quản trị khác, thao tác chụp màn hình `F1` MUST xác định và chỉ lưu tệp ảnh vào đúng thư mục `Desktop/image` của phiên người dùng đang tương tác trên màn hình (bao gồm trường hợp Desktop đồng bộ OneDrive); nếu không thể ghi vào thư mục đó, hệ thống MUST bỏ qua im lặng và tuyệt đối không lưu dự phòng sang hồ sơ của tài khoản Quản trị khác.
- **FR-007**: Khi người dùng nhấn `F2` trên Windows 11 có mở cửa sổ File Explorer dạng nhiều thẻ, hệ thống MUST đóng sạch các cửa sổ thư mục mà không làm khởi động lại hay làm sập màn hình Desktop và thanh tác vụ.
- **FR-008**: Hệ thống MUST giữ nguyên toàn bộ các đảm bảo vận hành im lặng, ẩn hoàn toàn khỏi giao diện (chỉ hiện trong danh sách tiến trình), chống chạy trùng lặp và dự phòng quyền người dùng thường trên mọi phiên bản Windows 10 trở lên được hỗ trợ.
- **FR-009**: Quy trình đóng gói và phát hành MUST hỗ trợ ký số **tùy chọn**: tự động ký số tệp thực thi khi có chứng thư số hợp lệ được cấu hình sẵn, và khi chưa có chứng thư số vẫn phát hành thành công tệp thực thi `.exe` kèm mã kiểm tra toàn vẹn (checksum) và bảng ma trận tương thích ghi rõ các phiên bản hỗ trợ trực tiếp cùng các giới hạn cố định từ hệ điều hành (Windows S Mode, chính sách chặn ứng dụng chưa ký số trong doanh nghiệp hoặc Smart App Control ở chế độ cưỡng chế).

### Key Entities *(include if feature involves data)*

- **Ma trận Tương thích Phiên bản Windows (Windows Compatibility Matrix)**: Tập hợp các tổ hợp phiên bản Windows (10/11, bản cập nhật, ấn bản, kiến trúc bộ xử lý) gắn với trạng thái hỗ trợ của tệp thực thi 32-bit duy nhất (chạy trực tiếp, chạy qua lớp tương thích 32-bit, hoặc bị hệ điều hành giới hạn) và bộ tiêu chí kiểm chứng tương ứng.
- **Hồ sơ Bảo vệ Hệ thống Theo Đời Windows (OS-Aware Protected Process Profile)**: Danh mục hợp nhất các tiến trình lõi và thành phần vỏ hệ thống cần bảo vệ trên toàn dải Windows 10 (1507–22H2) và Windows 11 (21H2–24H2+).
- **Thư mục Lưu Ảnh Phiên Tương Tác (Interactive Session Capture Destination)**: Đường dẫn thư mục `Desktop/image` thuộc đúng tài khoản người dùng đang thao tác trên phiên màn hình hiện tại, độc lập với tài khoản Quản trị dùng để cấp quyền.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% các kịch bản cốt lõi (chạy ẩn nền, chống chạy trùng lặp, chụp màn hình `F1`, ép đóng `F2` với cả ứng dụng 32-bit và 64-bit/ARM, nâng quyền và dự phòng quyền thường) đạt yêu cầu bằng **cùng một tệp thực thi duy nhất** trên cả 4 nhóm môi trường mục tiêu: Windows 10 32-bit, Windows 10 64-bit (gồm bản cũ/LTSC và 22H2), Windows 11 64-bit (21H2–24H2+) và Windows 10/11 ARM.
- **SC-002**: 100% các máy Windows 10/11 sạch (chưa cài đặt thêm công cụ hay gói thư viện bổ sung) khởi chạy tệp thực thi thành công ngay lần đầu trong vòng dưới 1 giây mà không xuất hiện lỗi thiếu thành phần hệ thống.
- **SC-003**: Sau 10 lần thực hiện liên tiếp thao tác `F2` trên cả Windows 10 và Windows 11 (bao gồm tình huống mở cửa sổ File Explorer nhiều thẻ và ứng dụng trên nhiều màn hình ảo), 100% ứng dụng người dùng đang mở trong phạm vi quyền hiện tại bị đóng sạch trong vòng dưới 2 giây và 0% trường hợp xảy ra lỗi sập Desktop, mất thanh tác vụ hay treo hệ thống.
- **SC-004**: 100% các lần nhấn `F1` trong kịch bản tài khoản tiêu chuẩn nâng quyền bằng tài khoản Quản trị khác lưu tệp ảnh PNG hợp lệ vào đúng thư mục `Desktop/image` của người dùng đang đăng nhập trên màn hình trong vòng dưới 1 giây.
- **SC-005**: 100% các biến thể Windows 10 trở lên (kể cả các biến thể bị hệ điều hành giới hạn như S Mode hoặc chính sách kiểm soát ứng dụng cưỡng chế) được phân loại rõ ràng trong ma trận tương thích trước khi phát hành, không còn sự mơ hồ về khả năng chạy thực tế.

## Assumptions

- **Định nghĩa "tất cả các phiên bản Windows từ 10 trở lên"**: Bao gồm toàn bộ các phiên bản Windows máy tính cá nhân dành cho người dùng cuối và doanh nghiệp có giao diện Desktop từ Windows 10 bản đầu tiên (1507) đến Windows 11 các bản cập nhật hiện hành (Home, Pro, Enterprise, Education, LTSC/LTSB) trên kiến trúc 32-bit (x86), 64-bit (x64) và ARM.
- **Phạm vi loại trừ do chính sách cố định của hệ điều hành**: Windows 10/11 **S Mode** (chỉ cho phép ứng dụng phát hành qua Microsoft Store), Windows IoT Core và Windows Server không có giao diện Desktop (Server Core) không thể chạy tiện ích độc lập dạng tệp thực thi thông thường theo thiết kế bảo mật/kiến trúc của Microsoft.
- **Chứng thư ký số phát hành**: Việc ký số thực tế yêu cầu tổ chức hoặc cá nhân phát hành cung cấp chứng thư ký số hợp lệ; khi không có chứng thư, hệ thống vẫn tạo ra tệp thực thi hoạt động bình thường trên các máy không áp đặt chính sách chặn tệp chưa ký số.
- **Bảo toàn toàn bộ yêu cầu hiện có**: Đặc tả này kế thừa và mở rộng toàn bộ yêu cầu chức năng cốt lõi từ đặc tả `001-stealth-hotkey-utility` mà không làm thay đổi cách người dùng tương tác với phím `F1` và `F2`.
