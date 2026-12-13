# `Rnd` và `Randomize` của VB5

Đọc từ `msvbvm50.dll` (ordinal 593 và 594) đi kèm Windows 11.

- Trạng thái là số nguyên 24 bit.
- `Rnd`: `state = (state * 0xFD43FD + 0xC39EC3) And 0xFFFFFF`, trả về `state / 2^24`.
- `Randomize x`: đổi `x` sang Double, lấy 32 bit cao `hi`, tính `m = (hi << 8) Xor (hi >> 8)`, rồi thay bit 8–23 của `state` bằng bit 8–23 của `m`. Bit 0–7 giữ nguyên.
- Trạng thái ban đầu là `0x50000`. Giá trị này là kiến thức phổ biến về VB, chưa đọc được từ DLL. Nó cho số đầu tiên là `0.7055475`, khớp với giá trị quen thuộc của VB.

`Int(Rnd * n)` với `n` nhỏ tính được chính xác bằng số nguyên: `(state * n) >> 24`. Runtime đặt control word x87 là `0x133F` (chính xác 64 bit), và code gốc gọi `Int` ngay trên kết quả của `fmul`, nên tích không bị làm tròn về Single. Nếu bị làm tròn, `Int` sẽ cho kết quả lớn hơn 1 ở một vài trạng thái (52 trong 2^24 trạng thái với `n = 143`).
