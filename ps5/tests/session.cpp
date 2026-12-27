// Link this test with the actual UI, engine, and dummy video/audio drivers.
// The HTTP test double has no network implementation and returns no gateway.
#include "http.hpp"
#include "boosteroid_api.hpp"
#include "json.hpp"
#include <SDL2/SDL.h>
#include <cassert>
#include <iostream>

static std::atomic<bool> librarySent{false};
static std::atomic<bool> enqueueDenied{false};
static std::atomic<int> phase{0};
static std::atomic<bool> cancel{false};
static bool dequeued = false;
namespace gnx {
Http::Http() = default;
HttpResponse Http::patch(const std::string&,const std::string&,const std::vector<std::string>&) { std::abort(); }
Http::~Http() = default;
void Http::global_cleanup() {
    assert(phase == 3);
    ZERODROID::BoosteroidAPI api;
    api.setAuthToken("test");
    ZERODROID::StreamSessionConfig config;
    assert(!api.startStreamingSession(42,config,&cancel));
    assert(dequeued);
    assert(!api.stopStreamingSession("offline"));
    std::cout<<"OK  Cancelamento da fila e encerramento com rede indisponível\n";
}
std::string Http::urlencode(const std::string& s) { return s; }
HttpResponse Http::get(const std::string& url, const std::vector<std::string>&) {
    // Omit user ID to keep the realtime socket out of this offline test.
    if (url.find("/user") != std::string::npos) return {200,R"({"nickname":"Teste"})"};
    assert(url.find("applications/installed") != std::string::npos);
    librarySent = true;
    return {200,R"({"data":[{"id":42,"name":"Teste de sessão"}]})"};
}
HttpResponse Http::post(const std::string& url,const std::string& data,
                        const std::vector<std::string>&) {
    if(url.find("qr-code/sync")!=std::string::npos)
        return {200,R"({"access_token":"test","refresh_token":"test"})"};
    if (url.find("/dequeue")!=std::string::npos) {
        if(dequeued) throw std::runtime_error("offline");
        dequeued = true;
        return {200,"{}"};
    }
    assert(url.find("/enqueue")!=std::string::npos);
    if (phase==3) {
        cancel = true;
        return {200,"{}"};
    }
    assert(nlohmann::json::parse(data).at("appId")==42);
    enqueueDenied = true;
    return {403,"{}"};
}
}

extern "C" void __real_SDL_RenderPresent(SDL_Renderer*);
extern "C" void __wrap_SDL_RenderPresent(SDL_Renderer* renderer) {
    __real_SDL_RenderPresent(renderer);
    // The main library has a lilac selection bar at (110, 270).
    int w=0,h=0;
    SDL_GetRendererOutputSize(renderer,&w,&h);
    const double scale = std::min(w/1280.,h/720.);
    SDL_Rect pixel{int((w-1280*scale)/2+110*scale),int((h-720*scale)/2+270*scale),1,1};
    unsigned char rgba[4]{};
    assert(!SDL_RenderReadPixels(renderer,&pixel,SDL_PIXELFORMAT_RGBA32,rgba,4));
    bool selected = rgba[0]==192 && rgba[1]==165 && rgba[2]==255;
    SDL_Event event{};
    event.type=SDL_CONTROLLERBUTTONDOWN;
    if (phase==0 && selected && librarySent) {
        event.cbutton.button=SDL_CONTROLLER_BUTTON_A;
        ++phase;
        SDL_PushEvent(&event);
    } else if (phase==1 && !selected && enqueueDenied) {
        ++phase;
    } else if (phase==2 && selected) {
        event.cbutton.button=SDL_CONTROLLER_BUTTON_B;
        ++phase;
        SDL_PushEvent(&event);
        event.cbutton.button=SDL_CONTROLLER_BUTTON_A;
        SDL_PushEvent(&event);
        std::cout<<"OK  Login simulado, seleção, erro de alocação e retorno à biblioteca\n";
    }
}
