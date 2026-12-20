# Bản iOS

Trang này chỉ ghi những chỗ bản iOS khác bản Windows. Những gì không ghi ở đây thì giống hệt. Cách build nằm trong [ADR 0006](../adr/0006-ios-without-xcode.md).

## Board và luật

Lý do nằm trong [ADR 0007](../adr/0007-smaller-board-on-ios.md).

- Board có 12 cột × 7 hàng chứa Tile, tức 84 Tile, cộng viền trống xung quanh. Không có lựa chọn 16×9.
- Đầu mỗi Stage, game rút ngẫu nhiên 21 trong 36 loại, mỗi loại 4 Tile. Việc rút diễn ra sau khi chọn màu mặt Tile và trước khi xáo.
- Ở Stage 6 và 7, mỗi nửa Board rộng 6 cột.
- Classic có 360 giây mỗi Stage. Custom Time mặc định 6 phút.
- Ván mới có 3 lượt xếp lại ở mọi Mode. Qua mỗi Stage vẫn được thêm 1 lượt.
- Điểm và số Stage không đổi.

## Màn hình

- Kích thước logic là 852×480, phóng to vừa màn hình và giữ đúng tỉ lệ.
- Chỉ chơi ngang. Luôn thấy cả Board, không cuộn hay phóng to.
- Mỗi ô rộng 51, cao 64, tức hình Tile được phóng to khoảng 1,28 lần.
- Điểm, thời gian và lượt xếp lại nằm ở hai bên Board. Viền trống được thu hẹp để Tile lớn hơn, nhưng Link đi qua viền vẫn phải thấy được.
- Tên app là "Kawai". Biểu tượng tự vẽ, kể cả trong bản có hình gốc.

## Điều khiển

- Tile được chọn khi **nhấc tay**, không phải khi chạm xuống.
- Khi đang giữ tay, Tile bên dưới có khung đỏ vàng và hiện phóng to phía trên ngón tay. Trượt tay để đổi Tile.
- Nhấc tay ở chỗ không có Tile thì bỏ chọn, thay cho chuột phải. Lệch ra ngoài mép Board tối đa 12 điểm vẫn tính là Tile ở mép.
- Ngón tay đặt xuống từ trước khi thông báo hiện ra thì không đóng thông báo đó.
- Màn hình tiêu đề có nút Chơi, Kỷ lục, Âm thanh và Nhạc. Trong ván có nút Tạm dừng.
- Âm thanh, nhạc, Mode và số phút được nhớ qua những lần mở app.

## Tạm dừng

- Game tạm dừng khi người chơi bấm nút hoặc khi app không còn ở phía trước, và chỉ chạy tiếp khi người chơi chọn Chơi tiếp.
- Khi tạm dừng, thời gian đứng yên và Board bị che, để không thể ngắm trước nước đi.
- Áp dụng cho mọi Mode. Kết quả Classic vẫn được xét vào Record.
- Màn hình tạm dừng có: Chơi tiếp, Âm thanh, Nhạc, Bỏ ván. Bỏ ván thì không xét Record.

## Saved Game

- Có tối đa một Saved Game, được ghi khi rời app và sau mỗi Pair.
- Khi mở app mà có Saved Game, game vào thẳng ván đó ở trạng thái tạm dừng.
- Nếu ván đang dừng ở một thông báo thì thông báo đó hiện lại. Nhờ vậy kết quả không mất khi app bị đóng trước lúc xét Record.
- Cặp đang hiện Link lúc lưu thì chưa được tính, và Tile đang chọn bị bỏ chọn.
- Saved Game bị xóa khi người chơi đóng thông báo kết thúc ván hoặc chọn Bỏ ván.
- Nếu file hỏng, hoặc được lưu từ Board 16×9 của bản cũ, thì bỏ qua và vào màn hình tiêu đề.

## Record

- Ô nhập tên nằm ở nửa trên màn hình để bàn phím không che. Gõ xong thì bảng Record hiện ra. Tối đa 16 ký tự như Windows.
- Tên dùng gần nhất được nhớ cả sau khi đóng app.
- Record nằm trong `record-12x7.txt`, cùng định dạng với `record.txt` của Windows. File `record.txt` của bản iOS cũ, chơi trên Board 16×9, không được đọc và không bị xóa.
- File này nằm trong thư mục truy cập được qua File Sharing của iTunes hoặc Finder. Không tự đồng bộ giữa các máy và không đọc `d4s.hst`.

## Nhạc

- iOS không có bộ tiếng nhạc cụ cho MIDI, nên bài 101 và 102 được chuyển sẵn thành FLAC bằng `ios/render_midi.c` trên Mac, với bộ tiếng `gm.dls` của Windows, cũng là bộ mà Original dùng. `gm.dls` là của Microsoft, nên nó và nhạc thu từ nó theo cùng quy định với tài nguyên gốc, xem [ADR 0003](../adr/0003-no-original-assets.md). Tiếng gần giống bản Windows, nhưng bộ phát của macOS xử lý độ vang khác.
- Game đọc `music/101.flac` và `music/102.flac` trong bộ tài nguyên. Không có file nào thì không có nút Nhạc. Bộ tài nguyên thay thế không có nhạc.
- Khi thiết bị đang phát nhạc của người dùng, nhạc game im, còn hiệu ứng âm thanh vẫn phát.
