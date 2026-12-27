#pragma once
#include <SDL2/SDL.h>
#include <opus/opus.h>
#include <array>
#include <mutex>
#include "audio_jitter.hpp"

namespace gnx::stream {
class AudioPlayer {
    std::mutex mutex_;
    SDL_AudioDeviceID output_{};
    OpusDecoder* decoder_{};
    AudioJitterBuffer jitter_;
    // The maximum Opus packet duration is 120 ms at 48 kHz, stereo.
    std::array<int16_t, 5760 * 2> pcm_{};
public:
    bool init() {
        jitter_.reset();
        int error;
        decoder_ = opus_decoder_create(48000, 2, &error);
        if (!decoder_) return false;
        SDL_AudioSpec spec{};
        spec.freq = 48000;
        spec.format = AUDIO_S16SYS;
        spec.channels = 2;
        spec.samples = 512;
        output_ = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
        if (!output_) {
            shutdown();
            return false;
        }
        SDL_PauseAudioDevice(output_, 0);
        return true;
    }

    void submit(uint16_t seq, const uint8_t* data, size_t size) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!output_ || !size || size > 8192) return;
        jitter_.push(seq, data, size);
        std::vector<uint8_t> frame;
        while (jitter_.pop(frame)) {
            int n = opus_decode(decoder_, frame.data(), static_cast<int>(frame.size()),
                                pcm_.data(), 5760, 0);
            if (n <= 0) continue;
            // Bound playout latency after a network stall.
            if (SDL_GetQueuedAudioSize(output_) > 48000 * 4 * 120 / 1000)
                SDL_ClearQueuedAudio(output_);
            SDL_QueueAudio(output_, pcm_.data(), n * 4);
        }
    }

    void shutdown() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (output_) SDL_CloseAudioDevice(output_);
        if (decoder_) opus_decoder_destroy(decoder_);
        output_ = 0;
        decoder_ = nullptr;
    }
    ~AudioPlayer() { shutdown(); }
};
}
