#include "ui.hpp"
#include "cover.hpp"
#include "video_decoder.hpp"
#include "video_jitter.hpp"
#include "audio.hpp"
#include "pad.hpp"
#include <cassert>
#include <iostream>
#include <tuple>

using namespace ZERODROID;
using namespace gnx::stream;
using namespace zd;
using Json = nlohmann::json;

namespace gnx {
int calls = 0;
long status = 401;
Http::Http() = default;
Http::~Http() = default;
HttpResponse Http::post(const std::string& url, const std::string& data,
                        const std::vector<std::string>&) {
    assert(url=="https://cloud.boosteroid.com/api/v1/auth/login/qr-code/sync");
    assert(Json::parse(data).at("auth-code").get<std::string>().size()==36);
    return {status, R"({"data":{"access_token":"test","refresh_token":"offline"}})"};
}
HttpResponse Http::get(const std::string& url, const std::vector<std::string>& headers) {
    const std::string path="https://cloud.boosteroid.com/api/v1/boostore/applications/installed?page=";
    assert(std::find(headers.begin(),headers.end(),"Authorization: test")!=headers.end());
    ++calls;
    if (calls==1) {
        assert(url==path+"1&paginate=50");
        auto a=Json::array();
        for(int i=1;i<=50;++i) a.push_back({{"id",i},{"name","Demo"}});
        return {200,Json{{"data",a}}.dump()};
    }
    if (calls==2) {
        assert(url==path+"2&paginate=50");
        return {200,R"({"data":{"games":[{"id":3},{"app":{"id":"51","title":"Órbita"}}]}})"};
    }
    return {503,"{}"};
}
}

void apiTest() {
    BoosteroidAPI api;
    DeviceCodeAuthArtifact code;
    assert(!api.isAuthenticated() && api.requestDeviceCode(code));
    assert(code.qrUrl=="https://cloud.boosteroid.com/api/v1/auth/login/qr-code/validate?auth-code="+code.deviceCode);
    std::string token;
    for(long status : {401,202,204,422,503,200}) {
        gnx::status=status;
        auto expected=status==422?DeviceCodePollResult::Expired:status==503?DeviceCodePollResult::Error:
            status==200?DeviceCodePollResult::Succeeded:DeviceCodePollResult::Pending;
        assert(api.pollDeviceCodeStatus(code.deviceCode,token)==expected);
    }
    assert(api.isAuthenticated() && token=="test");
    std::vector<Game> installed;
    assert(api.getInstalledGames(installed) && installed.size()==51 && installed.back().title=="Órbita");
    assert(!api.getInstalledGames(installed));
    api.logout();
    assert(!api.isAuthenticated());
    assert(trustedArt("https://cdn.boosteroid.com/file.png"));
    assert(!trustedArt("https://boosteroid.com.example.org/file.png"));
    assert(!trustedArt("https://boosteroid.com@other.example/file.png"));
    std::cout<<"OK  QR, respostas HTTP simuladas, paginação e deduplicação\n";
}

void padTest() {
    assert(Pad::trigger(0)==-32767 && Pad::trigger(32767)==32767);
    assert(Pad::stick(-32768)==-32767 && !Pad::stick(340));
    const int index=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,6,21,1);
    assert(index>=0);
    auto* pad=SDL_GameControllerOpen(index);
    assert(pad);
    auto* joystick=SDL_GameControllerGetJoystick(pad);
    SDL_JoystickSetVirtualButton(joystick, SDL_CONTROLLER_BUTTON_X,1);
    SDL_JoystickSetVirtualButton(joystick, SDL_CONTROLLER_BUTTON_DPAD_RIGHT,1);
    SDL_JoystickSetVirtualButton(joystick, SDL_CONTROLLER_BUTTON_DPAD_UP,1);
    SDL_JoystickSetVirtualAxis(joystick, SDL_CONTROLLER_AXIS_LEFTY,-16000);
    SDL_JoystickSetVirtualAxis(joystick, SDL_CONTROLLER_AXIS_TRIGGERRIGHT,32767);
    SDL_JoystickUpdate();
    auto p=Pad::read(pad);
    assert(p.buttons[2] && p.buttons[11] && p.hat==3 && p.axes[1]==-16000 && p.axes[5]==32767);
    Pad old;
    int messages=0;
    auto send=[&](const char*,int,int){ ++messages; };
    old.changes(p,true,send);
    assert(messages==20);
    old.changes(p,false,send);
    assert(messages==20);
    p.axes[1]=-15500; old.changes(p,false,send); assert(messages==20);
    p.axes[1]=-14800; old.changes(p,false,send); assert(messages==21);
    SDL_GameControllerClose(pad);
    SDL_JoystickDetachVirtual(index);
    std::cout<<"OK  Controle SDL virtual, diagonais, gatilhos e zona morta\n";
}

