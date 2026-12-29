# Feature Specification: Phím tắt F11 Ép đóng Toàn bộ Ứng dụng bao gồm Khay Hệ thống (System Tray) và Bảo vệ Phần mềm Đóng băng

**Feature Branch**: `004-f11-kill-system-tray`

**Created**: 2026-12-29

**Status**: Draft

**Input**: User description: "nút F2 không kill các app đang ẩn ở ` System Tray`. Tôi muốn thêm nút F11 sẽ kill cả các app ở `System Tray`. Bỏ qua các phần mềm đóng băng như `Deep Freeze, Shadow Defender, Toolwiz Time Freeze`"

## Clarifications

### Session 2026-12-29

- Q: Khi nhấn `F11`, ngoài các thành phần lõi Windows và phần mềm đóng băng (`Deep Freeze`, `Shadow Defender`, `Toolwiz Time Freeze`...), ứng dụng có cần bảo vệ thêm nhóm phần mềm khay hệ thống nào khác (như driver phần cứng, phần mềm diệt virus, hay bộ gõ tiếng Việt) không? → A: Không — chỉ bảo vệ thành phần lõi/shell Windows, chính tiện ích này và phần mềm đóng băng; ép đóng tất cả các ứng dụng khác trong System Tray (kể cả bộ gõ, tiện ích driver khay hệ thống và phần mềm bảo mật bên thứ ba trong phạm vi quyền hệ điều hành cho phép).
- Q: Khi nhấn `F11`, ứng dụng nên chỉ ép đóng những ứng dụng có thể xác minh đang hiển thị biểu tượng trong System Tray, hay nên ép đóng toàn bộ ứng dụng giao diện người dùng đang chạy ẩn trong phiên đăng nhập hiện tại (bao gồm cả ứng dụng ẩn vào System Tray lẫn ứng dụng ẩn cửa sổ không hiện biểu tượng)? → A: Ép đóng toàn bộ ứng dụng mở cửa sổ (`F2`), ứng dụng có biểu tượng System Tray, và các ứng dụng giao diện người dùng đang ẩn cửa sổ trong phiên đăng nhập hiện tại (vẫn bảo vệ Windows/shell, dịch vụ nền hệ thống và phần mềm đóng băng).
- Q: Danh sách phần mềm đóng băng được bỏ qua (`Deep Freeze`, `Shadow Defender`, `Toolwiz Time Freeze` và các phần mềm đóng băng phổ biến cùng nhóm) nên được tích hợp cố định hoàn toàn bên trong ứng dụng hay cần cho phép người dùng khai báo thêm tên ứng dụng loại trừ qua tệp cấu hình bên ngoài? → A: Chỉ dùng danh sách bảo vệ tích hợp sẵn bên trong ứng dụng; không tạo hay yêu cầu tệp cấu hình bên ngoài.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Nhấn F11 để ép đóng cả ứng dụng đang mở lẫn ứng dụng ẩn ở System Tray (Priority: P1)

Khi người dùng muốn dọn sạch hoàn toàn mọi ứng dụng người dùng đang chạy trên máy tính — bao gồm không chỉ các ứng dụng đang mở cửa sổ trên màn hình (như hành vi của `F2`) mà cả các ứng dụng đang thu gọn/chạy ngầm có biểu tượng trong **khay hệ thống (System Tray)** (kể cả phần biểu tượng hiện trực tiếp trên thanh Taskbar lẫn phần biểu tượng ẩn trong mục mở rộng `^`) — người dùng chỉ cần nhấn phím **`F11`**. Toàn bộ các ứng dụng đang mở cửa sổ trên mọi màn hình ảo và các ứng dụng người dùng nằm ở khay hệ thống (cùng các tiến trình con liên quan) lập tức bị ép buộc chấm dứt mà không hiện hộp thoại xác nhận, hoàn toàn im lặng ở chế độ nền, trong khi môi trường Desktop/Taskbar, các tiến trình cốt lõi của Windows và chính tiện ích này vẫn tiếp tục hoạt động bình thường.

**Why this priority**: Đây là nhu cầu cốt lõi trực tiếp của người dùng — bổ sung chế độ đóng triệt để hơn (`F11`) bên cạnh chế độ đóng cửa sổ thông thường (`F2`).

