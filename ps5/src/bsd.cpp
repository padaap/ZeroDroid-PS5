// The SDK declares timingsafe_bcmp but does not export its implementation.
// Keep usrsctp's constant-time equality check using the linked OpenSSL.
#include <cstring>
#include <openssl/crypto.h>
extern "C" int timingsafe_bcmp(const void* a, const void* b, size_t n) {
    return CRYPTO_memcmp(a, b, n);
}

// SDL's dynamic API table keeps the URL launcher linked even when the app
// never calls it. This client handles all traffic internally. Do not import
// the PS5 system browser launcher or forward arbitrary URLs to another app.
#include <SDL2/SDL_error.h>
extern "C" int SDL_SYS_OpenURL(const char*) {
    return SDL_Unsupported();
}
