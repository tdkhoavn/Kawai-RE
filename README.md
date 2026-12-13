# Kawai-RE

Dịch ngược `D4s.exe` v1.02 (KAWAI連連看2) để nghiên cứu logic game, rồi viết lại bằng C++17 và SDL2. Dự án phục vụ nghiên cứu cá nhân.

Repo này **không chứa** file exe gốc hay tài nguyên của game. Bạn phải tự có `D4s.exe`, và nên để nó bên ngoài thư mục này.

## Trạng thái

- [x] Unpack, đọc cấu trúc VB5 và tách tài nguyên
- [ ] Stage 1: dịch ngược, đặc tả, lõi C++, giao diện SDL2, đối chiếu
- [ ] Các Stage còn lại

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

## Dùng với Ghidra

1. Import `extracted/analysis/D4s.unpacked.exe`.
2. Chạy script có sẵn `ImportSymbolsScript.py`, chọn `symbols.txt`.

## Tài liệu

- [GLOSSARY.md](GLOSSARY.md): thuật ngữ
- [docs/adr/](docs/adr/): các quyết định và lý do
- [docs/re/](docs/re/): ghi chú về cấu trúc bên trong của Original
- [docs/spec/](docs/spec/): đặc tả hành vi mà Rewrite tuân theo