**Independent Test**: Mở đồng thời vài ứng dụng có cửa sổ (trình duyệt, trình soạn thảo chưa lưu, cửa sổ thư mục) và vài ứng dụng người dùng đang thu gọn xuống System Tray (ví dụ ứng dụng nhắn tin, bộ gõ, trình tải xuống hoặc phần mềm nghe nhạc nằm ở cả vùng hiện và vùng ẩn `^`); nhấn `F11` và xác nhận 100% các ứng dụng có cửa sổ mở lẫn ứng dụng người dùng trong System Tray bị đóng ngay lập tức, trong khi Desktop/Taskbar và tiện ích này vẫn chạy bình thường.

**Acceptance Scenarios**:

1. **Given** đang có các ứng dụng mở cửa sổ (trên một hoặc nhiều màn hình ảo) và các ứng dụng người dùng chỉ chạy ngầm có biểu tượng trong System Tray (cả khu vực hiển thị trực tiếp và khu vực biểu tượng ẩn), **When** người dùng nhấn phím `F11`, **Then** toàn bộ các ứng dụng đang mở cửa sổ, các cửa sổ thư mục và các ứng dụng người dùng đang ẩn ở System Tray (cùng tiến trình con liên quan) bị ép buộc chấm dứt ngay lập tức mà không hiện hộp thoại xác nhận hay thông báo lỗi.
2. **Given** người dùng đang thao tác bên trong một ứng dụng toàn màn hình hoặc ứng dụng bất kỳ hay ở màn hình Desktop, **When** người dùng nhấn phím `F11`, **Then** phím tắt toàn cục `F11` luôn được tiếp nhận ngay lập tức và thực thi hoàn toàn âm thầm ở chế độ nền.
3. **Given** tiện ích đang chạy với quyền Quản trị (Administrator) và có ứng dụng người dùng quyền Quản trị đang ẩn ở System Tray, **When** người dùng nhấn phím `F11`, **Then** ứng dụng quyền Quản trị ở System Tray đó (nếu không thuộc danh sách bảo vệ) cũng bị ép buộc đóng ngay lập tức.
4. **Given** tiện ích đang chạy ở chế độ dự phòng quyền người dùng thường và có cả ứng dụng quyền thường lẫn ứng dụng quyền Quản trị ở System Tray, **When** người dùng nhấn phím `F11`, **Then** toàn bộ ứng dụng quyền người dùng thường (đang mở và ở System Tray) bị ép đóng ngay lập tức, còn ứng dụng quyền Quản trị không đủ quyền đóng được bỏ qua an toàn mà không báo lỗi hay làm treo tiện ích.
5. **Given** thao tác nhấn `F11` vừa hoàn tất, **When** người dùng tiếp tục nhấn `F1`, `F2` hoặc `F11` sau đó, **Then** chính tiện ích này vẫn đang chạy ẩn bình thường và phản hồi đầy đủ mọi phím tắt, đồng thời màn hình Desktop, thanh Taskbar và các thành phần hệ thống của Windows (như đồng hồ, âm lượng, mạng, bảo mật hệ điều hành) vẫn nguyên vẹn và phản hồi bình thường.

---

### User Story 2 - Bảo vệ tuyệt đối các phần mềm đóng băng hệ thống khi nhấn F11 (Priority: P1)

Trên các máy tính có cài đặt phần mềm đóng băng / khôi phục hệ thống (như **Deep Freeze**, **Shadow Defender**, **Toolwiz Time Freeze** và các phần mềm đóng băng ổ đĩa phổ biến tương tự), các phần mềm này thường hiển thị biểu tượng ở System Tray hoặc chạy dịch vụ nền để bảo vệ trạng thái hệ thống. Khi người dùng nhấn phím `F11`, tiện ích bắt buộc phải nhận diện và **bỏ qua hoàn toàn** các phần mềm đóng băng này (kể cả biểu tượng khay hệ thống, giao diện điều khiển lẫn các tiến trình nền/dịch vụ đi kèm của chúng) để đảm bảo trạng thái đóng băng của máy tính không bao giờ bị gián đoạn, treo hoặc lỗi hệ thống.

