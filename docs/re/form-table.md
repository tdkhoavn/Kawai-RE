# Form_Table và file Record

Form này vừa hiện Record, vừa nhận tên người chơi. Mã máy có chú thích nằm trong `asm/`, xem [form-main.md](form-main.md).

## Biến

| Địa chỉ | Kiểu | Tên đặt | Ý nghĩa |
|---|---|---|---|
| `0x4B607C` | String | `recordPath` | `<thư mục Windows>\d4s.hst` |
| `0x4B6080` | String | `playerName` | Tên dùng gần nhất. `Form_Load` của `Form_Main` đặt là `Player` |
| `0x4B609C` | Integer | `newResult` | -1 nếu vừa có kết quả lọt vào Record, 0 nếu chỉ xem |
| form `+0x34` | Integer | `newRow` | Dòng của kết quả mới, từ 0 |
| form `+0x38` | String | `lastText` | Nội dung ô tên trước lần gõ phím cuối |

## Method

| Địa chỉ | Tên đặt | Việc làm |
|---|---|---|
| `0x4B3570` | `EncodeName` | Mã hóa tên |
| `0x4B3710` | `DecodeName` | Giải mã tên |
| `0x4B3990` | `ShowRecord` | Đọc file và hiện bảng |
| `0x4B3E90` | `AddResult` | Chèn kết quả mới, hiện bảng, ghi file |
| `0x4B46D0` | `AnsiLength` | Số byte của chuỗi trong code page của Windows |
| `0x4B47A0` | `Cmd_OK_Click` | Đóng form |
| `0x4B4880` | `Form_Load` | Điền `playerName` vào ô tên, rồi gọi `AddResult` hoặc `ShowRecord` theo `newResult` |
| `0x4B49E0` | `Form_QueryUnload` | Nếu `newResult`: đọc lại file, đổi tên ở `newRow` thành `playerName`, ghi file |
| `0x4B4DB0` | `Text_Name_Change` | Giới hạn 8 byte, cập nhật `playerName` và dòng của bảng |
| `0x4B51E0` | `Text_Name_KeyPress` | Nhớ `lastText`. Enter thì đóng form |

## File `d4s.hst`

File mở ở chế độ Binary, gồm 10 dòng liền nhau, mỗi dòng 12 byte, tổng cộng 120 byte:

| Offset | Kích thước | Nội dung |
|---|---|---|
| 0 | 8 | Tên đã mã hóa, theo code page của Windows, thêm dấu cách cho đủ 8 byte |
| 8 | 4 | Điểm, kiểu Single. 0 là dòng trống |

Trong bộ nhớ tên là `String * 8`, dài 16 byte. Runtime đổi nó bằng `WideCharToMultiByte` với bộ đệm đúng 8 byte (`0x7419E9F2` trong `MSVBVM50.DLL` của máy phân tích), nên trên đĩa chỉ còn 8 byte. Một file thật, ghi bởi Original trên Windows 11, dài đúng 120 byte và có 10 dòng trống theo bố cục này. Một file thật trên Windows 7 có các tên `Player` và `Player1` giải mã đúng theo cách dưới đây.

```vb
Function EncodeName(s)                          ' 0x4B3570
    s = RTrim(s)
    For i = 1 To Len(s)
        Mid(s, i) = Chr(Asc(Mid(s, i, 1)) + i)  ' DecodeName thì trừ i
    Next
    EncodeName = s
End Function
```

`Asc` và `Chr` coi một chữ Big5 hai byte là một ký tự, nên i đếm theo ký tự, không theo byte. Cộng i vào byte sau có thể tạo ra mã Big5 không tồn tại; khi đó tên bị hỏng ngay lúc ghi.

```vb
Sub AddResult()                                 ' 0x4B3E90
    ' On Error: thoát
    rows = đọc file, giải mã tên
    If Not score > rows(9).score Then Exit Sub
    rows(9).name = playerName: rows(9).score = score
    newRow = 9
    For i = 9 To 1 Step -1
        If rows(i).score > rows(i - 1).score Then
            Swap rows(i), rows(i - 1)
            newRow = i - 1
        End If
    Next
    ' Hiện bảng. Tên ở dòng newRow màu vàng, mọi ô khác màu trắng. Điểm 0 thì để trống.
    ghi file, mã hóa tên
End Sub
```
