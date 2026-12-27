// Inicialização de vídeo com novas tentativas, log e aviso na tela.
#pragma once
#include <SDL2/SDL.h>
#include <cstdio>
#include <sys/stat.h>

#ifdef __PROSPERO__
extern "C" int sceKernelSendNotificationRequest(int, void*, size_t, int);
#endif

namespace zd {

inline void startup_log(const char* step, const char* detail = "") {
    mkdir("/data/ZeroDroid-PS5", 0777);
    const char* path = "/data/ZeroDroid-PS5/inicio.log";
    struct stat info{};
    const bool full = stat(path, &info) == 0 && info.st_size > 65536;
    if (FILE* f = std::fopen(path, full ? "w" : "a")) {
        std::fprintf(f, "[%u ms] %s %s\n", unsigned(SDL_GetTicks()), step, detail);
        std::fclose(f);
    }
}

inline void notify(const char* text) {
#ifdef __PROSPERO__
    struct { char reserved[45]; char message[3075]; } request{};
    std::snprintf(request.message, sizeof(request.message), "%s", text);
    sceKernelSendNotificationRequest(0, &request, sizeof(request), 0);
#else
    std::fprintf(stderr, "%s\n", text);
#endif
}

// Se o vídeo estiver ocupado por pouco tempo, tenta de novo antes de desistir.
inline bool open_video(SDL_Window*& window, SDL_Renderer*& renderer) {
    for (int attempt = 1; attempt <= 8; ++attempt) {
        const char* step = "SDL video";
        if (SDL_InitSubSystem(SDL_INIT_VIDEO) == 0) {
            step = "janela";
            window = SDL_CreateWindow("ZeroDroid PS5 Edition", SDL_WINDOWPOS_CENTERED,
                SDL_WINDOWPOS_CENTERED, 1920, 1080, SDL_WINDOW_FULLSCREEN_DESKTOP);
            if (window) {
                step = "renderizador";
                renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
                if (renderer && SDL_RenderSetLogicalSize(renderer, 1280, 720) == 0) {
                    startup_log("video OK");
                    return true;
                }
            }
        }
        startup_log(step, SDL_GetError());
        if (renderer) { SDL_DestroyRenderer(renderer); renderer = nullptr; }
        if (window) { SDL_DestroyWindow(window); window = nullptr; }
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        SDL_Delay(500);
    }
    notify("ZeroDroid: falha ao abrir o video. Feche outros apps e veja inicio.log.");
    return false;
}
}