**Why this priority**: Việc đóng nhầm phần mềm đóng băng có thể làm mất trạng thái bảo vệ máy, gây treo máy hoặc hỏng cơ chế khôi phục hệ thống — đây là ràng buộc an toàn bắt buộc đi kèm trực tiếp với chức năng `F11`.

**Independent Test**: Trên máy tính có cài đặt (hoặc mô phỏng tiến trình/biểu tượng khay hệ thống của) Deep Freeze, Shadow Defender và Toolwiz Time Freeze cùng với các ứng dụng người dùng thông thường ở System Tray; nhấn `F11` và xác nhận tất cả ứng dụng người dùng thông thường bị đóng sạch, trong khi 100% tiến trình và biểu tượng khay hệ thống của phần mềm đóng băng vẫn đang chạy nguyên vẹn.

**Acceptance Scenarios**:

1. **Given** máy tính đang chạy **Deep Freeze** (có biểu tượng ở System Tray và các tiến trình nền liên quan) cùng với các ứng dụng người dùng khác ở System Tray, **When** người dùng nhấn phím `F11`, **Then** các ứng dụng người dùng khác bị đóng sạch, còn toàn bộ tiến trình và biểu tượng của Deep Freeze được giữ nguyên không bị chạm tới.
2. **Given** máy tính đang chạy **Shadow Defender** (có biểu tượng ở System Tray hoặc đang mở cửa sổ quản lý) cùng với các ứng dụng người dùng khác, **When** người dùng nhấn phím `F11`, **Then** toàn bộ tiến trình của Shadow Defender được bỏ qua an toàn và tiếp tục hoạt động bình thường.
3. **Given** máy tính đang chạy **Toolwiz Time Freeze** (có biểu tượng ở System Tray hoặc cửa sổ điều khiển) cùng với các ứng dụng người dùng khác, **When** người dùng nhấn phím `F11`, **Then** toàn bộ tiến trình của Toolwiz Time Freeze được bỏ qua an toàn và tiếp tục hoạt động bình thường.
4. **Given** máy tính đang chạy một phần mềm đóng băng / khôi phục hệ thống phổ biến khác (tương tự nhóm phần mềm đóng băng ổ đĩa như Reboot Restore Rx, RollBack Rx, Drive Vaccine, Returnil, ShadowUser, Comodo Time Machine), **When** người dùng nhấn phím `F11`, **Then** các phần mềm đóng băng này cũng được bỏ qua an toàn cùng mức bảo vệ.

---

### User Story 3 - Giữ nguyên hành vi của phím F2 và cập nhật tài liệu hướng dẫn song ngữ `readme.txt` (Priority: P2)

Người dùng vẫn cần giữ nguyên sự phân tách rõ ràng giữa `F2` và `F11`: phím **`F2`** tiếp tục chỉ ép đóng các ứng dụng đang có cửa sổ mở và **không** đóng các ứng dụng chỉ chạy ngầm ở System Tray; phím **`F11`** mới đóng mở rộng sang cả các ứng dụng ở System Tray (trừ phần mềm đóng băng và hệ thống). Đồng thời, tệp hướng dẫn song ngữ `readme.txt` tự tạo lúc khởi chạy (Tiếng Việt trước, Tiếng Anh sau) được cập nhật đầy đủ để người dùng biết rõ sự khác biệt giữa `F2` và `F11` cũng như danh sách phần mềm đóng băng được bảo vệ.

**Why this priority**: Bảo toàn tương thích ngược với thói quen dùng `F2` hiện có và đảm bảo tài liệu hướng dẫn tự sinh (`readme.txt`) phản ánh đúng 100% tính năng thực tế của ứng dụng chạy ẩn.

**Independent Test**: Mở một ứng dụng có cửa sổ và một ứng dụng chỉ ẩn ở System Tray; nhấn `F2` và xác nhận ứng dụng ở System Tray vẫn còn nguyên. Sau đó kiểm tra nội dung tệp `readme.txt` sinh ra khi khởi chạy ứng dụng để xác nhận cả bản Tiếng Việt và bản Tiếng Anh đều mô tả đầy đủ phím `F1`, `F2`, `F11` và quy tắc bỏ qua phần mềm đóng băng.

**Acceptance Scenarios**:

