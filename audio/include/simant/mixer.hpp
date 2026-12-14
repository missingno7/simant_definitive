#pragma once

#include <span>

#include <memory>
#include "simant/cues.hpp"
#include "simant/resources.hpp"

namespace simant::audio {

// Fully resident mode 7 bank. Keep it alive while the mixer borrows it.
class Bank {
  public:
    explicit Bank(resources::Database sound);
    ~Bank();
    const resources::Bytes& sample(int id) const;

  private:
    friend class Mixer;
    struct Data;
    std::unique_ptr<Data> data_;
};

struct Playback;

// Independent stream for presentation-only sound and chatter choices.
class SoundRandom {
  public:
    explicit SoundRandom(std::uint16_t seed) : state_(seed) {}
    int below(std::int16_t limit);
  private:
    std::uint16_t state_;
};

// Mono unsigned 8-bit, one frame per PIT divisor 214. Dispatch between buffers
// at the caller's chosen boundaries. Only this copy advances during mixing.
class Mixer {
  public:
    explicit Mixer(const Bank& bank);
    ~Mixer();
    void dispatch(const AudioRequest&);
    void dispatch(const PlaybackRequest&);
    std::size_t frames(std::uint32_t ticks);
    // One logical interval, servicing sequenced music between ticks.
    std::span<const resources::Byte> render_tick();
    // A pass may consume zero ticks.
    void finish_pass();
    void mix(std::span<resources::Byte> out);
    bool done() const;
    int song() const;

  private:
    const Bank& bank_;
    std::unique_ptr<Playback> playback_;
    std::array<resources::Byte, 307> buffer_{};
    resources::Byte last_{128};
};

}  // namespace simant::audio
