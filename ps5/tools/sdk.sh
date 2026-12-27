#!/usr/bin/env bash
# Install compiler wrappers and static PS5 ports under ps5/build only.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/toolchain
cd build/toolchain
fetch_archive() {
  local url=$1 archive=$2 sha=$3
  if [[ ! -f $archive ]]; then
    curl -fsSL --retry 3 "$url" -o "$archive.part"
    echo "$sha  $archive.part" | sha256sum -c -
    mv "$archive.part" "$archive"
  fi
  echo "$sha  $archive" | sha256sum -c -
}
base=https://github.com/ps5-payload-dev
fetch_archive "$base/sdk/releases/download/v0.50/ps5-payload-sdk.zip" sdk.zip \
  2993a69e52fea04a32bf1753318fc60b3f918ab635bdf946870e7d1849557bb2
fetch_archive "$base/pacbrew-repo/releases/download/v0.41.1/ps5-payload-dev.tar.gz" libs.tar.gz \
  e811bc2e4676c5bb7f80a8fe928d2985dce599996a5ca6b54da3e72699287887
unzip -oq sdk.zip
tar -xzf libs.tar.gz --strip-components=1 opt/ps5-payload-sdk/target/user/homebrew/{include,lib,libdata}
./ps5-payload-sdk/bin/prospero-clang++ --version
