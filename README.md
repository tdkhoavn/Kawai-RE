# Kawai-RE

Dịch ngược `D4s.exe` v1.02 (KAWAI連連看2) để nghiên cứu logic game, rồi viết lại bằng C++17 và SDL2. Dự án phục vụ nghiên cứu cá nhân.

Repo này **không chứa** file exe gốc hay tài nguyên của game. Bạn phải tự có `D4s.exe`, và nên để nó bên ngoài thư mục này.

## Trạng thái

- [x] Unpack, đọc cấu trúc VB5 và tách tài nguyên
- [x] Luật của cả 7 Stage: dịch ngược, đặc tả, lõi C++ có test đối chiếu với code gốc
- [x] Giao diện SDL2: chơi được từ đầu đến cuối
- [x] Record, gồm cả nhập tên và lấy lại Record của bản gốc
- [x] So sánh với Original trên Windows 7: [kết quả](docs/comparison.md)

## Build và chơi

Cần MSYS2 với các gói `mingw-w64-x86_64-gcc`, `mingw-w64-x86_64-cmake` và `mingw-w64-x86_64-ninja`. Chạy trong cửa sổ "MSYS2 MINGW64". Lần đầu CMake sẽ tải SDL2, nên cần mạng.

```sh
cmake --preset mingw64
cmake --build --preset mingw64
ctest --preset mingw64
build/kawai.exe
```

Ở màn hình tiêu đề, dùng phím mũi tên hoặc chuột để chọn chế độ:

- **Cổ điển**: đúng luật của bản gốc, mỗi Stage 10 phút. Chỉ chế độ này được tính kỷ lục.
- **Tự chọn thời gian**: đặt 1–60 phút cho mỗi Stage.
- **Không giới hạn thời gian**: chỉ thua khi hết nước đi và hết lượt xếp lại.

Chi tiết: [docs/spec/mode.md](docs/spec/mode.md).

Game dùng bộ hình thay thế trong `assets/placeholder`. Để dùng hình gốc, tách tài nguyên vào thư mục `original` cạnh file exe:

```sh
.venv/Scripts/python -m kawai_tools extract <D4s.exe> build/original
```

Đừng đưa thư mục `original` cho người khác, vì hình trong đó có bản quyền.

File `kawai.ini` cạnh file exe là tùy chọn, mỗi dòng có dạng `khóa = giá trị`:

| Khóa | Mặc định | Ý nghĩa |
|---|---|---|
| `assets` | tự chọn | Thư mục tài nguyên |
| `seed` | theo giờ | Trạng thái đầu của `Rnd`, 0–16777215. Cùng seed thì cùng các Board |
| `mode` | `classic` | Chế độ được chọn sẵn khi mở game: `classic`, `customTime` hoặc `untimed` |
| `minutes` | `10` | Số phút mỗi Stage của `customTime`, 1–60. Mặc định là 6 khi `touch = true` |
| `sound`, `music` | `true` | Bật âm thanh, nhạc |
| `name` | `Player` | Tên điền sẵn khi vào kỷ lục |
| `touch` | `false` | Giao diện cảm ứng và Board 12×7 của [bản iOS](docs/spec/ios.md), để thử trên Windows |
| `clearBeatsTimeUp`, `fullBonusInMessage` | `false` | Sửa các [Quirk](docs/spec/gameplay.md#quirk) |

Có thể dùng `--assets <thư mục>` và `--seed <số>` trên dòng lệnh thay cho file này.

Kết quả được lưu trong `record.txt` cạnh file exe. Nếu bạn có Record của bản gốc ở máy khác, hãy chép `d4s.hst` vào cạnh file exe trước lần chạy đầu. Chi tiết: [docs/spec/record.md](docs/spec/record.md).

## Bản iOS

Chạy từ iOS 9.3.5, đã thử trên iPod touch gen 5 đã jailbreak và có AppSync Unified. Cách build không cần cài Xcode, xem [ADR 0006](docs/adr/0006-ios-without-xcode.md). Trên máy Mac, chuẩn bị một thư mục làm việc gồm `xcode/` (SDK iOS lấy từ Xcode 13.4.1) và `venv/` (có `cmake` và `ninja`), rồi chạy:

```sh
sh ios/build.sh <thư mục làm việc>
```

Kết quả nằm trong `out/`: `Kawai.ipa`, và `kawai_install` để cài nó khi chạy trên thiết bị. Khác biệt so với bản Windows: [docs/spec/ios.md](docs/spec/ios.md).

## Công cụ Python

Cần Python 3.11 trở lên.

```sh
python -m venv .venv
.venv/Scripts/python -m pip install -e "tools[dev]"

# Hình, âm thanh, MIDI và từng Tile
.venv/Scripts/python -m kawai_tools extract <D4s.exe> extracted/assets

# PE đã unpack, danh sách symbol và cấu trúc VB (JSON)
.venv/Scripts/python -m kawai_tools analyze <D4s.exe> extracted/analysis
```

Công cụ chỉ nhận đúng bản v1.02, kiểm tra bằng SHA-256. Thêm `--force` trước tên lệnh để thử với file khác.

Chạy test, trong đó `KAWAI_EXE` là đường dẫn tới file gốc. Nếu không đặt biến này, các test cần file gốc sẽ được bỏ qua.

```sh
KAWAI_EXE=<D4s.exe> .venv/Scripts/python -m pytest tools
```

GitHub Actions build game và chạy cả hai bộ test cho mỗi PR, nhưng không có file gốc nên luôn bỏ qua các test đó. Hãy tự chạy chúng khi sửa công cụ.

Tạo lại dữ liệu chuẩn cho test C++ bằng cách chạy code của Original trên máy ảo CPU, mất khoảng 3 phút:

```sh
.venv/Scripts/python -m kawai_tools golden <D4s.exe> tests/data/original_board.txt
```

## Dùng với Ghidra

1. Import `extracted/analysis/D4s.unpacked.exe`.
2. Chạy script có sẵn `ImportSymbolsScript.py`, chọn `symbols.txt`.

## Tài liệu

- [GLOSSARY.md](GLOSSARY.md): thuật ngữ
- [docs/adr/](docs/adr/): các quyết định và lý do
- [docs/re/](docs/re/): ghi chú về cấu trúc bên trong của Original
- [docs/spec/](docs/spec/): đặc tả hành vi mà Rewrite tuân theo

## Giấy phép

Mã nguồn, tài liệu và bộ hình, âm thanh thay thế trong repo dùng [giấy phép MIT](LICENSE). Font Noto Sans dùng [giấy phép OFL](assets/fonts/OFL.txt).

Giấy phép này không áp dụng cho game gốc KAWAI連連看2 và tài nguyên của nó. Chúng thuộc về chủ sở hữu tương ứng và không có trong repo.
