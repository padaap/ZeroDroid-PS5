#pragma once
#include <SDL2/SDL.h>
#include <algorithm>
#include <array>
#include <cstdlib>

namespace zd {
struct Pad {
    // Button and axis positions follow the existing Boosteroid TV protocol.
    std::array<bool, 17> buttons{};
    std::array<int, 6> axes{{0, 0, -32767, 0, 0, -32767}};
    int hat = 0;

    static int stick(int x) {
        return std::abs(x) < 3200 ? 0 : std::clamp(x, -32767, 32767);
    }
    static int trigger(int x) { return 2 * std::clamp(x, 0, 32767) - 32767; }

    static Pad read(SDL_GameController* c) {
        Pad p;
        if (!c || !SDL_GameControllerGetAttached(c)) return p;
        auto button = [c](SDL_GameControllerButton b) {
            return SDL_GameControllerGetButton(c, b) != 0;
        };
        auto axis = [c](SDL_GameControllerAxis a) { return SDL_GameControllerGetAxis(c, a); };
        p.buttons = {button(SDL_CONTROLLER_BUTTON_A), button(SDL_CONTROLLER_BUTTON_B),
                     button(SDL_CONTROLLER_BUTTON_X), button(SDL_CONTROLLER_BUTTON_Y),
                     button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER), button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER),
                     button(SDL_CONTROLLER_BUTTON_TOUCHPAD) || button(SDL_CONTROLLER_BUTTON_BACK),
                     button(SDL_CONTROLLER_BUTTON_START), button(SDL_CONTROLLER_BUTTON_LEFTSTICK),
                     button(SDL_CONTROLLER_BUTTON_RIGHTSTICK)};
        p.axes = {stick(axis(SDL_CONTROLLER_AXIS_LEFTX)), stick(axis(SDL_CONTROLLER_AXIS_LEFTY)),
                  trigger(axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT)), stick(axis(SDL_CONTROLLER_AXIS_RIGHTX)),
                  stick(axis(SDL_CONTROLLER_AXIS_RIGHTY)), trigger(axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT))};
        p.buttons[10] = p.axes[2] > -24576;
        p.buttons[11] = p.axes[5] > -24576;
        if (p.buttons[8] && p.buttons[9]) {
            p.buttons[16] = true;
            p.buttons[8] = p.buttons[9] = false;
        }
        p.hat = button(SDL_CONTROLLER_BUTTON_DPAD_UP) | (button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) << 1)
              | (button(SDL_CONTROLLER_BUTTON_DPAD_DOWN) << 2) | (button(SDL_CONTROLLER_BUTTON_DPAD_LEFT) << 3);
        return p;
    }

    template<class Send>
    void changes(const Pad& next, bool initial, Send send) {
        for (int i = 0; i <= 16; ++i) {
            if (i > 11 && i != 16) continue;
            if (initial || buttons[i] != next.buttons[i]) {
                send("button", i, int(next.buttons[i]));
                buttons[i] = next.buttons[i];
            }
        }
        for (int i = 0; i < 6; ++i) {
            const int n = next.axes[i];
            if (initial || std::abs(n - axes[i]) > 1100 ||
                (n != axes[i] && (!n || std::abs(n) == 32767))) {
                send("axes", i, n);
                axes[i] = n;
            }
        }
        if (initial || hat != next.hat) {
            hat = next.hat;
            send("pad", -1, hat);
        }
    }
};
}
