#!/usr/bin/env bash
# Cross-compile the transport used by ZeroDroid, without libnx shims.
set -euo pipefail
cd "$(dirname "$0")/.."
toolchain=()
extra=""
variant="host-"
if [[ ${1:-} != --host ]]; then
  : "${PS5_PAYLOAD_SDK:?Configure PS5_PAYLOAD_SDK}"
  toolchain=(-DCMAKE_TOOLCHAIN_FILE="$PS5_PAYLOAD_SDK/toolchain/prospero.cmake"
             -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY)
  extra="-I$PWD/tools/compat -include $PWD/tools/bsd.h"
  variant=""
fi
dir="$PWD/build/src"
prefix="$PWD/build/${variant}rtc"
peer="$dir/libpeer"
mkdir -p "$dir" "$prefix"
rev=9319aa434cb9e893faed0293ba9d2a21eca59c8b
if [[ ! -d "$peer/.git" ]]; then
  git init -q "$peer"
  git -C "$peer" fetch --depth=1 https://github.com/sepfy/libpeer.git "$rev"
  git -C "$peer" checkout -q --detach FETCH_HEAD
fi
test "$(git -C "$peer" rev-parse HEAD)" = "$rev"
git -C "$peer" submodule update --init --depth 1 third_party/libsrtp third_party/usrsctp
patch="$PWD/../switch/deps/patches/libpeer-switch.patch"
if ! git -C "$peer" apply --reverse --check --exclude='third_party/*' "$patch" 2>/dev/null; then
  git -C "$peer" apply --exclude='third_party/*' "$patch"
fi
tls=mbedtls-3.6.8
if [[ ! -f "$dir/$tls.tar.bz2" ]]; then
  curl -fsSL --retry 2 "https://github.com/Mbed-TLS/mbedtls/releases/download/$tls/$tls.tar.bz2" -o "$dir/$tls.tar.bz2"
fi
echo "bc54b818e87f49c0b3281dd85d24adaede0e63b4e822e3fbd49c005a38b9595b  $dir/$tls.tar.bz2" | sha256sum -c -
if [[ ! -d "$dir/$tls" ]]; then
  tar -xjf "$dir/$tls.tar.bz2" -C "$dir"
fi
(
  cd "$dir/$tls"
  for feature in SSL_DTLS_SRTP THREADING_C THREADING_PTHREAD; do
    python3 scripts/config.py set "MBEDTLS_$feature"
  done
)
compile_lib() {
  local name=$1 src=$2
  shift 2
  local obj="$PWD/build/${variant}obj-$name"
  cmake -S "$src" -B "$obj" "${toolchain[@]}" \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$prefix" -DCMAKE_VERBOSE_MAKEFILE=OFF \
    -DBUILD_SHARED_LIBS=OFF "$@"
  cmake --build "$obj" -j "${JOBS:-3}"
  cmake --install "$obj"
}
compile_lib tls "$dir/$tls" -DENABLE_TESTING=OFF -DENABLE_PROGRAMS=OFF -DMBEDTLS_FATAL_WARNINGS=OFF
compile_lib sctp "$peer/third_party/usrsctp" -Dsctp_werror=0 -Dsctp_build_programs=0 \
  -Dsctp_build_shared_lib=0 -Dsctp_debug=0 -Dsctp_inet6=0
compile_lib srtp "$peer/third_party/libsrtp" -DENABLE_MBEDTLS=ON -DTEST_APPS=OFF \
  -DMBEDTLS_INCLUDE_DIRS="$prefix/include" -DMBEDTLS_LIBRARY="$prefix/lib/libmbedtls.a" \
  -DMBEDCRYPTO_LIBRARY="$prefix/lib/libmbedcrypto.a" -DMBEDX509_LIBRARY="$prefix/lib/libmbedx509.a"
compile_lib peer "$peer" -DCMAKE_C_FLAGS="-I$prefix/include $extra -DLOG_LEVEL=0" -DDISABLE_PEER_SIGNALING=ON
