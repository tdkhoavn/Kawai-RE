# Luật chơi

Đây là luật của Original và của bản Windows. Bản iOS có Board nhỏ hơn, thời gian Classic ngắn hơn và ít lượt xếp lại hơn, xem [ios.md](ios.md).

Nguồn của mọi mục là [docs/re/form-main.md](../re/form-main.md), trừ khi ghi khác. Phần đánh dấu 🔬 đã được đối chiếu tự động: `kawai_tools golden` chạy chính code của Original trên máy ảo CPU, và test của Rewrite so với kết quả đó (`tests/data/original_board.txt`). Phần lớn các mục khác đã được so với Original chạy trên Windows 7, xem kết quả trong [docs/comparison.md](../comparison.md).

## Board

- Board rộng 18 cột, cao 11 hàng. Tile chỉ nằm ở cột 1–16 và hàng 1–9. Viền ngoài luôn trống, và Link được đi qua viền.
- Mỗi Stage bắt đầu với 144 Tile, gồm 36 loại, mỗi loại 4 Tile.
- Hai Tile ghép được với nhau khi cùng **loại**, không phải khi cùng hình. Loại 0–33 dùng hình cùng số. Loại 34 gồm hình 34–37 và loại 35 gồm hình 38–41, giống các quân hoa và mùa trong mạt chược. Trong bộ hình gốc, bốn hình của mỗi nhóm trông như nhau.

## Chia và xáo Tile

1. Chọn màu mặt Tile: `(Int(Rnd * 5) + màu cũ + 1) Mod 6`. Màu mới luôn khác màu cũ. Màu ban đầu là 0 khi mở game, và được giữ qua các ván.
2. Xếp Tile theo thứ tự loại, từng hàng một.
3. Xáo 🔬: lập danh sách n Tile còn lại theo hàng. Lặp 80 lượt; trong mỗi lượt, với i từ 0 đến n-1, đổi chỗ Tile i với Tile `Int(Rnd * (n - 1))`. Vị trí trống không thay đổi.
4. Nếu không có nước đi, lặp lại bước 3.

Cùng một trạng thái `Rnd` thì cho cùng một Board. Xem [vb-random.md](../re/vb-random.md).

## Link 🔬

Link nối hai Tile bằng tối đa 3 đoạn thẳng, tức tối đa 2 chỗ rẽ, qua các ô trống. Nếu có nhiều Link, game chọn cái đầu tiên theo thứ tự cố định dưới đây, không nhất thiết là ngắn nhất.

Gọi ô có cột nhỏ hơn là A và ô kia là B. Nếu cùng cột, A là ô có hàng nhỏ hơn. Link luôn được vẽ từ A đến B.

**Cùng cột**
1. Đi thẳng.
2. Đi vòng qua cột c, thử từ cột ngay bên trái A về 0, rồi từ cột ngay bên phải đến 17.

**Cùng hàng**
1. Đi thẳng.
2. Đi vòng qua hàng r, thử từ hàng ngay phía trên về 0, rồi từ hàng ngay phía dưới đến 10.

**Khác hàng và khác cột**
1. Ngang rồi dọc, rẽ tại (cột B, hàng A).
2. Dọc rồi ngang, rẽ tại (cột A, hàng B).
3. Ngang, dọc, ngang qua cột c nằm giữa A và B, từ trái sang phải.
4. Dọc, ngang, dọc qua hàng r nằm giữa A và B, từ trên xuống dưới.
5. Dọc, ngang, dọc qua hàng r phía trên cả hai, từ gần ra xa.
6. Như trên, với r phía dưới cả hai, từ gần ra xa.
7. Ngang, dọc, ngang qua cột c bên trái A, từ gần ra xa.
8. Như trên, với c bên phải B, từ gần ra xa.

## Chọn Tile

