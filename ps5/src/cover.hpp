#pragma once
#include "http.hpp"
#include <SDL2/SDL_image.h>
#include <chrono>
#include <future>

namespace zd {
inline bool trustedArt(const std::string& url) {
    if (url.compare(0, 8, "https://") != 0) return false;
    const auto host = url.substr(8, url.find('/', 8) - 8);
    if (host.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-")
        != std::string::npos) return false;
    const std::string suffix = ".boosteroid.com";
    return host == "boosteroid.com" ||
        (host.size() > suffix.size() && host.compare(host.size()-suffix.size(), suffix.size(), suffix)==0);
}

// Only keep one preview. Wait for navigation to settle before doing any I/O.
class Cover {
    std::atomic<bool> cancel_{false};
    std::future<std::string> fetch_;
    std::string desired_;
    uint64_t due_{};
    SDL_Texture* texture_{};
public:
    ~Cover() { clear(); if (fetch_.valid()) fetch_.wait(); }
    void clear() {
        cancel_ = true;
        desired_.clear();
        due_ = 0;
        if (texture_) SDL_DestroyTexture(texture_);
        texture_ = nullptr;
    }
    SDL_Texture* get() const { return texture_; }
    bool update(SDL_Renderer* r, const std::string& url, uint64_t now) {
        if (desired_ != url) {
            clear();
            desired_ = url;
            if (trustedArt(url)) due_ = now + 300;
        }
        if (fetch_.valid()) {
            if (fetch_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return false;
            auto bytes = fetch_.get();
            if (cancel_ || bytes.empty()) return false;
            auto* src = SDL_RWFromConstMem(bytes.data(), int(bytes.size()));
            if (src) texture_ = IMG_LoadTexture_RW(r, src, 1);
            return texture_ != nullptr;
        }
        if (due_ && now >= due_) {
            due_ = 0;
            cancel_ = false;
            fetch_ = std::async(std::launch::async, [this,url]() -> std::string {
                try {
                    gnx::Http http;
                    http.set_abort_flag(&cancel_);
                    auto response = http.get(url);
                    if (response.ok()) return std::move(response.body);
                } catch (...) {}
                return {};
            });
        }
        return false;
    }
};
}
