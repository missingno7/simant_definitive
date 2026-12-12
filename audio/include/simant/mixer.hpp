#pragma once

#include <span>

#include "simant/playback.hpp"
#include "simant/resources.hpp"

namespace simant::audio {

// Fully resident mode 7 bank. Keep it alive while the mixer borrows it.
struct Bank {
    AudioData data;
    Array<resources::Bytes, 57> samples;
    explicit Bank(resources::Database sound);
};

// Mono unsigned 8-bit, one frame per PIT divisor 214. Dispatch between buffers
// at the caller's chosen boundaries. Only this copy advances during mixing.
class Mixer {
  public:
    explicit Mixer(const Bank& bank);
    void dispatch(const AudioRequest& request) { playback_.dispatch(request); }
    std::size_t frames(u32 ticks) { return playback_.frames(ticks).raw(); }
    // One logical interval, servicing sequenced music between ticks.
    std::span<const resources::Byte> render_tick();
    // Includes Ultra passes which consume no ticks.
    void finish_pass() { playback_.service(); }
    void mix(std::span<resources::Byte> out);
    const Playback& playback() const { return playback_; }

  private:
    const Bank& bank_;
    Playback playback_;
    std::array<resources::Byte, 307> buffer_{};
    resources::Byte last_{128};
};

}  // namespace simant::audio