- Bấm chuột trái vào một Tile để chọn. Bấm vào Tile thứ hai khác Tile đầu để thử ghép. Bấm lại Tile đầu thì không có gì xảy ra.
- Bấm chuột phải hoặc giữa để bỏ chọn.
- Cặp vừa chọn được xử lý ở nhịp kế tiếp, không phải ngay lúc bấm. Game chạy một nhịp mỗi khoảng 30 ms.
- Ghép sai thì phát âm thanh lỗi và bỏ chọn. Không bị trừ điểm hay thời gian.

## Ghép đúng

1. Phát âm thanh và hiện Link trong 200 ms. Trong lúc đó chuột không có tác dụng.
2. Xóa hai Tile, dồn Tile theo Stage, cộng 20 điểm.
3. Nếu hết Tile thì qua Stage. Nếu còn Tile mà không còn nước đi thì mất một lượt xếp lại.

200 ms này được tính vào thời gian chơi từ nhịp kế tiếp, nên không ảnh hưởng điểm thưởng của Stage vừa xong.

## Dồn Tile theo Stage 🔬

Tile giữ nguyên thứ tự tương đối khi dồn. Viền không bao giờ có Tile.

| Stage | Cách dồn |
|---|---|
| 1 | Không dồn |
| 2 | Mỗi cột dồn lên trên |
| 3 | Mỗi cột dồn xuống dưới |
| 4 | Mỗi hàng dồn sang trái |
| 5 | Mỗi hàng dồn sang phải |
| 6 | Nửa trái (cột 1–8) dồn sang trái, nửa phải (cột 9–16) dồn sang phải |
| 7 | Nửa trái dồn sang phải, nửa phải dồn sang trái, tức là gom vào giữa |

## Lượt xếp lại

- Ván mới có 10 lượt. Qua mỗi Stage được thêm 1 lượt, kể cả Stage 7.
- Khi hết nước đi, game trừ 1 lượt rồi tự xáo lại cho đến khi có nước đi.
- Nếu đang còn 0 lượt mà hết nước đi thì thua. Trường hợp này không có điểm thưởng.

## Thời gian và điểm

- Mỗi Stage có 600 giây, tính lại từ đầu. Các [Mode](mode.md) khác Classic thay đổi giới hạn này.
- Giây còn lại = 600 - số giây tròn đã qua. Mili giây bị bỏ, không làm tròn lên.

| Sự kiện | Điểm |
|---|---|
| Một Pair | 20 |
| Qua một Stage | Số giây còn lại |
| Qua Stage 7 | Số giây còn lại + 50 × số lượt, sau khi đã cộng lượt của Stage 7 |
| Hết giờ | 50 × số lượt |

Hết giờ thì ván kết thúc. Qua Stage 7 cũng kết thúc ván. Cuối ván, nếu điểm **lớn hơn** điểm hạng 10 trong Record thì người chơi được nhập tên. Thoát giữa chừng thì không xét Record. Xem [record.md](record.md).

## Âm thanh và nhạc

| Id | Khi nào |
|---|---|
| 201 | Bỏ chọn |
| 202 | Chọn Tile đầu |
| 203 | Ghép đúng |
| 204 | Ghép sai, hoặc hết giờ |
| 205 | Qua Stage |
| 206 | Hết nước đi |

Nhạc phát liên tục từ khi mở game, luân phiên bài 101 và 102. Original có cả bài 103 nhưng không bao giờ phát.

## Quirk

### Q1: Hết giờ được ưu tiên hơn qua Stage

Hết giờ được kiểm tra sau khi xử lý cặp vừa chọn. Nếu người chơi ghép cặp cuối cùng đúng vào nhịp hết giờ, game báo hết giờ và kết thúc ván, dù Board đã trống.

Cờ sửa: `clearBeatsTimeUp`.

### Q2: Thông báo phá đảo ghi thiếu điểm

Thông báo nói "thời gian và lượt còn lại được N điểm", nhưng N chỉ là phần thời gian. Tổng điểm vẫn cộng đủ cả hai phần.

Cờ sửa: `fullBonusInMessage`.
