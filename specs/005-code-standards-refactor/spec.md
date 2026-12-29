# Feature Specification: Tái cấu trúc Toàn diện Mã nguồn theo Bộ Chuẩn Chất lượng (Code Standards)

**Feature Branch**: `005-code-standards-refactor`

**Created**: 2026-12-29

**Status**: Draft

**Input**: User description: "dùng skill code-standards để refactor lại"

## Clarifications

### Session 2026-12-29

- Q1: Phạm vi tệp mục tiêu (`Target Files`) áp dụng tái cấu trúc là gì khi kho mã hiện không có thay đổi chưa commit? → A: Toàn bộ mã nguồn ứng dụng và toàn bộ bộ kiểm thử tự động của dự án (tự động loại trừ thư mục biên dịch, tệp sinh tự động, bộ nhớ đệm, tài liệu đặc tả/kế hoạch và dữ liệu quản lý phiên bản).
- Q2: Phạm vi bộ quy tắc `code-standards` và mức độ áp dụng Giai đoạn 10 (Cấu trúc thư mục & Mô-đun) được thực thi ở chế độ nào? → A: Áp dụng trọn vẹn toàn bộ 11 giai đoạn (`Full 11 Stages`), trong đó Giai đoạn 10 tôn trọng tuyệt đối ranh giới cấu trúc cấp cao theo Hiến pháp dự án, kiểm soát mật độ/phụ thuộc một chiều, bổ sung tài liệu ranh giới mô-đun gọn nhẹ và xuất Báo cáo Thẩm định Chất lượng đầy đủ.
- Q3: Ngưỡng độ dài tệp bắt buộc phải chia tách nên là 250 dòng hay 300 dòng cho mỗi tệp? → A: Áp dụng mục tiêu nghiêm ngặt tối đa 250 dòng cho mỗi tệp nguồn và tệp kiểm thử (tách mọi tệp vượt 250 dòng, kể cả các tệp 280–290 dòng hiện tại); chỉ cho phép từ 251 đến tối đa 300 dòng đối với ngoại lệ dữ liệu thuần túy được giải trình tường minh trong báo cáo thẩm định.
- Q4: Mức độ xử lý các vi phạm mức Cảnh báo (Warning) để đạt nghiệm thu là gì? → A: Nghiêm ngặt **0 Blocker và 0 Warning** trên toàn bộ các quy tắc áp dụng trong phạm vi mục tiêu (không để sót vi phạm Warning nào ngoài các trường hợp được miễn trừ sẵn bởi chính định nghĩa quy tắc hoặc quy tắc không áp dụng `N/A`).
- Q5: Các tài liệu quản trị mô-đun (Giai đoạn 10) và Báo cáo Thẩm định Chất lượng nào cần được lưu trực tiếp vào kho mã? → A: Lưu đầy đủ cả 3: tài liệu ranh giới `README.md` gọn nhẹ cho từng nhóm mô-đun cấp 1, tệp khai báo quyền sở hữu `CODEOWNERS` và tệp Báo cáo Thẩm định Chất lượng (Audit Report) lưu trong thư mục đặc tả của đợt này.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Bảo toàn 100% hành vi người dùng cuối và hợp đồng vận hành ẩn (Priority: P1)

Trong và sau quá trình tái cấu trúc toàn bộ mã nguồn theo bộ chuẩn chất lượng `code-standards`, người dùng cuối vận hành tiện ích ở chế độ nền im lặng vẫn nhận được đúng 100% trải nghiệm và hành vi hiện có: khởi chạy ẩn hoàn toàn không cửa sổ hay hộp thoại, chụp màn hình bằng `F1` lưu đúng vào thư mục ảnh trên Desktop của người dùng tương tác, ép đóng ứng dụng mở cửa sổ bằng `F2` (giữ nguyên ứng dụng ẩn ở System Tray), ép đóng mở rộng gồm cả System Tray và ứng dụng ẩn bằng `F11` (bảo vệ tuyệt đối hệ điều hành và phần mềm đóng băng), cùng tệp hướng dẫn song ngữ `readme.txt` tự sinh chính xác khi khởi chạy.

**Why this priority**: Tái cấu trúc mã nguồn tuyệt đối không được gây hồi quy chức năng, mất an toàn hệ điều hành hay phá vỡ hợp đồng chạy nền im lặng vốn là giá trị cốt lõi của sản phẩm.

