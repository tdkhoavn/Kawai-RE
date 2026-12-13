# Form_Main

Địa chỉ của cả 40 method nằm trong `symbols.txt`, và mã máy có chú thích nằm trong `asm/`, đều do `python -m kawai_tools analyze` sinh ra. Method không tên thứ N nằm ở offset `0x6F8 + 4N` trong vtable của form.

## Biến toàn cục

| Địa chỉ | Kiểu | Tên đặt | Ý nghĩa |
|---|---|---|---|
| `0x4B6044` | con trỏ | `board` | Mảng 18×11, mỗi ô 3 `Integer`: `present` (-1 hoặc 0), `sprite`, `kind` |
| `0x4B6058`, `5C` | Single | `first` | Ô chọn thứ nhất, -1 nếu chưa chọn |
| `0x4B6060`, `64` | Single | `second` | Ô chọn thứ hai |
| `0x4B6068`, `6C` | Single | `hover` | Ô dưới con trỏ chuột |
| `0x4B6070` | Integer | `faceColor` | Màu mặt Tile, 0–5 |
| `0x4B6078` | Integer | `remaining` | Số Tile còn lại |
| `0x4B6084` | Single | `elapsed` | Thời gian đã chơi trong Stage, mili giây |
| `0x4B6088` | Single | `score` | Điểm |
| `0x4B6090`, `94` | Single | `originX`, `originY` | Góc của Board trên màn hình |
| `0x4B6098` | Boolean | `stageRunning` | Đang chơi một Stage |
| `0x4B609A` | Boolean | `gameOver` | Ván đã kết thúc |
| `0x4B609E` | Integer | `outcome` | 0 không có gì, 1 hết Tile, 2 hết nước đi, 3 hết giờ |
| `0x4B60A8` | Integer | `stage` | Stage hiện tại, từ 0 |
| `0x4B60AA` | Integer | `lives` | Số lượt xếp lại còn lại |
| `0x4B60B0` | Integer | `linkSegments` | Số đoạn của Link, 1–3 |
| `0x4B60B4`–`D0` | Single | `linkPoints` | Tối đa 4 điểm (x, y) |
| `0x4B60D4`–`E0` | Single | `hint` | Cặp mà `HasMove` tìm thấy. Không nơi nào đọc lại |
| `0x4B60E4` | Single | `timeLimit` | Giới hạn thời gian, giây. Luôn là 600 |
| `0x4B60F0` | Boolean | `soundOn` | Bật âm thanh |

## Method

| # | Địa chỉ | Tên đặt | Việc làm |
|---|---|---|---|
| 0 | `0x4A7D00` | `InitLayout` | Đặt cửa sổ 768×550, tính `originX`, `originY` |
| 1 | `0x4A8730` | `SetupStage` | Chọn màu, chia 144 Tile, vẽ nền |
| 2 | `0x4A9090` | `ResetSelection` | Đặt `first`, `second`, `hover` về -1 |
| 3 | `0x4A90C0` | `Shuffle` | Xáo các Tile còn lại |
| 4–9 | `0x4A94C0`–`0x4AA500` | `ShiftTiles1`–`6` | Dồn Tile của Stage index 1–6 |
| 10 | `0x4AABB0` | `Draw` | Vẽ cả màn chơi |
| 11 | `0x4AC3F0` | `DrawLink` | Vẽ Link rồi chờ 200 ms |
| 12 | `0x4AE040` | `DrawTitle` | Vẽ màn hình tiêu đề |
| 13 | `0x4AE590` | `HasMove` | Còn cặp nào nối được không |
| 14 | `0x4AE7C0` | `FindLink` | Đổi thứ tự hai ô rồi gọi một trong bốn hàm dưới |
| 15 | `0x4AE890` | `FindLinkVertical` | Hai ô cùng cột |
| 16 | `0x4AEC10` | `FindLinkHorizontal` | Hai ô cùng hàng |
| 17, 18 | `0x4AEF60`, `0x4AF920` | `FindLinkDown`, `FindLinkUp` | Khác cả hàng lẫn cột. Hai hàm giống nhau, chỉ lật trục dọc |
| 19 | `0x4B02E0` | `RunGame` | Vòng lặp của cả ván |
| 20 | `0x4B0720` | `Update` | Xử lý cặp vừa chọn |
| 21 | `0x4B0AF0` | `StageCleared` | Qua Stage hoặc phá đảo |
| 22 | `0x4B10C0` | `NoMoves` | Trừ lượt và xáo lại, hoặc thua |
| 23 | `0x4B12F0` | `TimeUp` | Hết giờ |
| 24 | `0x4B1630` | `CreateRecordFile` | Tạo file Record trống |
| 25 | `0x4B1840` | `QualifiesForRecord` | Điểm có hơn hạng 10 không |
| 38 | `0x4B3040` | `PlayMidi` | Mở và phát file MIDI bằng MCI |

