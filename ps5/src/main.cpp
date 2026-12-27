#include "engine.hpp"
#include "cover.hpp"
#include "ui.hpp"
#include "startup.hpp"
#include <curl/curl.h>
#include <memory>

namespace zd {
using namespace ZERODROID;
using gnx::stream::Engine;
using gnx::stream::EngineState;
enum class Screen { Login, Loading, Library, Search, Error, Logout, Quit, Play };
struct Refresh {
    BoosteroidUser profile;
    std::vector<Game> games;
    bool ok{};
};

template<class T> bool ready(std::future<T>& job) {
    return job.valid() && job.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
}

class Client {
    SDL_Renderer* renderer;
    UI ui;
    BoosteroidAPI api;
    std::unique_ptr<Engine> engine;
    std::unique_ptr<SDL_GameController, decltype(&SDL_GameControllerClose)> pad{nullptr,SDL_GameControllerClose};
    Library games;
    Cover cover;
    Screen screen = Screen::Login;
    std::future<DeviceCodePollResult> poll;
    std::future<Refresh> sync;
    DeviceCodeAuthArtifact qr;
    uint64_t expires{}, nextPoll{}, repeatAt{}, nextController{};
    bool running = true, repaint = true, renew = false, logged = false, started = false;
    bool hasProfile = false;
    int countdown = -1, held = 0, playing = 0;
    EngineState lastState = EngineState::Idle;
    std::string nickname, note, term, warning;

