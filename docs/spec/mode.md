# Mode

Mode là phần Rewrite thêm vào, Original không có. Luật ở [gameplay.md](gameplay.md) và [record.md](record.md) là luật của Classic. Trang này chỉ ghi những chỗ hai Mode kia khác Classic. Trên iOS, Classic có 360 giây và Custom Time mặc định 6 phút, xem [ios.md](ios.md).

| | Classic | Custom Time | Untimed |
|---|---|---|---|
| Thời gian mỗi Stage | 600 giây | 1–60 phút, mặc định 10 | Không giới hạn |
| Điểm khi qua Stage | Số giây còn lại | Số giây còn lại, không quy đổi | 0 |
| Thanh thời gian | Đầy khi còn 600 giây | Đầy khi còn đủ thời gian đã đặt | Không hiện |
| Vào Record | Có | Không, kể cả khi đặt 10 phút | Không |

- Lượt xếp lại giống nhau ở mọi Mode (trên iOS là 3 lượt ban đầu). Vì vậy Untimed vẫn có thể thua khi hết nước đi và hết lượt.
- Qua Stage 7 ở Untimed vẫn được 50 × số lượt. Đó là điểm thưởng duy nhất, nên thông báo phá đảo ghi đúng số này và [Q2](gameplay.md#q2-thông-báo-phá-đảo-ghi-thiếu-điểm) không áp dụng.

## Chọn Mode

- Chọn ở màn hình tiêu đề: phím ←/→ đổi Mode, vòng lại ở hai đầu. Trong Custom Time, phím ↑/↓ tăng giảm 1 phút và dừng ở hai đầu. Giữ phím thì tiếp tục đổi.
- Bấm chuột trái vào nửa trái hoặc nửa phải của ô Mode hay ô số phút có tác dụng như phím tương ứng. Bấm chỗ khác thì vào chơi.
- Với Mode không vào Record, màn hình tiêu đề ghi "không tính kỷ lục".
- Mode và số phút được nhớ đến khi thoát game. Khi mở game, chúng lấy từ khóa `mode` và `minutes` trong `kawai.ini`, mặc định là Classic và 10 phút.