**Independent Test**: Chạy toàn bộ bộ kiểm thử tự động hiện có và kiểm chứng đối chiếu từng luồng nghiệp vụ chính (`F1`, `F2`, `F11`, chạy nền im lặng, đơn thể, nâng quyền/dự phòng quyền thường, tự tạo `readme.txt` song ngữ) trước và sau khi tái cấu trúc để xác nhận 100% hành vi và hiệu năng không đổi.

**Acceptance Scenarios**:

1. **Given** tiện ích đã được tái cấu trúc và đóng gói lại thành một tệp thực thi độc lập duy nhất, **When** người dùng khởi chạy tiện ích trên Windows 10 hoặc Windows 11, **Then** tiện ích chạy ẩn hoàn toàn (không cửa sổ, không nút Taskbar, không biểu tượng khay hệ thống, không thông báo lỗi), thực thi cơ chế đơn thể và ghi tệp `readme.txt` song ngữ đúng định dạng trong dưới 50 mili-giây.
2. **Given** tiện ích đang chạy nền và người dùng nhấn lần lượt `F1`, `F2`, `F11`, **When** hệ thống xử lý từng phím tắt, **Then** `F1` chụp và lưu ảnh đầy đủ vào Desktop của người dùng tương tác trong dưới 1 giây, `F2` chỉ đóng ứng dụng mở cửa sổ và giữ nguyên System Tray, còn `F11` đóng cả System Tray và ứng dụng ẩn nhưng bảo vệ nguyên vẹn 100% thành phần lõi Windows và phần mềm đóng băng trong dưới 2 giây.
3. **Given** tiện ích gặp điều kiện lỗi hoặc thiếu quyền trong quá trình vận hành (từ chối nâng quyền, thư mục chỉ đọc, tiến trình được bảo vệ), **When** thao tác diễn ra, **Then** mọi nhánh lỗi đều xử lý an toàn và im lặng hoàn toàn, không hiển thị hộp thoại hay làm treo tiện ích.

---

### User Story 2 - Chuẩn hóa kích thước tệp, kiến trúc mô-đun, định danh và thiết kế hàm (Priority: P1)

Người bảo trì dự án cần mã nguồn gọn gàng, dễ đọc, dễ mở rộng và nhất quán trên toàn bộ phạm vi mục tiêu theo các chuẩn mực của `code-standards`: không còn tệp cồng kềnh vượt ngưỡng 250–300 dòng, mỗi mô-đun và hàm đảm nhiệm một trách nhiệm rõ ràng, loại bỏ lặp lại logic, không tạo trừu tượng thừa, loại bỏ chuỗi cố định rải rác bằng hằng số hoặc tập giá trị định danh, và sử dụng tên gọi phản ánh chính xác ý nghĩa nghiệp vụ.

**Why this priority**: Đây là phần cốt lõi trực tiếp nâng cao khả năng bảo trì, giảm rủi ro sai sót khi phát triển tính năng mới và đáp ứng nguyên tắc đơn giản, mô-đun hóa của Hiến pháp dự án.

**Independent Test**: Chạy công cụ kiểm tra độ dài tệp và rà soát đối chiếu từng tệp trong phạm vi mục tiêu theo danh mục quy tắc kích thước tệp, nguyên lý cốt lõi, đặt tên/hằng số và thiết kế hàm; xác nhận 100% tệp đạt tối đa 250 dòng (trần tuyệt đối 300 dòng chỉ cho ngoại lệ dữ liệu thuần túy có giải trình) và 0 lỗi mức Chặn, 0 lỗi mức Cảnh báo ở các nhóm này.

**Acceptance Scenarios**:

