#include "simant/audio.hpp"

#include "table.hpp"

#include <string>

namespace simant {

// recon: snd_stop_instrument_note (src/sound/midi_voices.c)
void Playback::release(i16 instrument, i16 note) {
    for (auto& v : voices) {
        if (v.instrument == instrument && v.note == note) {
            v.playing = false;
            v.priority = v.note = 0;
            v.age = 15;
        }
    }
}

// recon: StopSong (src/sound/midi_player.c)
// recon: snd_stop_assigned_voices (src/sound/midi_voices.c)
void Playback::stop() {
    if (done()) return;
    state = State::stopped;
    song = 0;
    for (auto& v : voices)
        if (v.instrument >= 0 && v.priority) release(v.instrument, v.note);
}

// recon: snd_service_pending (src/sound/resource_loading.c)
void Playback::service() {
    if (state == State::ended) stop();
    if (!done())
        for (auto& v : voices)
            if (!v.playing) v.priority = 0;
}

// recon: snd_choose_voice_by_priority, snd_start_instrument_note (src/sound/midi_voices.c)
// recon: snd_start_sample_note, snd_start_sample_voice (src/sound/sample_voices.c)
void Playback::start(i16 priority, i16 instrument, i16 note, i16 velocity) {
    if (priority < 1) return;
    i16 best = 15, best_age = 0;
    SampleVoice* chosen = nullptr;
    for (auto& v : voices) {
        if (!v.playing) v.priority = 0;
        if (v.priority < best || (v.priority == best && v.age > best_age)) {
            chosen = &v;
            best = v.priority;
            best_age = v.age;
        }
        ++v.age;
    }
    if (!chosen || priority < best) return;
    // stop: invalid
    if (data->lengths[instrument] < 2) throw Fault("missing LPT sample");

    // snd_lpt_instruments (src/sound/instruments.c). Each descriptor selects
    // its own sample ID. Only these entries differ from octave 5, tune 0.
    i16 pitch = note, base = 5;
    switch (instrument.raw()) {
    case 0: pitch -= 14; break;
    case 3: base = 4; pitch += 6; break;
    case 25: case 46: base = 4; pitch -= 4; break;
    case 12: case 35: case 43: case 48: case 50: case 51: case 52: pitch -= 4; break;
    case 54: pitch -= 19; break;
    }
    constexpr auto steps = table<u16>({256,271,287,304,322,341,361,383,406,430,456,483});
    u16 step = steps[pitch % 12];
    const i16 octave = pitch / 12;
    if (base < octave) step <<= octave - base;
    else step >>= base - octave;
    const i16 level = (u16(velocity) * 127) >> 7;
    *chosen = {instrument, priority, note, 0, true, 0, step, 0, u8((127 - level) >> 4)};
    slow = 0; // reinstalls fast timer without resetting the sequencer stage
}

// recon: myBeginSound, myBeginSoundReverse, myBeginSong, mySongIsDone (src/sound/game_interface.c)
// recon: snd_start_configured_effect (src/sound/midi_voices.c)
// recon: snd_load_and_start_song (src/sound/midi_player.c)
void Playback::dispatch(const AudioRequest& r) {
    if (!data) return;
    const auto api = r.api;
    if (api == "myBeginSound" || api == "myBeginSoundReverse" || api == "snd_start_effect_one_if_music") {
        const bool warning = api == "snd_start_effect_one_if_music";
        if (!(warning ? r.music : r.effects)) return;
        i16 id = r.args[0];
        if (warning) id = 1;
        // stop: invalid
        if (id < 0 || id > 55) throw Fault("unknown configured effect " + std::to_string(id.raw()));
        if (id == 55) start(4, 10, 100, 127);
        else start(id >= 17 && id <= 19 ? i16{2} : i16{3}, id, 60, 127);
    } else if (api == "myBeginSong" && r.music) {
        stop();
        const i16 id = r.args[0];
        // stop: invalid
        if (!data->songs.contains(id)) throw Fault("missing SONG " + std::to_string(id.raw()));
        song = id;
        elapsed = 0;
        next = 0;
        state = State::active;
    } else if (api == "StopSong") stop();
    else if (api == "snd_service_pending" || (api == "mySongIsDone" && r.music)) service();
    else if (api == "snd_shutdown_device_channels") {
        stop();
        voices = {};
        data = nullptr;
    }
}

// recon: snd_song_process_due_events, snd_song_dispatch_note (src/sound/midi_player.c)
void Playback::sequence() {
    if (state != State::active) return;
    constexpr auto priority = table<i16>({0,7,7,7,7,5,5,5,5,5,5,5,5,5});
    constexpr auto instrument = table<i16>({0,25,53,3,54,35,46,50,51,48,0,12,43,52});
    const auto& score = data->songs.at(song);
    ++elapsed;
    while (next < score.notes.size() && score.notes[next].time == elapsed) {
        const auto& event = score.notes[next++];
        if (event.channel >= 14) continue;
        const i16 vel = (u16(event.velocity) * 127) >> 7;
        const i16 id = instrument[event.channel];
        if (vel) start(priority[event.channel], id, event.note, vel);
        else release(id, event.note);
    }
    if (elapsed == score.end) state = State::ended;
}

// recon: snd_timer_mix_four_channels, snd_slow_timer_interrupt (src/sound/sample_timer.asm)
bool Playback::advance(SampleFrame* frame) {
    if (frame) *frame = {};
    if (slow) {
        if (!--slow) {
            slow = 16;
            sequence();
        }
        return true;
    }
    bool busy = false, write = true;
    for (std::size_t i = 0; i < voices.size(); ++i) {
        auto& v = voices[i];
        if (!v.playing) continue;
        busy = true;
        const u16 phase = v.step + v.fraction;
        v.fraction = phase;
        v.position += phase >> 8;
        if (v.position > data->lengths[v.instrument] - 2) {
            v.playing = false;
            write = false;
            break;
        }
        if (frame) (*frame)[i] = {v.instrument, v.position, v.attenuation};
    }
    if (!--stage) {
        stage = 16;
        sequence();
    } else if (!busy) slow = 16;
    return write;
}

// recon: snd_initialize_device_channels (src/sound/device_channels.c)
// logical-v2 supplies BIOS ticks, independent of sound IRQ feedback. Convert
// their 65536 PIT periods into divisor 0xd6 frames, carrying partial frames.
u32 Playback::frames(u32 ticks) {
    // A logical pass is bounded to 16384 charged ticks.
    // stop: invalid
    if (ticks > 65535) throw Fault("audio tick interval exceeds one pass");
    const u32 periods = ticks * 65536 + remainder;
    remainder = periods % 214;
    return periods / 214;
}

void Audio::advance_to(u32 now) {
    if (playback.data) {
        for (u32 n = playback.frames(now - tick); n; --n) playback.advance();
    }
    tick = now;
}

}  // namespace simant
