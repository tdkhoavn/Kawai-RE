# Màn hình

Nguồn: mục "Vẽ" và bảng biến trong [docs/re/form-main.md](../re/form-main.md). Đã so với ảnh chụp Original trên Windows 7, xem [docs/comparison.md](../comparison.md). Lệnh `kawai_snapshot` vẽ các màn hình chính của Rewrite ra PNG để so sánh.

- Kích thước logic là 768×550.
- Nền đen, với ảnh nền của Stage ở giữa.
- Ô (x, y) của Board nằm tại (21 + 40x, 6 + 50y), kích thước 40×50. Mặt Tile rộng 46×56 nên cạnh phải và cạnh dưới bị Tile kế tiếp che, trừ khi ô đó trống. Vì vậy phải vẽ theo hàng, từ trái sang phải.
- Hàng 0 của Board luôn trống, nên thanh trạng thái nằm ở đó: lượt xếp lại bên trái, thời gian ở giữa, điểm bên phải. Vị trí chính xác nằm trong bảng của nguồn.
- Số lượt bị ẩn khi bằng 0.
- Tile đang chọn dùng mặt `selected`. Tile dưới con trỏ có ba khung đỏ, vàng, đỏ.
- Link đi qua tâm các ô, gồm ba nét chồng nhau: trắng dày 6, đỏ dày 4, vàng dày 2.
- Màn hình tiêu đề: ảnh tiêu đề tại (134, 67), tức ở giữa và lệch lên 20 điểm ảnh. Dòng tác giả, lấy từ (220, 0) của `Pic_Data`, rộng 290 cao 25, tại (239, 520).

## Khác biệt có chủ ý của Rewrite

- Màn hình tiêu đề có thêm dòng chọn Mode, và Untimed không có thanh thời gian. Xem [mode.md](mode.md).
- Chữ dùng tiếng Việt. Thông báo hiện trong game thay cho hộp thoại của Windows.
- Cửa sổ đổi được cỡ, và F11 bật toàn màn hình. Hình được phóng to vừa khung, giữ đúng tỉ lệ.
- Không có menu. Phím và dòng hướng dẫn ở màn hình tiêu đề thay cho nó.
- Khung đỏ vàng luôn theo con trỏ. Trong Original, khung biến mất sau mỗi lần thử ghép cho đến khi chuột di chuyển.
- Alpha của Tile được lấy ngưỡng, xem [assets.md](../re/assets.md).