1. **Given** một tệp trong phạm vi mục tiêu đang vượt ngưỡng độ dài 250 dòng hoặc ôm đồm nhiều trách nhiệm, **When** thực hiện tái cấu trúc theo thứ tự từ thành phần cơ sở lên thành phần điều phối (hằng số/kiểu dữ liệu → logic nghiệp vụ → điều phối tích hợp), **Then** các tệp sau khi tách đều ngắn gọn tối đa 250 dòng (chỉ cho phép 251–300 dòng cho ngoại lệ dữ liệu thuần túy có giải trình), giữ nguyên ngữ nghĩa, không nén dòng giả tạo và không làm phát sinh phụ thuộc vòng lặp.
2. **Given** mã nguồn có chuỗi cố định, giá trị lặp lại hoặc hàm dài nhiều tầng/nhiều tham số, **When** áp dụng chuẩn định danh và thiết kế hàm, **Then** chuỗi cố định được chuyển thành hằng số hoặc tập giá trị định danh tập trung, hàm dài được tách thành các hàm đơn trách nhiệm ngắn gọn (không quá 50 dòng, ưu tiên dưới 30 dòng), danh sách tham số từ 4 trở lên được gom nhóm hợp lý và ưu tiên hàm thuần khiết không gây tác dụng phụ ngoài ý muốn.

---

### User Story 3 - Củng cố xử lý lỗi, định dạng phẳng, vệ sinh mã nguồn, bảo mật và hiệu năng (Priority: P2)

Người bảo trì và người thẩm định cần toàn bộ mã nguồn trong phạm vi mục tiêu đạt chuẩn vệ sinh và độ tin cậy cao: kiểm tra điều kiện lỗi sớm ngay đầu hàm, không nuốt lỗi tùy tiện trong khi vẫn giữ im lặng tuyệt đối với người dùng cuối, cấu trúc điều kiện phẳng tối đa 2–3 tầng, định dạng đồng nhất (nhịp dòng trống, dấu ngoặc khối đầy đủ, chiều rộng dòng tối đa 120 ký tự, không nối chuỗi quá 2 cấp), sạch mã chết, quản lý giải phóng tài nguyên an toàn tuyệt đối và không có nút cổ chai hiệu năng.

**Why this priority**: Loại trừ các rủi ro tiềm ẩn về rò rỉ tài nguyên, lỗi âm thầm khó truy vết, mã thừa gây nhiễu khi kiểm duyệt an toàn hệ điều hành và giữ vững ngân sách hiệu năng của sản phẩm.

**Independent Test**: Rà soát độc lập các giai đoạn Xử lý lỗi, Định dạng, Chú thích & Vệ sinh, Bảo mật/Tài nguyên và Hiệu năng trên tập tệp mục tiêu; xác nhận 0 lỗi mức Chặn và 0 lỗi mức Cảnh báo về rò rỉ tài nguyên, đầu vào chưa kiểm tra, mã chết, định dạng hoặc cấu trúc lồng sâu quá ngưỡng.

**Acceptance Scenarios**:

1. **Given** một hàm có điều kiện đầu vào hoặc nhánh lỗi cần kiểm tra, **When** tái cấu trúc theo chuẩn xử lý lỗi và làm phẳng cấu trúc, **Then** hàm sử dụng kiểm tra sớm ngay đầu hàm, độ lồng khối không vượt quá 2–3 tầng, mọi lỗi được xử lý tường minh theo trạng thái an toàn và vẫn đảm bảo im lặng tuyệt đối không hiện thông báo tới người dùng.
2. **Given** một đoạn mã sử dụng tài nguyên hệ thống (tệp tin, tay cầm hệ điều hành, tài nguyên đồ họa, bộ nhớ) hoặc có mã không dùng đến, **When** hoàn tất tái cấu trúc vệ sinh và tài nguyên, **Then** 100% tài nguyên được đảm bảo giải phóng tự động trên mọi đường thoát, 100% mã chết/chú thích thừa bị loại bỏ, và các chú thích giữ lại chỉ giải thích lý do nghiệp vụ hoặc ràng buộc hệ thống.

---

### User Story 4 - Nghiệm thu tự động và xuất Báo cáo Thẩm định Chất lượng chuẩn hóa (Priority: P2)

Người quản lý kỹ thuật cần một cổng nghiệm thu minh bạch sau khi tái cấu trúc hoàn tất, bao gồm kết quả kiểm tra tự động (độ dài tệp, cấu trúc thư mục, kiểm tra tĩnh không cảnh báo, 100% bộ kiểm thử tự động đạt) và Báo cáo Thẩm định Chất lượng (Audit Report) liệt kê rõ phạm vi áp dụng, trạng thái từng giai đoạn và phán quyết phê duyệt cuối cùng.

