#include "check.hpp"
#include "playback.hpp"
#include "simant/mixer.hpp"
#include "simant/controls.hpp"
#include <utility>

using namespace simant;
using namespace simant::audio;

int main() try {
    SoundRandom stream(12345);
    SimRng expected(12345);
    for (int n = 0; n < 128; ++n) {
        CHECK(stream.below(2) == expected.rand2().raw());
        CHECK(stream.below(64) == expected.rand64().raw());
    }
    CHECK(sound_id(AudioCue::ant_theme_two) == 10004);
    CHECK(sound_id(AudioCue::bark_one) == 21);
    CHECK(sound_id(AudioCue::meow) == 13 && sound_id(AudioCue::eat) == 44);
    AudioData data;
    data.lengths.fill(2000);
    auto& song = data.songs[10001];
    song.notes.push_back({5, 0, 60, 127});
    song.notes.push_back({5, 1, 60, 127});
    song.notes.push_back({6, 1, 60, 1});
    song.end = 7;

    Simulation g;
    Playback p;
    auto& v = p.voices;
    play_sound(g, AudioCue::reject);
    CHECK(!v[0].playing && g.audio.size() == 1);
    p.data = &data;
    g.audio.clear();
    auto flush = [&] {
        for (const auto& r : std::exchange(g.audio, {})) p.dispatch(r);
    };
    // Arbitrary instruments and synthetic songs belong to the backend.
    auto sound = [&](int id) { p.dispatch(PlaybackRequest{AudioRequest::Kind::effect, id, 0}); };
    auto music = [&](int id) { p.dispatch(PlaybackRequest{AudioRequest::Kind::music, id, 0}); };
    g.controls.effects = 0;
    play_sound(g, AudioCue::reject);
    flush();
    CHECK(!v[0].playing && g.audio.empty());
    g.controls.effects = 1;
    play_sound(g, AudioCue::reject);
    flush();
    CHECK(v[0].playing && v[0].instrument == 1);
    g.controls.music = 0;
    play_song(g, AudioCue::ant_theme_one);
    flush();
    CHECK(p.done());
    g.controls.effects = g.controls.music = 1;
    sound(2);
    CHECK(v[1].instrument == 2 && v[1].note == 60 && v[1].step == 256);
    stop_music(g);
    flush();
    CHECK(v[0].playing && v[1].playing);
    sound(4);
    sound(5);
    sound(17);
    CHECK(v[0].instrument == 1 && v[0].age == 4 && v[3].age == 1);
    v[2].age = 255;
    sound(6);
    CHECK(v[2].instrument == 6 && v[2].age == 0);
    music(10001);
    CHECK(v[0].playing && p.song == 10001);
    for (int i = 0; i < 79; ++i) p.advance();
    CHECK(p.elapsed == 4 && v[0].instrument == 1);
    p.advance();
    CHECK(v[0].instrument == 25 && v[0].priority == 7 && v[1].age == 5);
    for (int i = 0; i < 16; ++i) p.advance();
    CHECK(!v[0].playing && !v[0].priority && v[0].age == 15);
    for (int i = 0; i < 16; ++i) p.advance();
    CHECK(p.state == Playback::State::ended && v[1].playing);
    p.service();
    CHECK(p.done() && !v[1].playing);
    music(10001);
    sound(55);
    CHECK(v[0].instrument == 10 && v[0].priority == 4 && v[0].note == 100);
    music(10001);
    CHECK(!v[0].playing && !p.elapsed);
    CHECK_FAULT(music(999));
    CHECK(p.done());
    CHECK_FAULT(sound(56));

    p = Playback{};
    p.data = &data;
    data.lengths[1] = 3;
    sound(1);
    sound(2);
    CHECK(p.advance() && v[0].position == 1);
    CHECK(!p.advance() && !v[0].playing && v[1].position == 1);
    CHECK(v[0].priority == 3);
    sound(17);
    CHECK(!v[0].priority && v[2].instrument == 17); // older unused slot wins the tie
    // A note-off releases every matching assignment, even an effect.
    p = Playback{};
    p.data = &data;
    auto& unison = data.songs[2];
    unison.notes.push_back({5, 1, 60, 100});
    unison.notes.push_back({6, 1, 60, 0});
    unison.end = 7;
    sound(25);
    music(2);
    for (int i = 0; i < 80; ++i) p.advance();
    CHECK(v[0].playing && v[1].playing);
    for (int i = 0; i < 16; ++i) p.advance();
    CHECK(!v[0].playing && !v[1].playing);
    set_music(g, 0);
    flush();
    CHECK(p.done() && !g.controls.music);
    set_music(g, 1);
    flush();
    CHECK(p.done() && g.controls.music);

    return simant_test::result();
} catch (const std::exception& e) {
    std::fprintf(stderr, "%s\n", e.what());
    return 1;
}
