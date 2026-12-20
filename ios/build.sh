#!/bin/sh
# Runs on the Mac: builds Kawai.ipa and kawai_install into <work>/out.
# Usage: ios/build.sh <work folder> [--original]. The work folder holds xcode/ (see docs/adr/0006) and venv/
# with cmake and ninja; for --original also original/ and music/.
set -e
source=$(cd "$(dirname "$0")/.." && pwd)
work=$(cd "$1" && pwd)
PATH=$work/venv/bin:$PATH
sdk=$work/xcode/Platforms/iPhoneOS.platform/Developer/SDKs/iPhoneOS15.5.sdk
out=$work/out

for arch in armv7 arm64; do
    cmake -S "$source" -B "$work/build-$arch" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_TOOLCHAIN_FILE="$source/ios/toolchain.cmake" -DKAWAI_IOS_SDK="$sdk" -DKAWAI_IOS_ARCH=$arch
    cmake --build "$work/build-$arch" --target kawai kawai_install
done

rm -rf "$out"
app=$out/Payload/Kawai.app
mkdir -p "$app"
lipo -create "$work"/build-*/kawai.app/kawai -output "$app/kawai"
lipo -create "$work"/build-*/kawai_install -output "$out/kawai_install"
cp "$source/ios/Info.plist" "$source"/ios/*.png "$app"
cp -R "$source/assets" "$app/assets"
# Only for the owner's own device, see docs/adr/0003.
if [ "$2" = --original ]; then
    cp -R "$work/original" "$app/original"
    rm "$app"/original/music/*.mid
    cp "$work"/music/*.flac "$app/original/music"  # made with ios/render_midi.c
fi
printf 'APPL????' > "$app/PkgInfo"
# iOS 9 only knows SHA-1.
codesign --force --sign - --digest-algorithm=sha1,sha256 --timestamp=none "$app"
codesign --force --sign - --digest-algorithm=sha1,sha256 --timestamp=none \
    --entitlements "$source/ios/install.entitlements" "$out/kawai_install"
(cd "$out" && zip -qry Kawai.ipa Payload)