**Why this priority**: Đảm bảo đợt tái cấu trúc có bằng chứng định lượng, kiểm chứng lặp lại được và đáp ứng đầy đủ cổng chất lượng trước khi tích hợp.

**Independent Test**: Chạy trọn bộ lệnh kiểm chứng tự động (kiểm tra kích thước tệp, cấu trúc thư mục, biên dịch nghiêm ngặt không cảnh báo và toàn bộ bộ kiểm thử tự động) và đối chiếu tệp Báo cáo Thẩm định được lưu trong thư mục đặc tả để xác nhận trạng thái `APPROVE` với 0 lỗi Blocker và 0 lỗi Warning.

**Acceptance Scenarios**:

1. **Given** toàn bộ chỉnh sửa tái cấu trúc đã hoàn thành trên phạm vi mục tiêu, **When** chạy cổng nghiệm thu tự động, **Then** mọi kiểm tra tự động về độ dài tệp, cấu trúc thư mục, phân tích tĩnh và kiểm thử tự động đều đạt 100% với 0 cảnh báo và 0 lỗi thất bại.
2. **Given** cổng nghiệm thu tự động đã hoàn tất, **When** xuất Báo cáo Thẩm định Chất lượng, **Then** báo cáo thể hiện rõ phạm vi tệp mục tiêu, chế độ quy tắc đã chọn, bảng trạng thái đầy đủ 11 giai đoạn (kể cả giai đoạn bỏ qua có chủ đích nếu có), danh sách vi phạm đã khắc phục và phán quyết `APPROVE`.

---

### Edge Cases

