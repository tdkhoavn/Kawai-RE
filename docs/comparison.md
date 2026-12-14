# So sánh với Original trên Windows 7

Danh sách này kiểm tra những phần của [docs/spec/](spec/) mới chỉ đọc từ mã máy, và kiểm tra Rewrite trên Windows 7 thật. Phần xáo, tìm Link và dồn Tile đã có test tự động nên không cần so lại.

Cột "Mong đợi" là điều đặc tả nói. Nếu thấy khác, hãy ghi lại điều đã thấy và chụp màn hình. Mục nào không thử được thì bỏ qua.

## Kết quả ngày 14/12/2026

Máy thử: Windows 7 Enterprise SP1 64-bit, code page 1258. Các mục được chạy bằng script trong [tools/win7/](../tools/win7/), nên vài bước khác với bảng bên dưới.

| Mục | Kết quả |
|---|---|
| A1–A7, A9–A12, A14, A17, A18 | Đúng đặc tả |
| A2 | Bốn ván, mỗi ván khớp 144/144 Tile và màu mặt Tile. Hai ván đầu tìm được trạng thái `Rnd` duy nhất trong 65.536 trạng thái. Hai ván sau nối tiếp đúng dãy `Rnd` của ván trước |
| A19–A22 | Chơi trọn một ván đến khi hết nước đi ở Stage 7. Mọi Board chụp được đều khớp dự đoán. Điểm cuối 12533 đúng như dự đoán |
| Phá đảo | Thắng cả 7 Stage, mọi Board chụp được đều khớp dự đoán. Tổng 14230 = 504 cặp × 20 + thời gian 3800 + 7 lượt × 50. Thông báo chỉ ghi 544, là phần thời gian của Stage cuối, đúng như Q2. Rewrite phát lại cùng ván cho cùng số điểm và cùng cảnh |
| A10 | Hết giờ được 500 điểm. Đã thử với 8 cặp (tổng 660) và 0 cặp (tổng 500) |
| A17 | Hai kết quả cùng 500 điểm: kết quả mới đứng dưới |
| B1, B2 | Rewrite chạy được, lấy đúng Record của Original, đúng thứ tự |
| B3 | Board của cùng trạng thái `Rnd` giống ảnh A2: đúng vị trí từng điểm ảnh, màu chỉ lệch do giải nén JPEG. Rê, chọn, bỏ chọn, ghép Tile và Link hoạt động đúng |
| B6, B7 | Bấm trúng Tile khi toàn màn hình và khi phóng to. Hình phóng vừa khung, không méo |
| B8, B9 | Tên `Nguyễn` hiện, xóa từng chữ, lưu và mở lại đều đúng dấu. Chữ được gửi bằng script. Gõ `Khoa Trần` bằng UniKey thì ra `Khoa Tần`, vì tên vượt giới hạn 8 ký tự cũ; đã sửa, và gõ lại bằng UniKey thì đúng |
| B4, B5 | Âm thanh và nhạc đạt yêu cầu khi nghe trực tiếp |

Đã sửa theo kết quả: trong bảng Record chỉ tên của dòng mới có màu vàng, không phải cả dòng; điểm và số lượt phía sau thông báo giữ giá trị cũ.

Q1 (hết giờ đúng lúc ghép cặp cuối) chưa được thử trên Original đang chạy.

## Chuẩn bị

Ngắt internet trên máy thử. Nếu điều khiển từ xa thì chỉ giữ kết nối nội bộ. Chép sang máy đó:

