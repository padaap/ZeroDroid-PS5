#!/usr/bin/env bash
# The complete FFmpeg codec registry also links encoders we never use.
set -euo pipefail
cd "$(dirname "$0")/.."
: "${PS5_PAYLOAD_SDK:?Configure PS5_PAYLOAD_SDK}"
prefix="$PWD/build/media"
src="$PWD/build/src"
sdk="$PS5_PAYLOAD_SDK/bin/prospero"
v=ffmpeg-7.1.6
mkdir -p "$src" build/obj-media
if [[ ! -f "$src/$v.tar.xz" ]]; then
  curl --retry 3 -fsSL "https://ffmpeg.org/releases/$v.tar.xz" -o "$src/$v.part"
  mv "$src/$v.part" "$src/$v.tar.xz"
fi
echo "d1406dea139dba8b99409d78222272fe25fe30cc5dad7e11c70874f45e4ed17f  $src/$v.tar.xz" | sha256sum -c -
if [[ ! -d "$src/$v" ]]; then tar -xJf "$src/$v.tar.xz" -C "$src"; fi
cd build/obj-media
"$src/$v/configure" --prefix="$prefix" --enable-cross-compile --arch=x86_64 --target-os=freebsd \
  --cc="$sdk-clang" --cxx="$sdk-clang++" --nm="$sdk-nm" --ar="$sdk-ar" --ranlib="$sdk-ranlib" \
  --strip="$sdk-strip" --pkg-config="$sdk-pkg-config" --enable-static --disable-shared --enable-pic \
  --disable-programs --disable-doc --disable-debug --disable-network --disable-avdevice \
  --disable-avformat --disable-avfilter --disable-swresample --disable-swscale --disable-autodetect \
  --disable-everything --enable-pthreads --enable-decoder=h264 --x86asmexe=nasm
make -j "${JOBS:-3}" install