- **Phạm vi toàn dự án trên kho mã sạch**: Do kho mã không có thay đổi chưa lưu, đợt tái cấu trúc quét đồng bộ toàn bộ mã nguồn ứng dụng và bộ kiểm thử tự động theo trình tự từng nhóm trách nhiệm để tránh xung đột sửa đổi chéo giữa các mô-đun.
- **Cân bằng giữa quy tắc tổ chức thư mục tổng quát (Stage 10) và Hiến pháp dự án**: Hiến pháp dự án quy định cố định ranh giới giữa lõi nghiệp vụ độc lập nền tảng, lớp tích hợp hệ điều hành và bộ kiểm thử tự động; quá trình áp dụng chuẩn thư mục không được phá vỡ ranh giới kiến trúc này hoặc phát sinh sự phức tạp dư thừa trái nguyên tắc đơn giản.
- **Tệp dữ liệu tĩnh dài hoặc tệp kiểm thử lớn vượt 300 dòng**: Khi chia tách tệp kiểm thử nhiều kịch bản hoặc tệp chứa danh sách bảo vệ / văn bản song ngữ `readme.txt`, cần phân nhóm theo đơn vị hành vi/chủ đề rõ ràng, tuyệt đối không gom nhiều câu lệnh lên một dòng để lách ngưỡng đếm dòng và tuyệt đối không làm sai lệch mã hóa UTF-8 (có BOM) hay chuẩn xuống dòng CRLF của tệp `readme.txt`.
- **Giao điểm giữa quy tắc "không nuốt lỗi" và hợp đồng "thất bại im lặng tuyệt đối"**: Tiện ích cấm hoàn toàn việc hiện hộp thoại, thông báo nổi hay in lỗi ra màn hình lệnh. Vì vậy việc "không nuốt lỗi" được đáp ứng bằng cách trả về trạng thái/kết quả rõ ràng ở tầng xử lý, áp dụng đường dự phòng an toàn và ghi chú thích rõ lý do tại các điểm bắt buộc bỏ qua im lặng ở biên ứng dụng.
- **Tách chuỗi cố định thành hằng số nhưng cấm tệp cấu hình ngoài**: Mọi tên tiến trình bảo vệ, tên phần mềm đóng băng, tiền tố tên ảnh chụp, tên khóa định danh đơn thể và nội dung `readme.txt` phải được tổ chức thành hằng số/tập giá trị tích hợp sẵn trong ứng dụng, tuyệt đối không tách ra tệp cấu hình bên ngoài làm vi phạm hợp đồng một tệp thực thi độc lập.
- **Các quy tắc hiệu năng thuộc miền không tồn tại trong dự án**: Các quy tắc dành riêng cho cơ sở dữ liệu, gọi mạng HTTP hay kết xuất giao diện web/di động cần được đánh dấu không áp dụng (N/A) minh bạch thay vì tạo tầng trừu tượng giả.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Hệ thống tái cấu trúc MUST áp dụng trên phạm vi toàn bộ mã nguồn ứng dụng và toàn bộ bộ kiểm thử tự động của dự án, đồng thời tự động loại trừ toàn bộ thư mục biên dịch, tệp sinh tự động, bộ nhớ đệm, tài liệu đặc tả/kế hoạch và dữ liệu quản lý phiên bản.
- **FR-002**: Hệ thống tái cấu trúc MUST thực thi trọn vẹn cả 11 giai đoạn của bộ chuẩn `code-standards` (`Full 11 Stages`), trong đó Giai đoạn 10 (Cấu trúc thư mục & Mô-đun) MUST tôn trọng tuyệt đối ranh giới cấu trúc cấp cao đã quy định trong Hiến pháp dự án, đồng thời kiểm soát mật độ tệp, giữ quan hệ phụ thuộc một chiều, bổ sung tài liệu ranh giới `README.md` gọn nhẹ cho từng nhóm mô-đun cấp 1 và tệp khai báo quyền sở hữu `CODEOWNERS`; các quy tắc thuộc miền không tồn tại trong sản phẩm MUST được ghi nhận minh bạch là không áp dụng (`N/A`).
- **FR-003**: Mọi tệp trong phạm vi mục tiêu MUST đạt ngưỡng mục tiêu nghiêm ngặt tối đa 250 dòng mỗi tệp (tách toàn bộ các tệp đang vượt 250 dòng, kể cả nhóm 280–290 dòng); chỉ cho phép ngoại lệ trong khoảng 251–300 dòng đối với đơn vị dữ liệu thuần túy khi có giải trình tường minh trong Báo cáo Thẩm định, và tuyệt đối không tệp nào được vượt quá 300 dòng. Việc tách tệp vượt ngưỡng MUST tuân theo chiến lược từ thành phần cơ sở lên thành phần điều phối (hằng số/kiểu dữ liệu → logic xử lý → điều phối tích hợp) và MUST NOT dùng thủ thuật nén dòng giả tạo hay xóa chú thích giải thích lý do nghiệp vụ.
- **FR-004**: Quá trình tái cấu trúc MUST áp dụng các nguyên lý kiến trúc cốt lõi: loại bỏ lặp lại logic (DRY), ưu tiên giải pháp đơn giản và trực diện (KISS), không viết mã suy đoán ngoài yêu cầu thực tế (YAGNI), để lại mã sạch hơn trạng thái ban đầu (Boy Scout Rule), ưu tiên tái sử dụng công cụ chuẩn có sẵn thay vì tự xây lại và luôn đặt tính đúng đắn 100% của logic nghiệp vụ lên hàng đầu.
- **FR-005**: Toàn bộ định danh trong phạm vi mục tiêu MUST thể hiện rõ ý nghĩa nghiệp vụ, thống nhất quy ước viết hoa/thường theo chuẩn dự án, tránh từ viết tắt tùy tiện và MUST trích xuất các chuỗi cố định/giá trị lặp lại thành hằng số có tên rõ ràng hoặc tập giá trị liệt kê tích hợp sẵn (không tạo tệp cấu hình bên ngoài).
- **FR-006**: Mỗi hàm trong phạm vi mục tiêu MUST đảm nhiệm đúng một trách nhiệm ở cùng một mức trừu tượng, giữ kích thước không vượt quá 50 dòng (ưu tiên dưới 30 dòng), giới hạn tối đa 3 tham số đầu vào (gom nhóm thành cấu trúc dữ liệu khi có từ 4 tham số trở lên) và ưu tiên thiết kế hàm thuần khiết không gây tác dụng phụ hoặc biến đổi dữ liệu đầu vào ngoài ý muốn.
- **FR-007**: Mọi nhánh kiểm tra và xử lý lỗi trong phạm vi mục tiêu MUST báo lỗi/thoát sớm ngay đầu hàm bằng điều kiện bảo vệ (Guard Clause), xử lý tường minh từng trạng thái lỗi hoặc nhánh dự phòng mà không để ngoại lệ chưa xử lý thoát ra ngoài, đồng thời MUST giữ vững hợp đồng vận hành ẩn và thất bại im lặng tuyệt đối (không hộp thoại, không giao diện, không đầu ra màn hình lệnh).
- **FR-008**: Toàn bộ mã nguồn trong phạm vi mục tiêu MUST đạt định dạng phẳng và nhất quán: độ lồng điều kiện/vòng lặp tối đa 2–3 tầng, thụt lề đồng nhất không trộn khoảng trắng và ký tự tab, có đúng 1 dòng trống phân tách giữa các khối logic khác ý nghĩa (không có 2 dòng trống liên tiếp hay khoảng trắng thừa cuối dòng), dùng đầy đủ dấu ngoặc khối nhiều dòng cho mọi câu lệnh điều kiện/vòng lặp, mỗi dòng tối đa 120 ký tự (ngoại trừ chuỗi dài không thể ngắt) và không gọi nối chuỗi quá 2 cấp liên tiếp.
- **FR-009**: Quá trình tái cấu trúc MUST loại bỏ 100% mã chết (biến, hàm, khai báo nạp vào không sử dụng và các đoạn mã bị chú thích bỏ lại), làm cho mã tự giải thích và chỉ duy trì chú thích mô tả lý do (ràng buộc hệ điều hành, biên an toàn, lý do dự phòng) thay vì diễn giải lại cú pháp.
- **FR-010**: Toàn bộ tài nguyên hệ thống MUST được giải phóng chắc chắn trên mọi nhánh thực thi; không chứa thông tin bí mật cố định trong mã nguồn; mọi dữ liệu đầu vào từ bên ngoài (tham số khởi chạy, đường dẫn thư mục, danh sách tiến trình/cửa sổ) MUST được xác thực trước khi xử lý; các thao tác tra cứu và xử lý lặp MUST tránh độ phức tạp bậc hai không cần thiết và tránh cấp phát tài nguyên lặp lại trong vòng lặp.
- **FR-011**: Cấu trúc mô-đun và quan hệ phụ thuộc MUST bảo toàn ranh giới nghiêm ngặt giữa lõi nghiệp vụ độc lập nền tảng và lớp tích hợp hệ điều hành theo Hiến pháp dự án, đảm bảo đồ thị phụ thuộc một chiều không vòng lặp, giữ mật độ mục trực tiếp mỗi thư mục ở mức gọn gàng, không chứa thư mục rác, và bổ sung tài liệu ranh giới `README.md` cho từng nhóm mô-đun cấp 1 cùng tệp khai báo quyền sở hữu `CODEOWNERS`.
- **FR-012**: Sau tái cấu trúc, toàn bộ hành vi người dùng hiện hữu MUST được bảo toàn nguyên vẹn 100% — bao gồm chế độ chạy ẩn đơn thể có nâng quyền và dự phòng im lặng, phím tắt `F1` (chụp toàn màn hình đa màn hình lưu đúng Desktop người dùng tương tác, không trùng tên khi nhấn nhanh), `F2` (đóng ứng dụng mở cửa sổ và giữ lại System Tray), `F11` (đóng cả System Tray và ứng dụng ẩn nhưng bảo vệ tuyệt đối lõi Windows cùng phần mềm đóng băng), tự sinh `readme.txt` song ngữ (Tiếng Việt trước, Tiếng Anh sau), hỗ trợ Windows 10 (1507+) đến Windows 11 (24H2+) trên một tệp thực thi độc lập duy nhất không phụ thuộc thư viện ngoài; mọi giới hạn hệ điều hành mới phát hiện (nếu có) MUST được cập nhật vào `COMPATIBILITY.md`.
- **FR-013**: Khi hoàn tất tái cấu trúc, hệ thống MUST vượt qua cổng nghiệm thu tự động (kiểm tra độ dài tệp, kiểm tra cấu trúc thư mục, phân tích tĩnh/biên dịch nghiêm ngặt không cảnh báo và 100% bộ kiểm thử tự động đạt) với **0 lỗi mức Chặn (Blocker) và 0 lỗi mức Cảnh báo (Warning)** trên toàn bộ các quy tắc áp dụng, đồng thời lưu tệp Báo cáo Thẩm định Chất lượng (Audit Report) chuẩn hóa vào thư mục đặc tả của đợt này để phản ánh đầy đủ kết quả các giai đoạn cùng phán quyết phê duyệt.

