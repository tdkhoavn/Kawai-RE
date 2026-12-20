# Không chứa tài sản gốc trong repo và bản build

Hình trong Original là Pokémon (bản quyền Nintendo), nên repo và bản build không chứa file exe gốc hay tài nguyên tách ra từ nó. Người dùng tự cung cấp `D4s.exe`, chạy `kawai_tools extract`, và Rewrite đọc thư mục kết quả lúc chạy. Repo chỉ kèm một bộ hình thay thế tự vẽ, cùng định dạng thư mục, để game chạy được ngay.

## Consequences

File đầu vào nằm ngoài cây mã nguồn. `.gitignore` chỉ là lớp chặn thứ hai. Rewrite không bao giờ đọc trực tiếp file exe.

## Ngoại lệ: bản iOS tự dùng

App iOS không tiện đọc thư mục ngoài như bản Windows, nên chủ dự án được build trên máy riêng một bản iOS nhúng sẵn thư mục `original`, chỉ để cài lên thiết bị của mình. Mặc định bản iOS vẫn dùng hình thay thế. Bản có tài nguyên gốc không được đưa lên Git, GitHub Actions hay cho người khác: repo công khai nên file do Actions tạo ra người ngoài cũng có thể tải.
