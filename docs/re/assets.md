# Tài nguyên trong Original

`python -m kawai_tools extract` ghi mọi thứ dưới đây, kèm địa chỉ nguồn trong `manifest.json`.

## Âm thanh và nhạc

Nằm trong resource của PE: WAV loại `CUSTOM` id 201–206, MIDI loại `MIDI` id 101–103. Cách dùng nằm trong [gameplay.md](../spec/gameplay.md#âm-thanh-và-nhạc).

`Form_Load` phát bài 101. Khi bài hiện tại hết, `Timer_PlayMidi` (`0x4B31F0`) tăng id lên 1, và nếu id lớn hơn 102 thì quay về 101. Vì vậy bài 103 không bao giờ được phát.

## Hình trong dữ liệu form

Mỗi hình là: `u32 size+8`, `6C 74 00 00`, `u32 size`, rồi nguyên file gốc.

| Control | Kích thước | Nội dung |
|---|---|---|
| `Form_Main.Pic_MjData` | 360×612 JPEG | Sheet Tile, xem bên dưới |
| `Form_Main.Pic_Data` | 510×240 GIF | Chữ số, chữ `TIME`, tên tác giả, thanh thời gian, con trỏ |
| `Form_Main.Pic_Title` | 500×375 JPEG | Màn hình tiêu đề |
| `Form_Main.Pic_Level(0..6)` | 600×450 JPEG | 7 ảnh nền |
| `Form_Explain` | 640×376 GIF | Hướng dẫn chơi, có luật bằng chữ |
| `Form_Author` | 370×310 JPEG | Thông tin tác giả |
| `Form_Main` | 32×32 ICO | Biểu tượng |

## Sheet Tile

Kích thước lấy từ các lệnh gọi `BitBlt` trong `0x4AABB0` và `0x4AC3F0`.

| Vùng | Vị trí | Ô | Số lượng |
|---|---|---|---|
| Hình Tile | `y = 0` | 40×50, 9 cột | 42 |
| Mask của hình | `y = 250` | 40×50, 9 cột | 42 |
| Mặt Tile thường | `y = 500` | 46×56 | 6 màu, ô thứ 7 là mask |
| Mặt Tile thứ hai | `y = 556` | 46×56 | 6 màu |

- Cột của hình là `index Mod 9`, index bắt đầu từ 0 (`0x4AB41B`–`0x4AB426`).
- Original vẽ mask bằng `SRCAND` (`0x8800C6`), rồi vẽ hình bằng `SRCPAINT` (`0xEE0086`).
- Biến `0x4B6070` chọn màu mặt Tile.
- Hàng mặt thứ hai được đặt tên `selected` trong output. Hàm `Draw` dùng hàng này cho Tile đang chọn.
- Hình 34–37 cùng một loại và 38–41 cùng một loại, xem [gameplay.md](../spec/gameplay.md#board).

Mask được lưu dạng JPEG nên có nhiễu. Khi cắt ra PNG, extractor lấy ngưỡng 128 để có alpha 0 hoặc 255, vì vậy viền có thể lệch nhẹ so với Original. Sheet gốc vẫn được giữ nguyên byte.

## Luật ghi trong `Form_Explain`

Đây là lời của tác giả, cần đối chiếu với code trước khi đưa vào đặc tả:

- Chọn một cặp Tile giống nhau. Link phải tránh các Tile khác và có tối đa 2 chỗ rẽ.
- Phải dọn hết Tile trước khi hết thanh thời gian thì mới qua Stage tiếp theo.
- Khi Board hết nước đi, game tự xếp lại. Ban đầu có 10 lượt, mỗi Stage qua được thêm 1 lượt.
- Kết thúc game, điểm được dùng để xếp hạng trong Record.
- Chuột trái để chọn, chuột phải để hủy.
