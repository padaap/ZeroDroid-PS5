# Third-party notices

ZERODROID uses or builds against the following third-party projects. Each
project remains subject to its own license.

- devkitPro, devkitA64, libnx and deko3d
- SDL2, SDL2_ttf and SDL2_image
- FFmpeg/libavcodec and libavutil
- Opus
- mbedTLS
- libpeer
- libsrtp
- usrsctp
- nlohmann/json
- Project Nayuki QR Code generator

The dependency build script downloads source from upstream projects instead of
committing generated static libraries. Consult the corresponding upstream
repositories and source headers for complete copyright and license terms.

## ZeroDroid PS5 Edition

The PS5 port modifies the shared Boosteroid API, HTTP, WebSocket, engine and
video decoder files under switch/src. The ps5 directory contains the PS5
front end, audio and input adapters, tests, fonts, build scripts and notices.
See ps5/README.md for build versions and verification limits.

- [Community PS5 SDK](https://github.com/ps5-payload-dev/sdk/tree/v0.50)
  and [Pacbrew ports](https://github.com/ps5-payload-dev/pacbrew-repo/tree/v0.41.1).
  See their respective license files, including GPLv3+ for SDK components.
- [SDL2 for PS5](https://github.com/ps5-payload-dev/SDL), SDL2_image, SDL2_ttf,
  FreeType, libpng, libjpeg-turbo, libwebp, libsamplerate and Opus.
- FFmpeg 7.1.6 with H.264 decoding only, built without GPL options.
- curl, OpenSSL, libpsl, zlib, zstd, bzip2, iconv and Mbed TLS.
- libpeer, Cisco libsrtp and usrsctp. The upstream libpeer revision and
  patch selection are specified in ps5/tools/rtc.sh.
- Liberation Sans, supplied under SIL OFL 1.1 with its license.
- The bundled Mozilla CA collection is from switch/romfs/cacert.pem.
- The license texts under ps5/licenses include selected upstream notices
  and Debian copyright summaries as reference material. The linked libraries
  come from the PS5 builds, not the Linux host test libraries.
