# Bản iOS build bằng Command Line Tools và SDK iOS 15.5

Trạng thái: đã chấp nhận.

Rewrite chạy thêm trên iOS từ 9.3.5, gồm armv7 và arm64, từ cùng mã nguồn với bản Windows. Thiết bị được cam kết là iPod touch gen 5 đã jailbreak, dùng armv7. Xcode 14 trở lên không build được armv7, còn Mac dùng để build chạy macOS 15 và không đủ chỗ cho Xcode 13.4.1. Vì vậy ta dùng clang trong Command Line Tools đang có trên Mac, chỉ lấy SDK iOS từ Xcode 13.4.1, và gọi qua CMake chứ không qua `xcodebuild`.

Đã thử ngày 2026-12-17: `ios/build.sh` build được app SDL2 C++17 cho cả hai kiến trúc, và bản armv7 chạy trên iPod touch gen 5, iOS 9.3.5. Bản arm64 chưa được chạy thử.

## Considered Options

- **Cài trọn Xcode 13.4.1 trên Mac**: không đủ ổ đĩa, và chưa rõ có chạy trên macOS 15 không.
- **Theos trên WSL, SDK 9.3**: phương án dự phòng, không cần đến.
- **GitHub Actions**: không chọn, vì các máy macOS của họ có vẻ chỉ còn Xcode mới.

## Consequences

- App được ký giả, nên iPod cần jailbreak và AppSync Unified. Thiết bị không jailbreak phải ký lại bằng Apple ID.
- CI không kiểm tra bản iOS. Phải build trên Mac và thử trên iPod thật.
- SDK là của Apple nên không đưa vào repo.