| Thư mục | Nội dung |
|---|---|
| `goc\` | `D4s.exe`, và `msvbvm50.dll` lấy từ `C:\Windows\SysWOW64` của máy phân tích. Windows 7 không có sẵn DLL này |
| `moi\` | `build\kawai.exe`, thư mục `build\assets`, và thư mục `extracted\assets` đổi tên thành `original` |

- Làm **phần A trước phần B**, vì lần chạy đầu của Rewrite sẽ lấy Record của Original.
- Nên ngồi trực tiếp tại máy khi thử âm thanh và gõ tên. Qua Remote Desktop, nhạc MIDI có thể không phát được và bàn phím có thể hoạt động khác.
- Chụp màn hình bằng `Alt + PrintScreen`, lưu dạng PNG, đặt tên theo số mục, ví dụ `A2.png`.

Nếu Windows không dùng tiếng Trung, menu và thông báo của Original sẽ thành ký tự lạ. Hãy dựa vào vị trí và phím tắt trong ngoặc:

| Menu | Các mục, từ trên xuống |
|---|---|
| Thứ nhất (G) | Ván mới (N), Bỏ ván (Q), Record (R), Thoát (X) |
| Thứ hai (B) | Nhạc (M), Âm thanh (S) |
| Thứ ba (A) | Hướng dẫn (E), Tác giả (P) |

## A. Original

### Ván 1: chơi ngắn rồi để hết giờ (khoảng 10 phút)

Mở lại `D4s.exe` ngay trước ván này. Ghi giờ bắt đầu.

| # | Làm gì | Mong đợi |
|---|---|---|
| A1 | Chụp màn hình tiêu đề | Ảnh tiêu đề ở giữa, dòng tác giả sát đáy |
| **A2** | Chọn Ván mới, **chụp ngay** khi chưa bấm vào Tile nào | 144 Tile, 10 lượt, 0 điểm |
| A3 | Rê chuột qua một Tile rồi chụp | Ba khung lồng nhau: đỏ, vàng, đỏ |
| A4 | Bấm một Tile rồi chụp | Nền Tile đổi màu, có tiếng |
| A5 | Bấm lại chính Tile đó | Không có gì xảy ra |
| A6 | Bấm chuột phải | Bỏ chọn, có tiếng khác A4 |
| A7 | Chọn hai Tile khác loại, giữ yên chuột | Tiếng báo lỗi, bỏ chọn, không trừ điểm. Khung quanh Tile dưới chuột biến mất đến khi chuột di chuyển |
| A8 | Ghép đúng **một** cặp | Link hiện khoảng 0,2 giây, được 20 điểm. Stage 1 không dồn Tile |
| A9 | Để yên. Chụp khi đã qua 5 phút | Thanh thời gian còn một nửa |
| **A10** | Đợi hết giờ, chụp thông báo | Hết giờ sau 10 phút. Thông báo có số 500, rồi tổng 520 |
| A11 | Đóng thông báo, chụp bảng Record | Tên ở dòng 1 màu vàng, điểm 520, tên điền sẵn `Player` |
| A12 | Xóa tên rồi gõ `123456789` | Chỉ nhận 8 ký tự, số 9 bị từ chối |
| A13 | Đổi tên thành `Player1`, nhấn Enter | Bảng đóng, về màn hình tiêu đề |

A2 là mục quan trọng nhất. Từ ảnh đó có thể dò ra trạng thái `Rnd` của Original rồi chạy Rewrite với `--seed`. Nếu hai Board giống hệt nhau thì cách chọn màu, chia và gieo số ngẫu nhiên đều đúng.

### Ván 2: bỏ dở

| # | Làm gì | Mong đợi |
|---|---|---|
| A14 | Ván mới, ghép một cặp, chọn Bỏ ván (Q) | Về màn hình tiêu đề, không hỏi tên |
| A15 | Mở Record (R) | Vẫn chỉ có `Player1`, 520 |

### Ván 3: điểm bằng nhau (khoảng 10 phút)

| # | Làm gì | Mong đợi |
|---|---|---|
| A16 | Ván mới, ghép đúng một cặp, đợi hết giờ | Tổng 520. Tên điền sẵn là `Player1` |
| A17 | Đặt tên `Be ti`, nhấn Enter, mở Record và chụp | `Player1` ở trên, `Be ti` ở dưới |
| **A18** | Thoát game, tìm `d4s.hst` trong `C:\Windows` hoặc `%LOCALAPPDATA%\VirtualStore\Windows`, rồi chép ra | File dài 120 byte |

### Ván 4: qua Stage 1 (cần chơi thật)

| # | Làm gì | Mong đợi |
|---|---|---|
| A19 | Mỗi khi hết nước đi | Có tiếng, số lượt giảm 1, Board tự xáo lại |
| **A20** | Ghép hết Stage 1, chụp thông báo. Ghi số điểm và số lượt trước đó | Thông báo ghi N điểm, N là số giây còn lại |
| A21 | Đóng thông báo, chụp | Tổng điểm = 1440 + N. Thêm 1 lượt. Thời gian đầy lại. Màu mặt Tile khác Stage 1 |
| A22 | Ghép vài cặp ở Stage 2 | Tile trong mỗi cột dồn lên trên |

Nếu chơi được xa hơn, hãy chụp ảnh mỗi lần qua Stage, lúc hết sạch lượt và lúc phá đảo.

### Âm thanh

| # | Làm gì | Mong đợi |
|---|---|---|
| A23 | Nghe nhạc từ lúc mở game | Hai bài luân phiên |
| A24 | Tắt rồi bật lại Nhạc (M) | Ghi lại: nhạc phát lại từ đầu bài, phát tiếp hay chuyển bài |
| A25 | Tắt Âm thanh (S) rồi bấm một Tile | Không có tiếng, nhạc vẫn phát |

## B. Rewrite

Chạy `moi\kawai.exe`, dùng hình gốc.

| # | Làm gì | Mong đợi |
|---|---|---|
| **B1** | Mở game | Chạy được, không báo thiếu DLL. Chữ tiếng Việt đủ dấu |
| B2 | Nhấn R | Có `Player1` và `Be ti`, đều 520 điểm, thứ tự như A17 |
| B3 | Chơi vài cặp, chụp lại các cảnh như A1–A4 | Giống ảnh của Original, trừ chữ và menu |
| B4 | Nghe âm thanh và nhạc | Giống Original: đúng tiếng, đúng lúc, âm lượng tương đương |
| B5 | Nhấn S, rồi M | Tắt và bật được âm thanh, nhạc |
| B6 | Nhấn F11, bấm vài Tile, nhấn F11 lần nữa | Toàn màn hình, hình không méo, bấm trúng Tile |
| B7 | Kéo cửa sổ to ra, rồi phóng to hết cỡ | Hình ở giữa, không méo, bấm trúng Tile |
| B8 | Ghép một cặp, để hết giờ, gõ `Nguyễn` bằng UniKey | Tên hiện đúng dấu, phím xóa xóa từng chữ |
| B9 | Thoát, mở lại, nhấn R | Tên vẫn còn, đúng dấu |

Nếu `kawai.exe` không chạy, hãy chụp nguyên thông báo lỗi.

## Gửi lại

- Các ảnh chụp, quan trọng nhất là **A2, A10, A18, A20 và B1**.
- File `d4s.hst` của A18, và `record.txt` của Rewrite.
- Số của các mục khác mong đợi, kèm điều đã thấy.
- Phiên bản Windows, và ngôn ngữ cho chương trình không dùng Unicode (Control Panel, Region and Language, thẻ Administrative).
