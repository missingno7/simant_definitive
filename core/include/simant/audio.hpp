#pragma once

#include <map>
#include <string_view>
#include <vector>

#include "simant/array.hpp"

namespace simant {

// Mode 7 (LPT). The host supplies immutable lengths and decoded note schedules.
// Times are cumulative sequencer countdowns from song start, including the first five.
struct SongNote {
    u32 time;
    i16 channel, note, velocity;
};
struct Song {
    std::vector<SongNote> notes;
    u32 end;
};
struct AudioData {
    Array<u16, 55> lengths;
    std::map<i16, Song> songs;
};

struct AudioRequest {
    std::string_view api;
    Array<i32, 6> args;
    std::size_t count{};
    bool music{}, effects{}; // sampled at dispatch, including temporary mutes
    u32 tick;
};

struct SampleVoice {
    i16 instrument{-1}, priority, note;
    u8 age{15};
    bool playing{};
    u16 position, step;
    u8 fraction, attenuation;
};

// One read per active DAC slot, before any notes due on this interrupt.
struct SampleRead {
    i16 instrument{-1};
    u16 position;
    u8 attenuation;
};
using SampleFrame = Array<SampleRead, 4>;

struct Playback {
    const AudioData* data{}; // borrowed for playback lifetime. Null selects mode 0.
    Array<SampleVoice, 4> voices;
    enum class State { stopped, active, ended } state{};
    i16 song;
    u32 elapsed;
    std::size_t next{};
    u16 stage{16}, slow;
    u32 remainder;

    void dispatch(const AudioRequest& request);
    bool done() const { return state == State::stopped; }
    // One fast PIT period. False means no new DAC write (sample end).
    bool advance(SampleFrame* frame = nullptr);
    u32 frames(u32 ticks);

  private:
    void service();
    void stop();
    void release(i16 instrument, i16 note);
    void start(i16 priority, i16 instrument, i16 note, i16 velocity);
    void sequence();
};

struct Audio {
    Playback playback;
    u32 tick;
    std::vector<AudioRequest> requests; // drained by the host after each pass
    void advance_to(u32 now);
};

}  // namespace simant
