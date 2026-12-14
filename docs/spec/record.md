# Record

Nguồn: [docs/re/form-table.md](../re/form-table.md). Đã so với Original chạy trên Windows 7, xem [docs/comparison.md](../comparison.md).

- Record giữ 10 kết quả, xếp theo điểm giảm dần.
- Một kết quả được vào Record khi điểm **lớn hơn** điểm hạng 10. Dòng trống có điểm 0, nên ván 0 điểm không bao giờ được vào.
- Kết quả bằng điểm một kết quả cũ thì đứng **dưới** kết quả cũ. Hạng 10 cũ bị loại.
- Record chỉ được xét khi ván kết thúc: phá đảo, hết nước đi hoặc hết giờ. Thoát giữa chừng thì không.

## Nhập tên

- Sau thông báo kết thúc ván, bảng Record hiện ra, tên ở dòng mới màu vàng. Ô tên điền sẵn tên dùng gần nhất, ban đầu là `Player`. Tên này được nhớ đến khi thoát game.
- Kết quả được lưu ngay với tên điền sẵn, rồi được đổi tên khi người chơi gõ xong. Đóng bảng bằng cách nào thì kết quả cũng được giữ.
- Tên có thể để trống.

## Khác biệt có chủ ý của Rewrite

- Chỉ kết quả Classic được xét vào Record, xem [mode.md](mode.md).
- Tên dài tối đa 16 ký tự, đủ dấu tiếng Việt. Original giới hạn 8 byte, tức 4 chữ Hán, và không gõ được đủ dấu tiếng Việt.
- Record nằm trong `record.txt` cạnh file exe, mã UTF-8, mỗi dòng là `điểm<tab>tên`. Nếu file này hỏng, game báo lỗi và không ghi đè.
- Khi chưa có `record.txt`, game tìm `d4s.hst` ở cạnh file exe, trong `%LOCALAPPDATA%\VirtualStore\Windows`, rồi trong thư mục Windows. File đọc được đầu tiên được chép sang `record.txt` nếu có kết quả. Game không bao giờ sửa `d4s.hst`. Tên được đọc theo code page của Windows đang chạy, giống Original.
- Khi chỉ xem Record thì không có ô tên. Trong Original, ô này vẫn sửa được và đổi tên điền sẵn cho lần sau.
