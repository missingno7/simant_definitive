#include "simant/mixer.hpp"
#include "playback.hpp"
#include "simant/rng.hpp"

#include <algorithm>
#include <limits>
#include <string>
#include <utility>

namespace simant::audio {
namespace {

// recon: snd_song_initialize_tracks, snd_song_schedule_next_track,
// snd_song_process_due_events, snd_song_set_tempo (src/sound/midi_player.c)
// Merge in track order. Even ignored events split the floored delays.
Song schedule(const resources::Midi& midi, i16 transpose) {
    if (midi.format != 1 || (midi.division != 240 && midi.division != 480))
        throw Fault("unsupported SOUND MIDI format or division");
    struct Timed {
        i32 tick;
        const resources::Event* event;
    };
    std::vector<Timed> events;
    for (const auto& track : midi.tracks) {
        if (track.empty() || track.front().delta || track.back().meta != 0x2f)
            throw Fault("expected a complete SOUND track starting at tick zero");
        i32 tick = 0;
        for (const auto& event : track) {
            tick += i32::wrap(event.delta);
            events.push_back({tick, &event});
        }
    }
    std::stable_sort(events.begin(), events.end(), [](const Timed& a, const Timed& b) {
        return a.tick < b.tick;
    });
    Song song;
    i32 scale = i32{500} * 1194 / 480 / 13;
    i32 previous = 0;
    u32 time = 5;
    for (const auto& [tick, event] : events) {
        const i16 delay = (scale * (tick - previous)) >> 8;
        if (delay < 0) throw Fault("unsupported negative SOUND event delay");
        time += delay;
        previous = tick;
        const auto& bytes = event->data;
        if (event->meta == 0x51) {
            if (bytes.size() != 3) throw Fault("expected three-byte MIDI tempo");
            const i32 tempo = (i32::wrap(bytes[0]) << 16) | (i32::wrap(bytes[1]) << 8) | i32::wrap(bytes[2]);
            scale = tempo / 1000 * 1194 / i32::wrap(midi.division) / 13;
        } else if (event->status >= 0x80 && event->status < 0xa0) {
            if (bytes.size() != 2) throw Fault("expected two MIDI note bytes");
            i16 velocity = 0;
            if (event->status >= 0x90) velocity = i16::wrap(bytes[1]);
            song.notes.push_back({time, i16::wrap(event->status & 15), i16::wrap(bytes[0]) + transpose, velocity});
        }
    }
    song.end = time;
    return song;
}

// recon: vol_tab (src/sound/sample_timer.asm)
// Integer construction matching all 8 x 256 entries, truncating towards zero.
int volume(resources::Byte sample, u8 attenuation) {
    constexpr int percent[] = {100, 88, 75, 63, 50, 38, 25, 13};
    return 128 + (sample - 128) * percent[attenuation.raw()] / 100;
}

}  // namespace

// recon: SRand2 through SRand64 (src/simulation/random.c).
int SoundRandom::below(std::int16_t limit) {
    SimRng rng(u16::wrap(state_));
    i16 value;
    switch (limit) {
    case 2: value = rng.rand2(); break;
    case 4: value = rng.rand4(); break;
    case 8: value = rng.rand8(); break;
    case 16: value = rng.rand16(); break;
    case 32: value = rng.rand32(); break;
    case 64: value = rng.rand64(); break;
    default: throw Fault("Unsupported sound draw range " + std::to_string(limit));
    }
    state_ = rng.state().raw();
    return value.raw();
}

struct Bank::Data {
    AudioData data;
    Array<resources::Bytes, 57> samples;
};

Bank::~Bank() = default;
const resources::Bytes& Bank::sample(int id) const {
    if (id < 0 || static_cast<std::size_t>(id) >= data_->samples.size())
        throw Fault("Unknown SOUND sample " + std::to_string(id));
    return data_->samples[i16::wrap(id)];
}

// recon: snd_load_song_resources, snd_load_sample_resource (src/sound/resource_loading.c)
Bank::Bank(resources::Database sound) : data_(std::make_unique<Data>()) {
    auto& [data, samples] = *data_;
    if (sound.name != "SOUND") throw Fault("expected SOUND database");
    for (auto& record : sound.records) {
        const auto id = i16::wrap(record.key.id);
        switch (record.key.kind) {
        case 5: {
            auto& pcm = std::get<resources::Sample>(record.value).samples;
            if (pcm.size() < 2 || pcm.size() > std::numeric_limits<std::uint16_t>::max())
                throw Fault("invalid PCM length for SOUND sample " + std::to_string(id.raw()));
            if (id < 55) data.lengths[id] = u16::wrap(static_cast<std::int64_t>(pcm.size()));
            samples[id] = std::move(pcm);
            break;
        }
        case 18: {
            const auto& header = std::get<resources::Song>(record.value);
            const auto& stream = sound.at(20, i16::wrap(header.midi_id).raw());
            const auto& midi = std::get<resources::Midi>(stream.value);
            data.songs.emplace(id, schedule(midi, i16::wrap(header.transpose)));
            break;
        }
        case 20: break;
        default: throw Fault("unsupported SOUND record kind " + std::to_string(record.key.kind));
        }
    }
    for (std::size_t i = 0; i < samples.size(); ++i)
        if (samples[i].empty()) throw Fault("missing SOUND sample " + std::to_string(i));
    if (data.songs.size() != 33) throw Fault("expected 33 SONG records in SOUND");
}

Mixer::Mixer(const Bank& bank) : bank_(bank), playback_(std::make_unique<Playback>()) {
    playback_->data = &bank.data_->data;
}

Mixer::~Mixer() = default;
void Mixer::dispatch(const AudioRequest& request) { playback_->dispatch(request); }
void Mixer::dispatch(const PlaybackRequest& request) { playback_->dispatch(request); }
void Mixer::finish_pass() { playback_->service(); }
bool Mixer::done() const { return playback_->done(); }
int Mixer::song() const { return playback_->song.raw(); }
std::size_t Mixer::frames(std::uint32_t ticks) { return playback_->frames(u32::wrap(ticks)).raw(); }

std::span<const resources::Byte> Mixer::render_tick() {
    auto pcm = std::span(buffer_).first(frames(1));
    mix(pcm);
    // Resolve a finished song at tick boundaries.
    // Reaping *other* exhausted assignments here would change the next
    // voice tie-break during an uninterrupted fight or predator animation.
    if (playback_->state == Playback::State::ended) playback_->service();
    return pcm;
}

// recon: snd_timer_mix_four_channels, out_lpt (src/sound/sample_timer.asm)
void Mixer::mix(std::span<resources::Byte> out) {
    SampleFrame reads;
    for (auto& frame : out) {
        if (playback_->advance(&reads)) {
            int sum = 0;
            for (const auto& slot : reads) {
                if (slot.instrument < 0) sum += 128;
                else sum += volume(bank_.data_->samples[slot.instrument].at(slot.position.raw()), slot.attenuation);
            }
            last_ = static_cast<resources::Byte>(sum >> 2);
        }
        frame = last_; // no port write on the interrupt that exhausted a sample
    }
}

}  // namespace simant::audio