1. **Given** đang có ứng dụng mở cửa sổ và ứng dụng người dùng chỉ ẩn trong System Tray, **When** người dùng nhấn phím `F2`, **Then** chỉ ứng dụng đang có cửa sổ mở bị đóng, còn ứng dụng chỉ chạy ngầm ở System Tray vẫn giữ nguyên hoạt động như trước đây.
2. **Given** người dùng khởi chạy ứng dụng trong thư mục có quyền ghi, **When** người dùng mở tệp `readme.txt` vừa được tạo/ghi đè, **Then** cả phần Tiếng Việt (ở đầu) và phần Tiếng Anh (ở sau) đều hướng dẫn rõ chức năng của `F1`, `F2` (chỉ đóng ứng dụng mở cửa sổ, giữ lại System Tray) và `F11` (đóng cả ứng dụng mở cửa sổ lẫn ứng dụng ở System Tray, ngoại trừ hệ thống và phần mềm đóng băng như Deep Freeze, Shadow Defender, Toolwiz Time Freeze).

---

### Edge Cases

- **Biểu tượng ma (Ghost icon) còn sót ở System Tray sau khi ép đóng**: Khi ứng dụng ở System Tray bị ép buộc chấm dứt đột ngột, Windows đôi khi vẫn hiển thị biểu tượng cũ trên khay hệ thống cho tới khi chuột di qua hoặc khay được làm mới. Hệ thống cần làm mới khu vực khay hệ thống một cách im lặng (nếu có thể mà không gây nhấp nháy hay làm sập Taskbar) để biểu tượng đã đóng biến mất gọn gàng.
- **Ứng dụng ở khu vực biểu tượng ẩn (`^` / Overflow) trên cả Windows 10 và Windows 11**: Trên Windows 10 (1507–22H2) và Windows 11 (21H2–24H2+), nhiều ứng dụng người dùng mặc định bị gom vào khung biểu tượng ẩn của khay hệ thống. Nhấn `F11` phải phát hiện và đóng được ứng dụng ở **cả** vùng biểu tượng hiển thị trực tiếp lẫn vùng biểu tượng ẩn trên mọi phiên bản Windows 10/11 được hỗ trợ.
- **Biểu tượng hệ thống của Windows nằm trong System Tray**: Các biểu tượng tích hợp sẵn của Windows (như Windows Security / Defender, mạng, âm lượng, pin, bàn phím cảm ứng, bộ chuyển ngôn ngữ hệ thống, trung tâm thông báo, đồng hồ) tuyệt đối không được bị đóng nhầm khi nhấn `F11`.
- **Phần mềm đóng băng đang mở cửa sổ điều khiển hoặc đang chạy ở System Tray (kể cả khi nhấn F2 hay F11)**: Nhấn `F11` (và cả `F2`) phải bảo vệ các tiến trình của phần mềm đóng băng khỏi bị chấm dứt cưỡng bức gây hỏng trạng thái đóng băng của máy.
- **Ứng dụng System Tray có cơ chế tự khởi động lại bằng tiến trình giám sát (watchdog / launcher con)**: Khi nhấn `F11`, hệ thống cần chấm dứt cả tiến trình chính lẫn các tiến trình con liên quan trong cùng cây tiến trình của ứng dụng mục tiêu (miễn không thuộc danh sách bảo vệ hệ thống hoặc phần mềm đóng băng).
- **Nhấn `F11` liên tục nhiều lần hoặc khi không có ứng dụng nào đang mở/ẩn ở System Tray**: Hệ thống xử lý an toàn, im lặng, không bị treo, không làm lỗi Taskbar/Desktop và không ảnh hưởng tới việc nhận phím `F1`/`F2`/`F11` sau đó.
- **Ứng dụng System Tray chạy với quyền cao hơn (Administrator / System) khi tiện ích đang chạy ở chế độ dự phòng quyền người dùng thường**: Hệ thống bỏ qua an toàn các ứng dụng không đủ quyền đóng mà không hiện hộp thoại lỗi hay dừng giữa chừng, vẫn tiếp tục đóng hết các ứng dụng còn lại nằm trong phạm vi quyền.
- **Cửa sổ toàn màn hình / trình duyệt đang dùng phím `F11`**: Khi tiện ích đang chạy nền, phím `F11` được ưu tiên làm phím tắt toàn cục của tiện ích (tương tự `F1` và `F2`), không hiện thông báo xung đột nếu ứng dụng khác đang mở.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Hệ thống MUST đăng ký và lắng nghe phím tắt toàn cục **`F11`** bên cạnh `F1` và `F2`, hoạt động bất kể người dùng đang tập trung (focus) vào cửa sổ ứng dụng nào hay đang ở màn hình Desktop.
- **FR-002**: Hệ thống MUST giữ nguyên hoàn toàn hành vi hiện có của phím **`F2`**: chỉ ép đóng các ứng dụng đang có cửa sổ mở (kể cả đang thu nhỏ xuống Taskbar, trên mọi màn hình ảo và cửa sổ thư mục File Explorer) và **không** đóng các ứng dụng chỉ chạy ngầm ở System Tray.
- **FR-003**: Khi người dùng nhấn phím **`F11`**, hệ thống MUST ép buộc chấm dứt ngay lập tức toàn bộ:
  1. Tất cả các ứng dụng người dùng đang có cửa sổ mở (toàn bộ phạm vi của `F2`, bao gồm các ứng dụng bị treo, có dữ liệu chưa lưu, đa tiến trình, cửa sổ thư mục File Explorer và ứng dụng trên mọi màn hình ảo).
  2. Tất cả các ứng dụng người dùng đang chạy ngầm/thu gọn có biểu tượng trong **System Tray** (bao gồm cả biểu tượng hiển thị trực tiếp trên thanh Taskbar lẫn biểu tượng trong khu vực biểu tượng ẩn `^`).
  3. Tất cả các ứng dụng giao diện người dùng đang ẩn cửa sổ trong phiên đăng nhập hiện tại (đảm bảo đóng sạch ngay cả trên các phiên bản Windows 11 mới hạn chế truy xuất chủ sở hữu biểu tượng System Tray), cùng với các tiến trình con liên quan trong cùng cây tiến trình của chúng.
