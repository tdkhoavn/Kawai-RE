# SDL2 và MinGW mingw64 link tĩnh

Rewrite phải chạy được trên Windows 7 64-bit, nên dùng SDL2 2.30.x và toolchain MSYS2 `mingw64` (msvcrt), link tĩnh libstdc++ và libgcc.

## Considered Options

- **SDL3**: không chọn, vì yêu cầu hỗ trợ Windows 7 là ưu tiên.
- **MSYS2 `ucrt64`**: không chọn, vì Windows 7 không có sẵn UCRT, người dùng phải cài thêm bản cập nhật.

## Consequences

Windows là mục tiêu chính. Bản iOS được thêm sau, xem [ADR 0006](0006-ios-without-xcode.md). Code game không gọi Win32 API trực tiếp, nên vẫn có thể đưa sang nền tảng khác sau này, nhưng không cam kết hỗ trợ Linux.
