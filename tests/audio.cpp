#include "check.hpp"
#include "simant/mixer.hpp"
#include "simant/oracle/json.hpp"
#include "simant/presentation.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <set>

using namespace simant;

namespace {

using oracle::Json;
using resources::Bytes;

using audio::Playback;
using audio::AudioData;
using audio::SongNote;
using Kind = AudioRequest::Kind;

void effects(const audio::Bank& bank, const Json& compiled) {
    const auto& lpt = compiled.at("banks").at("snd_lpt_instruments").array();
    const auto& samples = compiled.at("samples");
    const auto& steps = compiled.at("sample_pitch").at("steps").array();
    CHECK(lpt.size() == 56 && lpt.back().null());
    CHECK(compiled.at("effects").array().size() == 56);
    for (const auto& row : compiled.at("effects").array()) {
        audio::Mixer mixer(bank);
        mixer.dispatch({Kind::effect, i16::wrap(row.at("id").integer()), 0});
        const auto& v = mixer.playback().voices[0];
        CHECK(v.playing && v.priority.raw() == row.at("priority").integer());
        CHECK(v.note.raw() == row.at("note").integer());
        CHECK(v.instrument.raw() == row.at("instrument").integer());
        CHECK(row.at("volume").integer() == 127 && !v.attenuation);
        const auto& descriptor = lpt.at(static_cast<std::size_t>(v.instrument.raw()));
        CHECK(descriptor.at("kind").str() == "SND_DAC");
        CHECK(descriptor.at("pcm").integer() == v.instrument.raw());
        const auto& sample = samples.at(descriptor.at("descriptor").str());
        CHECK(sample.at("pcm").integer() == descriptor.at("pcm").integer());
        CHECK(!sample.at("looped").integer());
        const auto pitch = v.note.raw() + sample.at("tune").integer();
        const auto shift = pitch / 12 - sample.at("octave").integer();
        auto step = steps.at(static_cast<std::size_t>(pitch % 12)).integer();
        if (shift < 0) step >>= -shift;
        else step <<= shift;
        CHECK(step == v.step.raw());
    }
}

void channels(const audio::Bank& bank, const Json& compiled) {
    AudioData data;
    data.lengths = bank.data.lengths;
    auto& song = data.songs[1];
    song.end = 6;
    for (const auto& row : compiled.at("channels").array()) {
        const auto channel = i16::wrap(row.at("channel").integer());
        song.notes.assign(1, SongNote{5, channel, 60, 127});
        Playback p;
        p.data = &data;
        p.dispatch({Kind::music, 1, 0});
        for (int i = 0; i < 81; ++i) p.advance();
        CHECK(p.elapsed == 5);
        const auto& v = p.voices[0];
        CHECK(v.priority.raw() == row.at("priority").integer());
        if (v.priority) CHECK(v.instrument.raw() == row.at("instrument").integer());
        else CHECK(!v.playing && v.age == 15);
    }
}

void songs(const audio::Bank& bank, const resources::Database& db, const Json& model) {
    CHECK(bank.data.songs.size() == model.at("songs").array().size());
    std::set<std::int64_t> streams;
    for (const auto& row : model.at("songs").array()) {
        const auto id = i16::wrap(row.at("id").integer());
        const auto& header = std::get<resources::Song>(db.at(18, id.raw()).value);
        CHECK(header.midi_id == row.at("midi").integer());
        CHECK(header.transpose == row.at("transpose").integer());
        streams.insert(header.midi_id);
        const auto& song = bank.data.songs.at(id);
        CHECK(song.end.raw() == row.at("completion_countdowns").integer());
        std::set<std::int64_t> expected, actual;
        for (const auto& c : row.at("note_channels").array()) expected.insert(c.integer());
        for (const auto& note : song.notes) actual.insert(note.channel.raw());
        CHECK(expected == actual);

        audio::Mixer mixer(bank);
        mixer.dispatch({Kind::music, id, 0});
        Bytes pcm(1024);
        bool heard = false;
        const auto& p = mixer.playback();
        for (std::size_t buffers = 0; buffers <= song.end.raw() / 64 + 1 &&
             p.state == Playback::State::active; ++buffers) {
            mixer.mix(pcm);
            if (std::ranges::any_of(pcm, [](auto b) { return b != 128; })) heard = true;
        }
        CHECK(heard);
        CHECK(p.elapsed == song.end && p.state == Playback::State::ended);
        mixer.render_tick();
        CHECK(p.done());
    }
    CHECK(streams.size() == 30);
}

void buffers(const audio::Bank& bank) {
    Game g;
    g.controls.music = g.controls.effects = 0;
    effect(g, "myBeginSong", {10001, 126});
    effect(g, "myBeginSound", {1, 0, 0});
    audio::Mixer off(bank);
    for (const auto& r : g.audio) off.dispatch(r);
    Bytes silent(4096);
    off.mix(silent);
    CHECK(silent == Bytes(silent.size(), 128));

    // First fetch is after increment. One full-level voice, three silent slots.
    audio::Mixer solo(bank);
    solo.dispatch({Kind::effect, 1, 0});
    Bytes pcm(100);
    solo.mix(pcm);
    for (std::size_t i = 0; i < pcm.size(); ++i)
        CHECK(pcm[i] == (bank.samples[1][i + 1] + 3 * 128) / 4);

    g.audio.clear();
    g.controls.music = g.controls.effects = 1;
    effect(g, "myBeginSong", {10001, 126});
    g.schedule.clock.tick = 11;
    effect(g, "myBeginSound", {1, 0, 0});
    g.schedule.clock.tick = 15;
    effect(g, "myBeginSong", {11015, 126});
    g.schedule.clock.tick = 30;
    Playback expected;
    expected.data = &bank.data;
    u32 cursor = 0;
    for (const auto& r : g.audio) {
        for (auto n = expected.frames(r.tick - cursor); n; --n) expected.advance();
        cursor = r.tick;
        expected.dispatch(r);
    }
    for (auto n = expected.frames(g.schedule.clock.tick - cursor); n; --n) expected.advance();
    expected.service();
    auto render = [&](std::size_t chunk) {
        audio::Mixer mixer(bank);
        u32 tick = 0;
        Bytes result;
        auto advance = [&](u32 until) {
            auto n = mixer.frames(until - tick);
            tick = until;
            while (n) {
                const auto size = std::min(n, chunk);
                result.resize(result.size() + size);
                mixer.mix(std::span(result).last(size));
                n -= size;
            }
        };
        for (const auto& r : g.audio) {
            advance(r.tick);
            mixer.dispatch(r);
        }
        advance(g.schedule.clock.tick);
        CHECK(mixer.playback().elapsed == expected.elapsed);
        CHECK(mixer.playback().song == expected.song);
        return result;
    };
    const auto reference = render(65536);
    CHECK(reference.size() == 30 * 65536 / 214);
    CHECK(reference == render(1));
    CHECK(reference == render(137));
}

}  // namespace

int main() {
    const auto* assets = std::getenv("SIMANT_ASSETS");
    const auto* vectors = std::getenv("SIMANT_VECTORS");
    if (!assets || !vectors) return 77;
    const auto model = oracle::read_json(std::filesystem::path(vectors).parent_path() / "export/audio.json");
    const auto db = resources::read_database(assets, "SOUND");
    CHECK(db.records.size() == 120);
    const audio::Bank bank(db);
    std::size_t bytes = 0;
    for (const auto& sample : bank.samples) bytes += sample.size();
    CHECK(bytes == 153816); // tests/resources/manifest.txt, less 57 delta tables
    effects(bank, model.at("compiled"));
    channels(bank, model.at("compiled"));
    songs(bank, db, model);
    buffers(bank);
    std::cout << bank.samples.size() << " samples, " << bytes << " bytes, "
              << bank.data.songs.size() << " songs\n";
    return simant_test::result();
}
