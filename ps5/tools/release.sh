#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export LC_ALL=C
input=build/ZeroDroid-PS5.elf
output=build/release/ZeroDroid-PS5.elf
mkdir -p build/release
bash tools/verify.sh "$input"
"$PS5_PAYLOAD_SDK/bin/prospero-strip" --strip-unneeded -o "$output" "$input"
cmp <(readelf -Wl "$input") <(readelf -Wl "$output")
cmp <(readelf -Wd "$input") <(readelf -Wd "$output")
cmp <(readelf -W --dyn-syms "$input") <(readelf -W --dyn-syms "$output")
(
  cd build/release
  sha256sum ZeroDroid-PS5.elf > SHA256SUMS
  sha256sum -c SHA256SUMS
)
