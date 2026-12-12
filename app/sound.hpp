#pragma once

#include <SDL3/SDL.h>

#include <algorithm>
#include <memory>
#include <optional>

#include "simant/mixer.hpp"
#include "simant/presentation.hpp"

namespace simant::app {

// Push only from the pass driver. SDL owns conversion and never calls into Game.
class Sound {
  public:
    Sound(const std::filesystem::path& assets, Game& g)
        : bank_(resources::read_database(assets, "SOUND")) {
        g.audio.playback.data = &bank_.data;
    }

    void open(Game& g) {
        // The window first appears after the unattended startup dialogs.
        // Begin at their exit position without queuing a minute of old audio.
        tick_ = g.schedule.clock.tick;
        g.audio.advance_to(tick_);
        mixer_.emplace(bank_, g.audio.playback);
        g.audio.requests.clear();
        // PIT / 214, rounded to the closest integer SDL sample rate.
        const SDL_AudioSpec spec{SDL_AUDIO_U8, 1, (14318180 + 6 * 214) / (12 * 214)};
        stream_.reset(SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr));
        if (!stream_ || !SDL_ResumeAudioStreamDevice(stream_.get()))
            throw Fault(std::string("SDL3 audio stream: ") + SDL_GetError());
    }

    // Not audible: advance the mixer over the same span without queuing it.
    void submit(const Game& g, bool audible = true) {
        audible_ = audible;
        for (const auto& request : g.audio.requests) {
            render_to(request.tick);
            mixer_->dispatch(request);
        }
        render_to(g.schedule.clock.tick);
    }

    // recon: app_cleanup_and_exit (src/startup/game_session.c)
    void shutdown(Game& g) {
        effect(g, "snd_shutdown_device_channels");
        submit(g);
        g.audio.requests.clear();
    }

  private:
    audio::Bank bank_;
    std::optional<audio::Mixer> mixer_;
    std::unique_ptr<SDL_AudioStream, decltype(&SDL_DestroyAudioStream)> stream_{nullptr, SDL_DestroyAudioStream};
    u32 tick_;
    bool audible_{true};

    void render_to(u32 now) {
        auto n = mixer_->frames(now - tick_);
        tick_ = now;
        std::array<resources::Byte, 4096> buffer;
        while (n) {
            const auto count = std::min(buffer.size(), n);
            mixer_->mix(std::span(buffer).first(count));
            if (audible_ && !SDL_PutAudioStreamData(stream_.get(), buffer.data(), static_cast<int>(count)))
                throw Fault(std::string("SDL3 audio queue: ") + SDL_GetError());
            n -= count;
        }
    }
};

}  // namespace simant::app