## Mã giả

```vb
Sub RunGame()                                   ' 0x4B02E0
    stage = 0: score = 0: lives = 10: timeLimit = 600: gameOver = False
    Do
        SetupStage
        Do: Shuffle: DoEvents: Loop Until HasMove()
        Draw
        Pic_Show.Enabled = True
        outcome = 0: elapsed = 0: last = GetTickCount()
        Do
            Wait 30                             ' 0x4B38B0, có DoEvents
            now = GetTickCount()
            elapsed = elapsed + now - last: last = now
            Update
            Draw
            If elapsed >= timeLimit * 1000 Then outcome = 3
            Select Case outcome
                Case 1: PlaySound 205: StageCleared
                Case 2: PlaySound 206: NoMoves
                Case 3: PlaySound 204: TimeUp
            End Select
            DoEvents
        Loop Until Not stageRunning Or gameOver
        DoEvents
    Loop Until gameOver
    Pic_Show.Enabled = False
    DrawTitle
End Sub

Sub SetupStage()                                ' 0x4A8730
    stageRunning = True
    ResetSelection
    faceColor = (Int(Rnd * 5) + faceColor + 1) Mod 6
    remaining = 144
    For i = 0 To 143
        tiles(i).present = True
        tiles(i).kind = i \ 4
        tiles(i).sprite = IIf(i < 136, i \ 4, i - 102)
    Next
    ' Xếp tiles theo hàng vào cột 1..16, hàng 1..9. Viền ngoài để trống.
End Sub

Sub Shuffle()                                   ' 0x4A90C0
    ' list(0..n-1) = các ô có Tile, đọc theo hàng
    For pass = 0 To 79
        For i = 0 To n - 1
            j = Int(Rnd * (n - 1))              ' không bao giờ bằng n - 1
            Swap list(j), list(i)
        Next
    Next
    ' Ghi list trở lại đúng các vị trí đó
End Sub

Sub Update()                                    ' 0x4B0720
    If second.x <= 0 Then Exit Sub
    If kind(first) = kind(second) And FindLink(first, second) Then
        PlaySound 203
        DrawLink                                ' chờ 200 ms, khóa chuột
        present(first) = False: present(second) = False
        ResetSelection
        ShiftTiles stage
        score = score + 20
        remaining = remaining - 2
        If remaining < 1 Then
            outcome = 1
        ElseIf Not HasMove() Then
            outcome = 2
        End If
    Else
        PlaySound 204
    End If
    ResetSelection
End Sub

Sub StageCleared()                              ' 0x4B0AF0
    stage = stage + 1: lives = lives + 1
    bonus = CInt(timeLimit - CLng(elapsed) \ 1000)
    If stage <= 6 Then
        score = score + bonus
        MsgBox "過關成功，請進入第 " & stage + 1 & " 關。" & vbCrLf & _
               "剩餘時間能量可以獲得 " & bonus & " 分", 48, "成功"
    Else
        score = score + bonus + lives * 50
        MsgBox "真是厲害!!恭喜完成所有關卡。" & vbCrLf & _
               "剩餘時間及生命能量可以獲得 " & bonus & " 分" & vbCrLf & _
               "累計總得分為 " & score & " 分", 48, "恭喜破關"
        gameOver = True
        If QualifiesForRecord(score) Then Form_Table.Show vbModal
    End If
    stageRunning = False: outcome = 0
End Sub

Sub NoMoves()                                   ' 0x4B10C0
    lives = lives - 1
    If lives < 0 Then
        MsgBox "已無牌可消除，遊戲結束。", 48, "殘局"
        gameOver = True
        If QualifiesForRecord(score) Then Form_Table.Show vbModal
    Else
        Do: Shuffle: DoEvents: Loop Until HasMove()
    End If
    outcome = 0
End Sub

Sub TimeUp()                                    ' 0x4B12F0
    bonus = lives * 50
    score = score + bonus
    MsgBox "時間能量用盡，遊戲結束。" & vbCrLf & _
           "剩餘生命能量可以獲得 " & bonus & " 分" & vbCrLf & _
           "累計總得分為 " & score & " 分", 48, "殘局"
    gameOver = True
    If QualifiesForRecord(score) Then Form_Table.Show vbModal
    outcome = 0
End Sub
```