- **FR-004**: Khi thực hiện lệnh ép đóng bằng phím **`F11`** (cũng như `F2`), hệ thống MUST sử dụng danh sách bảo vệ **tích hợp sẵn bên trong ứng dụng** (không tạo hoặc yêu cầu tệp cấu hình ngoài) để nhận diện và **bỏ qua hoàn toàn** các phần mềm đóng băng / khôi phục hệ thống, tối thiểu bao gồm:
  - **Deep Freeze** (tất cả thành phần biểu tượng khay hệ thống, giao diện quản lý và tiến trình nền/dịch vụ liên quan).
  - **Shadow Defender** (tất cả thành phần biểu tượng khay hệ thống, giao diện quản lý và tiến trình nền/dịch vụ liên quan).
  - **Toolwiz Time Freeze** (tất cả thành phần biểu tượng khay hệ thống, giao diện quản lý và tiến trình nền/dịch vụ liên quan).
  - Các phần mềm đóng băng / khôi phục ổ đĩa phổ biến tương tự (như Reboot Restore Rx, RollBack Rx, Drive Vaccine, Returnil, ShadowUser, Comodo Time Machine) để bảo vệ tính toàn vẹn của hệ thống.
- **FR-005**: Khi thực hiện lệnh `F11`, hệ thống MUST chỉ bảo vệ các thành phần lõi của hệ điều hành Windows (Windows 10 từ 1507 đến 22H2 và Windows 11 từ 21H2 đến 24H2+), môi trường Desktop và thanh Taskbar, các biểu tượng/thành phần khay hệ thống tích hợp sẵn của Windows (như bảo mật Windows Security, âm lượng, mạng, bộ chuyển ngôn ngữ hệ thống), các dịch vụ hệ thống nền, phần mềm đóng băng (FR-004) và chính tiến trình của tiện ích này; mọi ứng dụng không thuộc Windows và không phải phần mềm đóng băng nằm trong System Tray (bao gồm cả bộ gõ tiếng Việt, tiện ích driver bên thứ ba hoặc phần mềm diệt virus bên thứ ba) MUST được đưa vào diện ép đóng (bỏ qua im lặng theo FR-007 nếu bị cơ chế tự bảo vệ của hệ điều hành/nhân chặn).
- **FR-006**: Đối với các ứng dụng ở System Tray đã bị ép buộc chấm dứt khi nhấn `F11`, hệ thống SHOULD kích hoạt làm mới khu vực khay hệ thống một cách âm thầm để loại bỏ các biểu tượng thừa (ghost icons) mà không làm gián đoạn hay khởi động lại thanh Taskbar.
- **FR-007**: Hệ thống MUST xử lý toàn bộ thao tác `F11` hoàn toàn im lặng ở chế độ nền — không hiển thị bất kỳ cửa sổ, thông báo nổi, hộp thoại lỗi hay âm thanh nào; nếu một ứng dụng mục tiêu không đủ quyền để chấm dứt (ví dụ khi tiện ích chạy ở chế độ dự phòng quyền người dùng thường) hoặc gặp lỗi truy cập, hệ thống MUST bỏ qua an toàn và tiếp tục xử lý các ứng dụng còn lại.
- **FR-008**: Nội dung tệp hướng dẫn song ngữ `readme.txt` tự động tạo/ghi đè khi khởi chạy MUST được cập nhật đồng bộ ở cả phần **Tiếng Việt** (ở đầu) và phần **Tiếng Anh** (ở sau) để giải thích rõ:
  - Phím `F2`: ép đóng ứng dụng đang mở cửa sổ (giữ lại ứng dụng ẩn ở System Tray).
  - Phím `F11`: ép đóng cả ứng dụng đang mở cửa sổ, ứng dụng ẩn ở System Tray và ứng dụng giao diện đang chạy ẩn trong phiên hiện tại, đồng thời bỏ qua hệ thống Windows và các phần mềm đóng băng như Deep Freeze, Shadow Defender, Toolwiz Time Freeze.
