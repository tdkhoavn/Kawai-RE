# Cấu trúc VB5 trong Original

Các offset dưới đây được suy ra từ chính Original và được `tools/kawai_tools/vb5.py` sử dụng. Địa chỉ là địa chỉ ảo, image base `0x400000`.

## Tổng quan

| Mục | Giá trị |
|---|---|
| SHA-256 của `D4s.exe` | `72c8a9882badac35faf618e40b751d4c11d1f1cdf935fb94043c41afdba64c7a` |
| Packer | ASPack |
| Điểm vào gốc (OEP) | `0x401638`: `push 0x48C668`, rồi gọi runtime |
| Kiểu biên dịch | Native code, không phải P-code |
| Vùng code | `0x4A7CF0`–`0x4B5D20` |
| Runtime | `MSVBVM50.DLL`, 108 hàm import; DLL ngôn ngữ `vb5cht.dll` |
| Mã hóa chuỗi | Big5 (cp950) |

## Object

| # | Tên | Loại | Số method | Vùng code |
|---|---|---|---|---|
| 0 | `Form_Main` | form | 40 | `0x4A7D00`–`0x4B31F0` |
| 1 | `Mainbas` | module | 12 | `0x4B3570`, `0x4B3710`, `0x4B38B0` |
| 2 | `Form_Table` | form | 9 | `0x4B3990`–`0x4B51E0` |
| 3 | `BasWave` | module | 6 | `0x4B5330`, `0x4B55A0` |
| 4 | `Form_Explain` | form | 1 | `0x4B5740` |
| 5 | `Form_Author` | form | 1 | `0x4B5A30` |

Cột "Vùng code" ghi địa chỉ bắt đầu hàm. Trình biên dịch xếp code theo thứ tự object, nên hàm nằm giữa hai form được gán cho module ở giữa. Đây là suy luận, không phải dữ liệu ghi trong file.

Số method của module lớn hơn số hàm tìm thấy. Một phần có thể là các câu `Declare`, chưa xác minh.

## Header và bảng

| Cấu trúc | Offset | Nội dung |
|---|---|---|
| VBHeader `0x48C668` | `+0x06` | Tên DLL ngôn ngữ |
| | `+0x30` | → ProjectInfo |
| | `+0x44` | Số form (word) |
| | `+0x4C` | → bảng form |
| | `+0x5C`, `+0x64` | Offset tới tên exe và tên project, tính từ header |
| ProjectInfo | `+0x04` | → ObjectTable |
| | `+0x0C`, `+0x10` | Đầu và cuối vùng code |
| | `+0x20` | Khác 0 nếu là native code |
| | `+0x234`, `+0x238` | → danh sách external, số phần tử |
| ObjectTable | `+0x2A` | Số object (word) |
| | `+0x30` | → mảng descriptor, mỗi phần tử `0x30` byte |
| Descriptor | `+0x00` | → ObjectInfo |
| | `+0x18` | → tên |
| | `+0x1C`, `+0x20` | Số method, → mảng con trỏ tên |
| | `+0x28` | Loại: `0x18083` là form, `0x18001` là module |
| ObjectInfo (form) | `+0x58`, `+0x5C` | Số control, → mảng control (`0x28` byte) |
| | `+0x60`, `+0x68` | Số slot (word), → mảng slot |
| Control | `+0x02` | Số sự kiện (word) |
| | `+0x0C` | Id (word), `0xFFFF` là chính form |
| | `+0x18` | → bảng sự kiện, con trỏ bắt đầu từ `+0x18` |
| | `+0x20` | → tên |
| Mục trong bảng form | `+0x00` | Kích thước mục |
| | `+0x24` | Số thứ tự object |
| | `+0x40`, `+0x48` | Kích thước, → dữ liệu form |

## Slot và sự kiện

Mỗi slot là một lệnh `jmp` tới code của method. Con trỏ trong bảng sự kiện trỏ vào 8 byte trước slot, tại lệnh `sub dword [esp+4], <offset>`, rồi chạy tiếp vào `jmp`.

## External

Mỗi phần tử là cặp (loại, con trỏ). Loại 7 là câu `Declare`: `+0x00` → tên DLL, `+0x04` → tên hàm, `+0x10` là stub mà code gọi tới. Có 11 hàm thuộc `winmm`, `gdi32`, `shell32`, `kernel32` và `user32`.
