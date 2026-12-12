#pragma once

#include <SDL3/SDL.h>

#include <algorithm>
#include <fstream>
#include <memory>
#include <optional>

#include "simant/mixer.hpp"
#include "simant/presentation.hpp"

namespace simant::app {

// PIT / 214, rounded to the closest integer sample rate.
constexpr int sample_rate = (14318180 + 6 * 214) / (12 * 214);

class Wave {
  public:
    explicit Wave(const std::string& path) : path_(path), out_(path, std::ios::binary) {
        header();
        if (!out_) throw Fault("cannot open audio dump " + path_);
    }

    void write(std::span<const resources::Byte> pcm) {
        if (pcm.size() > UINT32_MAX - 37u - size_) throw Fault("audio dump exceeds RIFF size limit");
        out_.write(reinterpret_cast<const char*>(pcm.data()), static_cast<std::streamsize>(pcm.size()));
        if (!out_) throw Fault("cannot write audio dump " + path_);
        size_ += static_cast<std::uint32_t>(pcm.size());
    }

    void close() {
        if (size_ & 1u) out_.put(0);
        out_.seekp(0);
        header();
        out_.close();
        if (!out_) throw Fault("cannot finish audio dump " + path_);
    }

  private:
    std::string path_;
    std::ofstream out_;
    std::uint32_t size_{};

    void little(std::uint32_t value, int bytes = 4) {
        for (int i = 0; i < bytes; ++i) {
            out_.put(static_cast<char>(value & 255u));
            value >>= 8;
        }
    }

    void header() {
        out_ << "RIFF";
        little(36 + size_ + (size_ & 1u));
        out_ << "WAVEfmt ";
        little(16);
        little(1, 2); // PCM
        little(1, 2); // mono
        little(sample_rate);
        little(sample_rate);
        little(1, 2);
        little(8, 2);
        out_ << "data";
        little(size_);
    }
};

// The pass driver and its synchronous dialog waits share one mixer. SDL owns
// conversion and never calls into Game.
class Sound {
  public:
    explicit Sound(const std::filesystem::path& assets)
        : bank_(resources::read_database(assets, "SOUND")), mixer_(bank_) {}

    void open(Game& g, const std::string& dump) {
        // Run the unattended intro on the host. Discard its output.
        if (!g.audio.empty()) tick_ = g.audio.front().tick;
        else tick_ = g.schedule.clock.tick;
        finish_pass(g);
        g.audio.clear();
        if (!dump.empty()) {
            wave_.emplace(dump);
            return;
        }
        const SDL_AudioSpec spec{SDL_AUDIO_U8, 1, sample_rate};
        stream_.reset(SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr));
        if (!stream_ || !SDL_ResumeAudioStreamDevice(stream_.get()))
            throw Fault(std::string("SDL3 audio stream: ") + SDL_GetError());
    }

    void submit(const Game& g) {
        while (next_ < g.audio.size()) {
            const auto& request = g.audio[next_++];
            render_to(request.tick);
            mixer_.dispatch(request);
        }
        render_to(g.schedule.clock.tick);
    }

    // Ordinary picture waits return elapsed polls all at once. Play those
    // intervals now and credit them against the ensuing logical advance.
    // Untimed menus do not charge the session clock at all.
    void wait(const Game& g, u32 ticks, bool charged) {
        submit(g);
        if (ticks) render(ticks);
        if (charged) ahead_ += ticks;
    }

    void finish_pass(const Game& g) {
        submit(g);
        if (ahead_) throw Fault("audio: dialog polls not charged by end of pass");
        mixer_.finish_pass();
        next_ = 0;
    }

    // recon: app_cleanup_and_exit (src/startup/game_session.c)
    void shutdown(const Game& g) {
        submit(g);
        stream_.reset();
        if (wave_) wave_->close();
    }

  private:
    audio::Bank bank_;
    audio::Mixer mixer_;
    std::optional<Wave> wave_;
    std::unique_ptr<SDL_AudioStream, decltype(&SDL_DestroyAudioStream)> stream_{nullptr, SDL_DestroyAudioStream};
    std::size_t next_{};
    u32 tick_, ahead_;

    void render_to(u32 now) {
        const auto delta = now - tick_;
        tick_ = now;
        const auto heard = std::min(delta, ahead_);
        ahead_ -= heard;
        if (delta != heard) render(delta - heard);
    }

    void render(u32 ticks) {
        while (ticks) {
            --ticks;
            const auto pcm = mixer_.render_tick();
            if (wave_) wave_->write(pcm);
            else if (stream_) {
                // A long logical-only delay (e.g. save confirmation) or an
                // unpaced script must not build up seconds of device latency.
                // Allow a full Slow pass (7 ticks) plus a 6-tick click wait.
                const int queued = SDL_GetAudioStreamQueued(stream_.get());
                if (queued < 0 || (queued > sample_rate && !SDL_ClearAudioStream(stream_.get())) ||
                    !SDL_PutAudioStreamData(stream_.get(), pcm.data(), static_cast<int>(pcm.size())))
                    throw Fault(std::string("SDL3 audio queue: ") + SDL_GetError());
            }
        }
    }
};

}  // namespace simant::app
