#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ ! -f build/host-rtc/lib/libpeer.a ]]; then bash tools/rtc.sh --host; fi
mkdir -p build/check
${HOST_CXX:-g++} -std=c++17 -Ibuild/host-rtc/include tests/rtc.cpp -Lbuild/host-rtc/lib \
  -Wl,--start-group -lpeer -lsrtp2 -lusrsctp -lmbedtls -lmbedx509 -lmbedcrypto -leverest -lp256m \
  -Wl,--end-group -pthread -o build/check/rtc
build/check/rtc
