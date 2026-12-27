#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
elf=${1:-build/ZeroDroid-PS5.elf}
export LC_ALL=C
readelf -h "$elf" >build/header.txt
readelf -d "$elf" >build/dynamic.txt
grep -q 'ELF64' build/header.txt
grep -q 'DYN' build/header.txt
grep -q 'X86-64' build/header.txt
readelf -W --dyn-syms "$elf" >build/imports.txt
if grep -Ei "LaunchWebBrowser|sceWebKit|sceWebBrowser" build/imports.txt; then exit 1; fi
for api in scePadReadState scePadSetVibration sceAudioOutOpen sceVideoOutOpen; do
  grep -q " $api$" build/imports.txt
done
for name in libSceAudioOut libSceVideoOut libScePad libSceNet libSceUserService libkernel; do
  grep -Fq "[$name.sprx]" build/dynamic.txt
done
if grep -Ei 'libc\.so|linux|WebKit|WebBrowser|libnx|deko3d' build/dynamic.txt; then exit 1; fi
if readelf -l "$elf" | grep -q 'INTERP'; then exit 1; fi
# Test statically linked code too, before optional symbol stripping.
nm --defined-only "$elf" > build/symbols.txt
for symbol in SDL_GameControllerOpen ff_h264_decoder peer_connection_create_offer opus_decode avcodec_send_packet \
              curl_easy_perform mbedtls_ssl_handshake srtp_init usrsctp_init; do
  grep -q " $symbol$" build/symbols.txt || { echo "Símbolo ausente: $symbol"; exit 1; }
done
file "$elf"
grep NEEDED build/dynamic.txt
sha256sum "$elf"
