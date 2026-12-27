#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
core=../switch/src/core
stream=../switch/src/switch/stream
mkdir -p build/check
if [[ ! -f build/host-rtc/lib/libpeer.a ]]; then bash tools/rtc.sh --host; fi
if [[ -n "${NATIVE_ROOT:-}" ]]; then
  lib="$NATIVE_ROOT/lib/x86_64-linux-gnu"
  export LD_LIBRARY_PATH="$lib:${LD_LIBRARY_PATH:-}"
  cflags="-I$NATIVE_ROOT/include -I$NATIVE_ROOT/include/x86_64-linux-gnu"
  libs="-L$lib -l:libSDL2-2.0.so.0 -lSDL2_image -lSDL2_ttf -l:libavcodec.so.61 -l:libavutil.so.59 -l:libopus.so.0"
else
  packages="sdl2 SDL2_image SDL2_ttf libavcodec libavutil opus"
  cflags="$(pkg-config --cflags $packages)"
  libs="$(pkg-config --libs $packages)"
fi
ffmpeg -loglevel error -f lavfi -i color=red:s=128x72:r=30 -frames:v 1 -pix_fmt yuv420p \
  -c:v libx264 -preset ultrafast -tune zerolatency -f h264 -y build/check/frame.h264
# No real credentials, server requests or sessions. An HTTP double lives in check.cpp.
${HOST_CXX:-g++} -std=c++17 -O1 -Wall -Wextra -Wno-unused-parameter -ffunction-sections \
  -fdata-sections -DZD_PS5 -DZERODROID_VERSION=\"test\" -Isrc -I"$core" -I"$stream" \
  -I../switch/vendor -Ibuild/host-rtc/include $cflags tests/check.cpp src/assets.S \
  "$core/boosteroid_api.cpp" "$core/qrcodegen.cpp" "$stream/video_decoder.cpp" \
  "$stream/audio_jitter.cpp" "$stream/video_jitter.cpp" -Wl,--gc-sections \
  $libs -lcrypto -pthread -o build/check/check
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy build/check/check
if [[ "${1:-}" == --full ]]; then
  bash tests/rtc.sh
  ${HOST_CXX:-g++} -std=c++17 -O1 -DZD_PS5 -DZERODROID_VERSION=\"test\" -Isrc \
    -I"$core" -I"$stream" -I../switch/vendor -Ibuild/host-rtc/include $cflags \
    tests/session.cpp src/assets.S src/main.cpp src/pad.cpp \
    "$core/boosteroid_api.cpp" "$core/qrcodegen.cpp" "$stream/video_decoder.cpp" \
    "$stream/audio_jitter.cpp" "$stream/video_jitter.cpp" "$stream/engine.cpp" \
    "$stream/websocket.cpp" -Wl,--wrap=SDL_RenderPresent -Lbuild/host-rtc/lib \
    -Wl,--start-group -lpeer -lsrtp2 -lusrsctp -lmbedtls -lmbedx509 -lmbedcrypto \
    -leverest -lp256m -Wl,--end-group $libs -lcrypto -lcurl -pthread -o build/check/session
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 15 build/check/session
fi