### Key Entities *(include if feature involves data)*

- **Phạm vi Tái cấu trúc (Refactor Target Scope)**: Tập hợp bất biến các tệp mục tiêu và bộ quy tắc được chọn cho phiên tái cấu trúc, làm căn cứ nhất quán cho việc sửa đổi, kiểm chứng và lập báo cáo.
- **Hạng mục Vi phạm Chuẩn (Standards Violation Finding)**: Một điểm chưa đạt chuẩn gắn với mã quy tắc (trong danh mục 11 giai đoạn), vị trí tệp, mức độ nghiêm trọng (Chặn / Cảnh báo / Gợi ý) và trạng thái khắc phục.
- **Báo cáo Thẩm định Chất lượng (Quality Audit Report)**: Bản tổng kết nghiệm thu ghi nhận phạm vi tệp, chế độ quy tắc, trạng thái từng giai đoạn (đạt / đã khắc phục / bỏ qua / không áp dụng), kết quả kiểm chứng tự động và kết luận cuối cùng (`APPROVE` hoặc `REQUEST CHANGES`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% tệp nằm trong phạm vi mục tiêu có độ dài tối đa 250 dòng (trần tuyệt đối 300 dòng chỉ áp dụng cho ngoại lệ dữ liệu thuần túy đã giải trình trong Báo cáo Thẩm định; 0 tệp vượt 300 dòng) mà không sử dụng kỹ thuật nén dòng giả tạo.
- **SC-002**: 0 lỗi mức Chặn (Blocker) và 0 lỗi mức Cảnh báo (Warning) còn tồn đọng trong Báo cáo Thẩm định Chất lượng cuối cùng đối với toàn bộ các giai đoạn và quy tắc áp dụng.
- **SC-003**: 100% các kịch bản kiểm thử tự động vượt qua thành công và quá trình xây dựng/kiểm tra tĩnh hoàn tất với 0 cảnh báo.
- **SC-004**: 100% luồng chức năng cốt lõi của người dùng (`F1`, `F2`, `F11`, bảo vệ lõi Windows và phần mềm đóng băng, chạy nền hoàn toàn im lặng, tự tạo `readme.txt` song ngữ đúng nội dung và định dạng) được giữ nguyên không phát sinh hồi quy.
- **SC-005**: Duy trì 100% ngân sách hiệu năng và yêu cầu phát hành của sản phẩm: khởi chạy nền dưới 1 giây, ghi tệp `readme.txt` dưới 50 mili-giây, chụp `F1` dưới 1 giây (đáp ứng 5+ lần chụp trong 2 giây không trùng tên), thao tác `F2`/`F11` dưới 2 giây, mức tiêu thụ CPU lúc chờ gần bằng 0 và đóng gói duy nhất một tệp thực thi độc lập không phát sinh phụ thuộc ngoài.

## Assumptions

- Đợt thực hiện này là tái cấu trúc bảo toàn hành vi (behavior-preserving refactoring), không bổ sung phím tắt mới, không thay đổi trải nghiệm người dùng cuối và không thay đổi nội dung hay bố cục của tệp hướng dẫn song ngữ `readme.txt`.
- Các nguyên tắc bất khả xâm phạm trong Hiến pháp dự án (chạy nền ẩn hoàn toàn im lặng, tách biệt lõi độc lập nền tảng với lớp tích hợp hệ điều hành, đóng gói một tệp thực thi độc lập không tệp cấu hình ngoài, bảo vệ hệ điều hành và phần mềm đóng băng) luôn được ưu tiên hàng đầu khi điều chỉnh áp dụng bộ quy tắc `code-standards`.
- Các quy tắc trong `code-standards` thuộc những miền không tồn tại trong sản phẩm (như truy vấn cơ sở dữ liệu, gọi dịch vụ mạng HTTP hoặc kết xuất giao diện người dùng đồ họa tương tác) được đánh giá là không áp dụng (N/A) trong báo cáo thẩm định thay vì bổ sung cấu trúc dư thừa.
- Các tài liệu đặc tả/kế hoạch và tệp cấu hình quy trình nằm ngoài phạm vi tái cấu trúc mã nguồn sản phẩm.
