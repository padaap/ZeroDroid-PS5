#include "engine.hpp"

namespace gnx::stream {
// A slow control socket must not stall SDL presentation. Keep a bounded
// history so a press followed by a quick release reaches the worker.
void Engine::send_gamepad(const zd::Pad& state) {
    std::lock_guard<std::mutex> lock(inputMutex_);
    if (!pendingPads_.empty()) {
        const auto& prev = pendingPads_.back();
        if (prev.buttons == state.buttons && prev.hat == state.hat && prev.axes == state.axes) return;
    }
    if (pendingPads_.size() >= 16) pendingPads_.pop_front();
    pendingPads_.push_back(state);
}

void Engine::flush_gamepad() {
    if (!control_.connected()) return;
    std::vector<nlohmann::json> batch;
    {
        std::lock_guard<std::mutex> lock(inputMutex_);
        const int id = controllerId_.load();
        if (id <= 0) return;
        for (const auto& state : pendingPads_) {
            previousPad_.changes(state, !padInitialized_, [&](const char* action, int index, int value) {
                nlohmann::json msg = {{"type", "controller"}, {"action", action}, {"id", id}};
                if (index < 0) {
                    msg["hat"] = value;
                } else {
                    msg[action] = index;
                    msg["value"] = value;
                }
                batch.push_back(std::move(msg));
            });
            padInitialized_ = true;
        }
        pendingPads_.clear();
    }
    // Calls into libpeer can in turn lock inputMutex_ from a callback.
    for (auto& msg : batch) send_input_json(std::move(msg));
}
}