void libraryTest(SDL_Renderer* r,SDL_Surface* screen) {
    const std::string dir="build/check/user-"+std::to_string(SDL_GetPerformanceCounter());
    const std::vector<std::string> names={"Amanhecer","Circuito Boreal","Estação Zero","Horizonte",
        "Mares do Sul","Rota Lunar","Vento Norte"};
    std::vector<Game> games;
    for(int i=0;i<7;i++) {
        Game game; game.id=i+1; game.title=names[i]; game.store=i%2?"Epic Games":"Steam";
        games.push_back(game);
    }
    Library lib;
    lib.open("A",dir);
    lib.update(games);
    lib.move(2); assert(lib.toggle()); assert(lib.played(3)); assert(lib.played(1)); assert(lib.played(3));
    lib.open("A",dir); lib.update(games);
    lib.change(2); assert(lib.size()==2 && lib.at(0).id==3);
    lib.change(1); assert(lib.size()==1 && lib.selected().id==3);
    assert(lib.toggle()); assert(lib.size()==0);
    lib.open("B",dir); lib.update(games); lib.change(2); assert(!lib.size());
    lib.change(0); lib.search("cirCU"); assert(lib.size()==1 && lib.selected().id==2);
    lib.search(""); lib.move(2); assert(lib.toggle());
    UI ui(r);
    ui.library(lib,"Conta de teste",nullptr,"Biblioteca de demonstração");
    assert(SDL_SaveBMP(screen,"build/check/library.bmp")==0);
    ui.login("https://example.invalid/zerodroid/test/qr-code/00000000-0000-4000-8000-0000000000000000000000000",281,"Teste local • Código sem acesso à conta");
    assert(SDL_SaveBMP(screen,"build/check/login.bmp")==0);
    ui.message("Preparando a transmissão","Verificando o vídeo…","Continuar","Voltar");
    std::cout<<"OK  Persistência por conta, busca, abas e renderização em PT-BR\n";
}

void mediaTest(SDL_Renderer* r) {
    AudioJitterBuffer reorder;
    std::vector<uint8_t> output;
    uint8_t samples[]={4,5,6};
    reorder.push(65535,samples,1);
    reorder.push(1,samples+2,1);
    reorder.push(0,samples+1,1);
    for(int sample : samples) assert(reorder.pop(output) && output[0]==sample);
    VideoJitterBuffer jitter;
    bool key=false;
    std::vector<uint8_t> au;
    uint8_t rtp[]={0x80,0xe0,0,42,0,0,0,1,0,0,0,2,0x65,1,2};
    jitter.receive(rtp,sizeof(rtp),0,[&](const uint8_t* p,size_t n,uint32_t ts){
        assert(ts==1); au.assign(p,p+n);
    },[](uint16_t,uint16_t){},&key);
    assert(au==std::vector<uint8_t>({0,0,0,1,0x65,1,2}));
    std::ifstream file("build/check/frame.h264",std::ios::binary);
    std::vector<uint8_t> packet((std::istreambuf_iterator<char>(file)),{});
    VideoDecoder video;
    assert(video.init(r));
    assert(video.decode(packet.data(),packet.size()) && video.upload(video.current_frame()));
    assert(SDL_RenderCopy(r,video.texture(),nullptr,nullptr)==0);
    unsigned char rgba[4]={};
    SDL_Rect sample{64,32,1,1};
    assert(!SDL_RenderReadPixels(r,&sample,SDL_PIXELFORMAT_RGBA32,rgba,4));
    assert(rgba[0]>230 && rgba[1]<30 && rgba[2]<30);
    video.shutdown();
    int err=0;
    auto* encoder=opus_encoder_create(48000,2,OPUS_APPLICATION_AUDIO,&err);
    assert(encoder);
    int16_t silence[1920]={};
    uint8_t bytes[1280]={};
    int count=opus_encode(encoder,silence,960,bytes,sizeof bytes);
    assert(count>0);
    AudioPlayer player;
    assert(player.init());
    player.submit(1,bytes,count);
    player.shutdown();
    opus_encoder_destroy(encoder);
    std::cout<<"OK  RTP, H.264 com verificação de pixel e Opus com áudio virtual\n";
}

int main() {
    assert(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_GAMECONTROLLER));
    assert(!TTF_Init());
    auto* screen=SDL_CreateRGBSurfaceWithFormat(0,1280,720,32,SDL_PIXELFORMAT_ARGB8888);
    auto* renderer=SDL_CreateSoftwareRenderer(screen);
    assert(renderer);
    apiTest();
    padTest();
    libraryTest(renderer,screen);
    SDL_Surface* hd=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,SDL_PIXELFORMAT_ARGB8888);
    SDL_Renderer* scaled=SDL_CreateSoftwareRenderer(hd);
    assert(!SDL_RenderSetLogicalSize(scaled,1280,720));
    {
        UI ui(scaled);
        ui.login("https://example.invalid/zerodroid/test/qr-code/00000000-0000-4000-8000-0000000000000000000000000",281,"Teste local • Código sem acesso à conta");
        assert(SDL_SaveBMP(hd,"build/check/hd.bmp")==0);
    }
    SDL_DestroyRenderer(scaled);
    SDL_FreeSurface(hd);
    mediaTest(renderer);
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(screen);
    TTF_Quit();
    SDL_Quit();
}