    void show(Screen s) { screen = s; repaint = true; }
    void login() {
        api.logout();
        games = Library();
        nickname.clear();
        term.clear();
        cover.clear();
        logged = false;
        hasProfile = false;
        renew = false;
        note.clear();
        api.requestDeviceCode(qr);
        nextPoll = SDL_GetTicks64() + 1000;
        expires = SDL_GetTicks64() + uint64_t(qr.expiresInSeconds)*1000;
        warning = "Aguardando confirmação…";
        show(Screen::Login);
    }
    void refresh() {
        show(Screen::Loading);
        sync = std::async(std::launch::async, [this] {
            Refresh result;
            api.getUserProfile(result.profile);
            result.ok = api.getInstalledGames(result.games);
            return result;
        });
    }
    void checkLogin(uint64_t now) {
        if (ready(poll)) {
            auto result = poll.get();
            if (renew) { login(); return; }
            if (result == DeviceCodePollResult::Succeeded) { qr = {}; refresh(); return; }
            if (result == DeviceCodePollResult::Expired) { login(); return; }
            warning = result == DeviceCodePollResult::Error ?
                "Sem resposta. Tentando novamente…" : "Aguardando confirmação…";
            nextPoll = now + uint64_t(qr.intervalSeconds)*1000;
            repaint = true;
        }
        if (!poll.valid() && now >= expires) { login(); return; }
        if (!poll.valid() && now >= nextPoll) {
            poll = std::async(std::launch::async, [this,code=qr.deviceCode] {
                std::string token;
                return api.pollDeviceCodeStatus(code, token);
            });
        }
        int remaining = now >= expires ? 0 : int((expires-now+999)/1000);
        if (countdown != remaining) { countdown = remaining; repaint = true; }
        if (repaint) ui.login(qr.qrUrl, countdown, renew ? "Gerando novo código…" : warning);
    }
    void checkLibrary() {
        if (!ready(sync)) {
            if (repaint) ui.message("Sincronizando biblioteca", "Buscando seus jogos no Boosteroid…", "", "");
            return;
        }
        auto result = sync.get();
        if (!result.ok) {
            if (!logged) { show(Screen::Error); return; }
            note = "Falha ao atualizar. Mantivemos a lista anterior.";
        } else {
            if (!logged || (!hasProfile && !result.profile.id.empty())) {
                hasProfile = !result.profile.id.empty();
                games.open(result.profile.id, "/data/ZeroDroid-PS5");
                nickname = result.profile.nickname;
                logged = true;
            }
            games.update(std::move(result.games));
            note.clear();
            if (nickname.empty() && result.profile.id.empty()) note = "Histórico disponível apenas nesta sessão";
        }
        show(Screen::Library);
    }
    void launch() {
        playing = games.selected().id;
        cover.clear();
        started = false;
        note.clear();
        lastState = EngineState::Idle;
        show(Screen::Play);
        ui.message("Preparando o jogo", "Iniciando áudio e vídeo…", "", "");
        if (!engine) engine = std::make_unique<Engine>(api, renderer);
        engine->start(playing);
    }
    void finish(std::string message) {
        ui.message("Encerrando a transmissão", "Voltando à biblioteca…", "", "");
        engine->stop();
        if (pad) SDL_GameControllerRumble(pad.get(),0,0,0);
        if (!message.empty()) note = std::move(message);
        show(Screen::Library);
    }
    void stream(const Pad& state, bool cancel) {
        const auto s = engine->state();
        if (cancel || (state.buttons[4] && state.buttons[5] && state.buttons[7])) {
            finish(""); return;
        }
        if (s == EngineState::Failed || s == EngineState::Stopped) {
            std::string failure = "Não foi possível iniciar o jogo. Confira sua conta e a rede.";
            const auto error = engine->error();
            if (error.rfind("Falha",0) == 0 || error.rfind("Sem memória",0) == 0) failure = error;
            else if (error.find("WebRTC")!=std::string::npos) failure = "A conexão WebRTC falhou. Tente de novo.";
            else if (started) failure = "A conexão foi interrompida.";
            if (s == EngineState::Failed) startup_log("transmissao", failure.c_str());
            finish(s == EngineState::Failed ? failure : "Transmissão encerrada.");
            return;
        }
        if (s == EngineState::Streaming) {
            engine->pump_video();
            if (!started && engine->presented()) {
                started = true;
                if (!games.played(playing)) note = "Histórico disponível apenas nesta sessão";
            }
            engine->send_gamepad(state);
            Engine::RumbleCommand cmd;
            if (pad && engine->take_rumble(cmd))
                SDL_GameControllerRumble(pad.get(),cmd.low,cmd.high,cmd.durationMs);
        } else if (lastState != s || repaint) {
            std::string stage = "Aguardando uma máquina na fila do Boosteroid…";
            if (s == EngineState::ConnectingGateway) stage = "Conectando ao servidor de jogos…";
            if (s == EngineState::Negotiating) stage = "Negociando áudio e vídeo via WebRTC…";
            if (s == EngineState::WaitingForVideo) stage = "Aguardando a primeira imagem…";
            ui.message(games.selected().title,stage+"    L1 + R1 + OPTIONS encerra a sessão.","","Cancelar");
        }
        lastState = s;
    }
    void action(int button) {
        const bool ok = button == SDL_CONTROLLER_BUTTON_A;
        const bool back = button == SDL_CONTROLLER_BUTTON_B;
        switch(screen) {
        case Screen::Login:
            if (back) running = false;
            if (ok) {
                if (poll.valid()) renew = true;
                else login();
            }
            break;
        case Screen::Library:
            if (back) show(Screen::Quit);
            else if (ok && games.size()) launch();
            else if (button == SDL_CONTROLLER_BUTTON_LEFTSHOULDER) games.change(games.tab-1);
            else if (button == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) games.change(games.tab+1);
            else if (button == SDL_CONTROLLER_BUTTON_X && games.size()) {
                note = games.toggle() ? "" : "Favoritos disponíveis apenas nesta sessão";
            } else if (button == SDL_CONTROLLER_BUTTON_Y) {
                if (!games.query.empty()) games.search("");
                else {
                    term.clear();
                    show(Screen::Search);
                    SDL_StartTextInput();
                }
            } else if (button == SDL_CONTROLLER_BUTTON_RIGHTSTICK) refresh();
            else if (button == SDL_CONTROLLER_BUTTON_START) show(Screen::Logout);
            else if (button == SDL_CONTROLLER_BUTTON_DPAD_LEFT) games.move(-6);
            else if (button == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) games.move(6);
            break;
        case Screen::Error:
            if (back) login();
            if (ok) refresh();
            break;
        case Screen::Logout:
            if (back) show(Screen::Library);
            if (ok) login();
            break;
        case Screen::Quit:
            if (back) show(Screen::Library);
            if (ok) running = false;
            break;
        case Screen::Search:
            if (ok || back) {
                SDL_StopTextInput();
                if (ok) games.search(term);
                show(Screen::Library);
            }
            break;
        default: break;
        }
        repaint = true;
    }
public:
    explicit Client(SDL_Renderer* r):renderer(r),ui(r) {}
    ~Client() {
        if (poll.valid()) poll.wait();
        if (sync.valid()) sync.wait();
        engine.reset();
        Engine::global_shutdown();
    }
    void run() {
        SDL_StopTextInput();
        login();
        while (running) {
            auto now = SDL_GetTicks64();
            SDL_Event e;
            bool cancel = false;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_QUIT) running = false;
                if (e.type == SDL_CONTROLLERDEVICEADDED) nextController = 0;
                if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                    if (screen == Screen::Play) cancel |= !started && e.cbutton.button == SDL_CONTROLLER_BUTTON_B;
                    else if (screen != Screen::Search || !SDL_IsScreenKeyboardShown(SDL_RenderGetWindow(renderer))) action(e.cbutton.button);
                }
                if (screen == Screen::Search && e.type == SDL_TEXTINPUT) {
                    if (term.size()<100) term += e.text.text;
                    repaint = true;
                }
                if (e.type == SDL_KEYDOWN) {
                    auto k=e.key.keysym.sym;
                    if(k==SDLK_ESCAPE && screen==Screen::Play) cancel=true;
                    else if (k==SDLK_ESCAPE) action(SDL_CONTROLLER_BUTTON_B);
                    else if (k==SDLK_RETURN) action(SDL_CONTROLLER_BUTTON_A);
                    else if (k==SDLK_BACKSPACE && screen==Screen::Search && !term.empty()) {
                        while (!term.empty() && (term.back()&0xc0)==0x80) term.pop_back();
                        if (!term.empty()) term.pop_back();
                        repaint = true;
                    }
                }
            }
            if (!running) break;
            if (pad && !SDL_GameControllerGetAttached(pad.get())) pad.reset();
            if (!pad && now >= nextController) {
                for(int i=0; i<SDL_NumJoysticks() && !pad; ++i)
                    if(SDL_IsGameController(i)) pad.reset(SDL_GameControllerOpen(i));
                nextController = now + 1000;
            }
            const Pad input = Pad::read(pad.get());
            if (screen == Screen::Library) {
                int direction=(input.hat&1 || input.axes[1]<-17000) ? -1 :
                              (input.hat&4 || input.axes[1]>17000) ? 1 : 0;
                if (!direction) direction = input.axes[0]<-17000 ? -6 : input.axes[0]>17000 ? 6 : 0;
                if (direction && (direction!=held || now>=repeatAt)) {
                    games.move(direction);
                    repeatAt = now + (direction!=held ? 340 : 100);
                    repaint = true;
                }
                held = direction;
            }
            const Screen before=screen;
            switch (screen) {
            case Screen::Login: checkLogin(now); break;
            case Screen::Loading: checkLibrary(); break;
            case Screen::Library:
                repaint |= cover.update(renderer,games.size()?games.selected().bannerUrl:"",now);
                if (repaint) ui.library(games,nickname,cover.get(),note);
                break;
            case Screen::Play: stream(input,cancel); break;
            case Screen::Logout:
                if (repaint) ui.message("Sair da conta?", "Os favoritos e o histórico ficarão neste console.", "Sair da conta","Cancelar");
                break;
            case Screen::Quit:
                if (repaint) ui.message("Fechar o ZeroDroid?", "Você precisará entrar de novo com o QR Code.", "Fechar", "Voltar");
                break;
            case Screen::Error:
                if (repaint) ui.message("Biblioteca indisponível","Verifique sua conexão ou entre novamente com o QR Code.","Tentar de novo","Entrar de novo");
                break;
            case Screen::Search:
                if (repaint) ui.message("Buscar nesta aba",term.empty()?"Digite o nome do jogo.":term,"Buscar","Cancelar");
                break;
            }
            repaint = before != screen;
            SDL_Delay(screen == Screen::Play ? 2 : 12);
        }
    }
};
}

int main(int, char**) {
    if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) return 1;
    zd::startup_log("--- abrindo ZeroDroid ---");
    if (SDL_Init(SDL_INIT_GAMECONTROLLER | SDL_INIT_AUDIO | SDL_INIT_TIMER) < 0) {
        zd::startup_log("SDL_Init", SDL_GetError());
        return 2;
    }
    if (TTF_Init() != 0) return 3;
    IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG | IMG_INIT_WEBP);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"1");
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    int result = 4;
    if (zd::open_video(window, renderer)) {
        try {
            zd::Client client(renderer);
            client.run();
            result = 0;
        } catch (const std::exception& e) { zd::startup_log("erro", e.what()); result = 5; }
    }
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    IMG_Quit();
    TTF_Quit();
    SDL_Quit();
    gnx::Http::global_cleanup();
    return result;
}
