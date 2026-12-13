# Form_Main

Ghi chú ban đầu. Phần lớn method chưa được phân tích.

## Board trong bộ nhớ

Con trỏ dữ liệu nằm ở `0x4B6044`. Đoạn `0x4AB3C0`–`0x4AB426` kiểm tra biên 18 và 11, và tính địa chỉ ô là `(x + y * 18) * 6`. Vậy mỗi ô gồm 3 `Integer`:

| Offset | Nội dung |
|---|---|
| `+0` | Trạng thái. Chỉ vẽ Tile khi bằng `-1` (`True`) |
| `+2` | Index của hình Tile, từ 0 |
| `+4` | Chưa rõ |

Kích thước 18×11 phù hợp với Board 16×9 có thêm viền trống một ô, nhưng chưa xác minh.

## Method

Địa chỉ của cả 40 method nằm trong `symbols.txt` do `python -m kawai_tools analyze` sinh ra.

| Địa chỉ | Ghi chú |
|---|---|
| `0x4AABB0` | Vẽ màn chơi: chữ số, thanh thời gian và Tile |
| `0x4AC3F0` | Cũng vẽ màn chơi, có dùng hàng mặt Tile thứ hai |

## Timer

`Timer_PlayMidi` có giá trị `0x64` (100) trong dữ liệu form, nhiều khả năng là `Interval` tính bằng mili giây.