- **FR-009**: Hệ thống MUST duy trì khả năng hoạt động tương thích trên tất cả các phiên bản Windows 10 (1507–22H2, x86/x64/ARM64) và Windows 11 (21H2–24H2+, x64/ARM64) trong cùng một tệp thực thi độc lập duy nhất mà không yêu cầu cài đặt thêm phần mềm hay thư viện ngoài; mọi giới hạn do hệ điều hành áp đặt (nếu phát sinh với việc đọc biểu tượng khay hệ thống trên một phiên bản Windows cụ thể) MUST được ghi nhận minh bạch trong tài liệu tương thích (`COMPATIBILITY.md`).

### Key Entities *(include if feature involves data)*

- **Ứng dụng Khay Hệ thống (System Tray Application)**: Ứng dụng người dùng đang chạy ngầm và đăng ký ít nhất một biểu tượng trong khu vực thông báo của Windows (vùng hiển thị trực tiếp hoặc vùng biểu tượng ẩn), dù không có cửa sổ nào đang mở trên màn hình hay Taskbar.
- **Danh sách Phần mềm Đóng băng được Bảo vệ (Protected Disk-Freeze Software List)**: Tập hợp định danh các phần mềm đóng băng/khôi phục hệ thống (bắt buộc gồm Deep Freeze, Shadow Defender, Toolwiz Time Freeze và các giải pháp đóng băng phổ biến tương đương) luôn được loại trừ tuyệt đối khỏi thao tác ép đóng.
- **Phạm vi Đóng Ứng dụng (Termination Scope)**: Hai chế độ thao tác tách biệt cho người dùng:
  - *Chế độ Cửa sổ mở (`F2`)*: Chỉ đóng ứng dụng có cửa sổ mở (kể cả thu nhỏ Taskbar, mọi màn hình ảo, cửa sổ thư mục) và giữ nguyên ứng dụng chỉ chạy ngầm ở System Tray / ẩn cửa sổ.
  - *Chế độ Mở rộng kèm System Tray & Ứng dụng ẩn (`F11`)*: Đóng toàn bộ phạm vi của `F2` cộng thêm các ứng dụng ở System Tray và các ứng dụng giao diện người dùng đang ẩn cửa sổ trong phiên hiện tại, vẫn giữ nguyên hệ điều hành, dịch vụ nền hệ thống, phần mềm đóng băng và chính tiện ích này.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Khi có đồng thời ít nhất 3 ứng dụng mở cửa sổ và 3 ứng dụng người dùng ẩn trong System Tray (gồm cả vùng hiển thị trực tiếp và vùng ẩn `^`), nhấn `F11` chấm dứt 100% các ứng dụng mục tiêu trong phạm vi quyền hiện tại trong vòng dưới 2 giây mà không xuất hiện bất kỳ hộp thoại xác nhận hay thông báo lỗi nào.