## Chuột (`0x4B2B60`, `0x4B2E90`)

- Tọa độ trừ `originX`, `originY`. Chỉ nhận khi `0 < x < 720` và `0 < y < 550`. Ô là `(CLng(x) \ 40, CLng(y) \ 50)`.
- Nút trái trên ô có Tile: nếu chưa có `first` thì đặt `first`, phát âm thanh 202 và vẽ lại ngay. Nếu đã có `first` mà chưa có `second`, và ô khác `first`, thì đặt `second`.
- Nút khác: nếu đã có `first` thì bỏ cả hai lựa chọn, phát âm thanh 201.
- Di chuột: `hover` là ô có Tile dưới con trỏ, ngược lại là -1.

## Vẽ (`0x4AABB0`)

Vẽ lên `Pic_Buffer` rồi chép sang `Pic_Show`. `originX = (768 - 726) \ 2 = 21`, `originY = (550 - 550) \ 2 + 6 = 6`.

| Phần | Vị trí | Nguồn trong `Pic_Data` |
|---|---|---|
| Biểu tượng lượt, chỉ khi `lives > 0` | (15, 10), 20×30 | (0, 25) |
| Chữ số thứ i của `lives`, chỉ khi `lives > 0` | (25 + 15i, 10), 15×25 | (15 × số, 0) |
| Khung thanh thời gian, `QBColor(14)` | (232, 6)–(535, 24) | |
| Thanh thời gian, rộng `CLng(còn lại / 600 * 300)` | (234, 8), cao 15 | (20, 25) |
| Chữ số thứ i của `score` | (668 + 15i, 10), 15×25 | (15 × số, 0) |

Chỉ số i bắt đầu từ 1. "Còn lại" là `CLng(timeLimit - CLng(elapsed) \ 1000)`.

Tile được vẽ theo từng hàng, mỗi ô tại `(originX + 40x, originY + 50y)`: mặt Tile 46×56 rồi hình 40×50, cùng góc trên trái. Ô `first` dùng hàng mặt `selected`. Ô `hover` có thêm ba khung chữ nhật, thụt vào 1, 2, 3 điểm ảnh, màu `QBColor` 12, 14, 12.

`DrawLink` vẽ cả hai ô đã chọn bằng mặt `selected`, không vẽ `hover`. Link nối tâm các ô, vẽ ba lượt: nét 6 màu 15, nét 4 màu 12, nét 2 màu 14.

## Khởi động (`Form_Load`, `0x4B1A10`)

Nếu game đang chạy sẵn thì thoát. File Record là `<thư mục Windows>\d4s.hst`, được tạo nếu chưa có. `Randomize Timer` chỉ được gọi một lần ở đây, với `Timer` ép về Single.
