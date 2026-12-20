# Bản iOS dùng Board 12×7, Classic 6 phút và 3 lượt xếp lại

Trạng thái: đã chấp nhận.

Board 16×9 của Original có quá nhiều ô cho màn hình điện thoại. Bản iOS vì vậy chỉ có Board 12×7, tức 84 Tile, và Classic ở đó có 360 giây mỗi Stage, gần đúng tỉ lệ với 600 giây cho 144 Tile. Ván mới có 3 lượt xếp lại thay vì 10, vì Board nhỏ ít khi hết nước đi. Khi máy luôn ghép cặp đầu tiên tìm thấy và không tính thời gian, nó phá đảo khoảng 20% số ván 16×9 với 10 lượt. Trên 12×7, tỉ lệ là gần 100% với 10 lượt và khoảng 85% với 3 lượt.

Đây là chỗ duy nhất Rewrite cố ý khác luật của Original trong Classic. Bản Windows vẫn đúng như Original.

## Considered Options

- **Cho chọn giữa 16×9 và 12×7**: không chọn, vì thêm lựa chọn và thêm một bảng Record mà ít ai dùng trên điện thoại.
- **Đổi cả Windows**: không chọn, vì mất mục tiêu đúng hành vi của Original.
- **Giữ đủ 36 loại, phần lớn chỉ có 2 Tile**: không chọn, vì khó hơn rõ rệt. Thay vào đó mỗi Stage rút ngẫu nhiên 21 loại, mỗi loại vẫn 4 Tile.

## Consequences

- Kết quả của hai cỡ Board không so sánh được, nên Record của 12×7 nằm trong file riêng.
- Saved Game của Board 16×9 không chơi tiếp được trên iOS và bị bỏ qua.
- Test đối chiếu với Original chỉ áp dụng cho 16×9.