- **SC-002**: Khi nhấn `F11` trên máy đang chạy Deep Freeze, Shadow Defender hoặc Toolwiz Time Freeze (cả ở trạng thái biểu tượng System Tray lẫn đang mở cửa sổ quản lý), 100% tiến trình và biểu tượng khay hệ thống của các phần mềm đóng băng này vẫn tiếp tục hoạt động nguyên vẹn sau thao tác.
- **SC-003**: Khi nhấn `F2` trong cùng điều kiện thử nghiệm, 100% các ứng dụng chỉ ẩn ở System Tray vẫn được giữ nguyên hoạt động (không bị hồi quy hành vi của `F2`).
- **SC-004**: Sau khi nhấn `F11` 10 lần liên tiếp trên cả Windows 10 và Windows 11, hệ điều hành duy trì 100% tính ổn định (màn hình Desktop, thanh Taskbar, các biểu tượng hệ thống của Windows không bị sập hay đóng nhầm) và chính tiện ích này vẫn phản hồi 100% với các lần nhấn `F1`, `F2`, `F11` tiếp theo.
- **SC-005**: Tệp `readme.txt` tự sinh lúc khởi chạy hiển thị chính xác hướng dẫn sử dụng cả 3 phím tắt (`F1`, `F2`, `F11`) và lưu ý bỏ qua phần mềm đóng băng ở cả phần Tiếng Việt (đầu tệp) và Tiếng Anh (sau tệp) với 100% nội dung nhất quán.

## Assumptions

- **Ý nghĩa của `F11`**: Theo yêu cầu "nút F11 sẽ kill cả các app ở System Tray", `F11` được hiểu là chế độ đóng mở rộng **bao gồm cả** các ứng dụng đang mở cửa sổ (như `F2`) **lẫn** các ứng dụng người dùng đang ẩn ở System Tray, chứ không chỉ đóng riêng System Tray.
- **Phạm vi phần mềm đóng băng được bảo vệ**: Ngoài 3 phần mềm được nêu đích danh (`Deep Freeze`, `Shadow Defender`, `Toolwiz Time Freeze`), danh sách bảo vệ mặc định bao gồm thêm các phần mềm đóng băng/khôi phục ổ đĩa phổ biến cùng nhóm để tối đa hóa an toàn hệ thống; danh sách này được tích hợp sẵn trong ứng dụng (không cần tệp cấu hình ngoài).
- **Phân biệt ứng dụng ở System Tray với thành phần Windows**: Mọi ứng dụng không thuộc hệ điều hành Windows có biểu tượng ở System Tray (bao gồm ứng dụng chat, bộ gõ tiếng Việt, trình tải xuống, game launcher, tiện ích driver bên thứ ba và phần mềm diệt virus bên thứ ba) đều thuộc diện bị ép đóng khi nhấn `F11`, ngoại trừ duy nhất danh sách phần mềm đóng băng được bảo vệ (FR-004) và các thành phần tích hợp của Windows (các ứng dụng có cơ chế tự bảo vệ cấp nhân sẽ được bỏ qua im lặng nếu hệ điều hành từ chối chấm dứt).
- **Dịch vụ nền thuần túy không có cửa sổ giao diện**: Các dịch vụ nền hệ thống (chạy ở phiên dịch vụ riêng biệt hoặc hoàn toàn không sở hữu cửa sổ giao diện hay biểu tượng System Tray trong phiên đăng nhập hiện tại) vẫn được giữ nguyên khi nhấn `F11` nhằm tránh gây mất ổn định máy tính, trong khi các ứng dụng giao diện người dùng chạy ẩn trong phiên đăng nhập hiện tại (có biểu tượng System Tray hoặc cửa sổ ẩn) đều được ép đóng trừ danh sách bảo vệ.
- **Chiếm quyền phím tắt `F11` toàn cục**: Tương tự `F1` và `F2`, trong lúc tiện ích đang chạy nền, phím `F11` được dành cho tiện ích này (người dùng cần tắt tiện ích trong Task Manager nếu muốn dùng `F11` để bật/tắt chế độ toàn màn hình của trình duyệt).
