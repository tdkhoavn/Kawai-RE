# Unpack bằng giả lập thay vì viết bộ giải nén

`kawai_tools` chạy đoạn stub ASPack của Original trong Unicorn, rồi lấy ảnh bộ nhớ khi stub nhảy tới điểm vào gốc. Cách này không cần chạy file exe trên máy thật và không cần hiểu thuật toán nén của ASPack.

## Considered Options

- **Port bộ unpack ASPack của ClamAV**: không chọn, vì ràng buộc giấy phép GPL và nhiều mã phải bảo trì hơn.
- **Dump bằng x32dbg và Scylla**: chỉ dùng để đối chiếu, vì phải thao tác tay và chạy Original.
