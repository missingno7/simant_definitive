#include "check.hpp"
#include "simant/playback.hpp"
#include "simant/game_commands.hpp"
#include "simant/control_commands.hpp"

using namespace simant;
using namespace simant::audio;

int main() try {
    AudioData data;
    data.lengths.fill(2000);
    auto& song = data.songs[10001];
    song.notes.push_back({5, 0, 60, 127});
    song.notes.push_back({5, 1, 60, 127});
    song.notes.push_back({6, 1, 60, 1});
    song.end = 7;

    Game g;
    Playback p;
    auto& v = p.voices;
    effect(g, "myBeginSound", {1, 0, 0});
    CHECK(!v[0].playing && g.audio.size() == 1);
    p.data = &data;
    g.audio.clear();
    auto flush = [&] {
        for (const auto& r : take_audio_requests(g)) p.dispatch(r);
    };
    auto send = [&](std::string_view api, std::initializer_list<EffectArg> args = {}) {
        effect(g, api, args);
        flush();
    };
    AudioTrace trace;
    g.audio_trace = &trace;
    g.controls.effects = 0;
    send("myBeginSound", {1, 0, 0});
    CHECK(!v[0].playing && !trace.calls.back().effects);
    send("snd_start_effect_one_if_music");
    CHECK(v[0].playing && v[0].instrument == 1);
    g.controls.music = 0;
    send("myBeginSong", {10001, 126});
    CHECK(p.done());
    g.controls.effects = g.controls.music = 1;
    send("myBeginSoundReverse", {2, -1, 7});
    CHECK(v[1].instrument == 2 && v[1].note == 60 && v[1].step == 256);
    send("StopSong");
    CHECK(v[0].playing && v[1].playing);
    send("myBeginSound", {4, 0, 0});
    send("myBeginSound", {5, 0, 0});
    send("myBeginSound", {17, 0, 0});
    CHECK(v[0].instrument == 1 && v[0].age == 4 && v[3].age == 1);
    v[2].age = 255;
    send("myBeginSound", {6, 0, 0});
    CHECK(v[2].instrument == 6 && v[2].age == 0);
    send("myBeginSong", {10001, 0});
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
    send("myBeginSong", {10001, 0});
    send("myBeginSound", {55, 0, 0});
    CHECK(v[0].instrument == 10 && v[0].priority == 4 && v[0].note == 100);
    send("myBeginSong", {10001, 0});
    CHECK(!v[0].playing && !p.elapsed);
    CHECK_FAULT(send("myBeginSong", {999, 0}));
    CHECK(p.done());
    CHECK_FAULT(send("myBeginSound", {56, 0, 0}));

    p = Playback{};
    p.data = &data;
    data.lengths[1] = 3;
    send("myBeginSound", {1, 0, 0});
    send("myBeginSound", {2, 0, 0});
    CHECK(p.advance() && v[0].position == 1);
    CHECK(!p.advance() && !v[0].playing && v[1].position == 1);
    CHECK(v[0].priority == 3);
    send("myBeginSound", {17, 0, 0});
    CHECK(!v[0].priority && v[2].instrument == 17); // older unused slot wins the tie
    // A note-off releases every matching assignment, even an effect.
    p = Playback{};
    p.data = &data;
    auto& unison = data.songs[2];
    unison.notes.push_back({5, 1, 60, 100});
    unison.notes.push_back({6, 1, 60, 0});
    unison.end = 7;
    send("myBeginSound", {25, 0, 0});
    send("myBeginSong", {2, 0});
    for (int i = 0; i < 80; ++i) p.advance();
    CHECK(v[0].playing && v[1].playing);
    for (int i = 0; i < 16; ++i) p.advance();
    CHECK(!v[0].playing && !v[1].playing);
    toggle_option(g, option::music);
    flush();
    CHECK(p.done() && !g.controls.music);
    toggle_option(g, option::music);
    flush();
    CHECK(p.done() && g.controls.music);

    // In logical-v2 both dismissals spend the same single draw. The early
    // dismissal leaves the result song alone. The later one hears its theme.
    data.songs[10010].end = 40;
    data.songs[10003].end = data.songs[10004].end = 500;
    for (int ticks : {0, 1, 3}) {
        Game panel;
        panel.view.edit_rect[2] = 320;
        panel.view.edit_rect[3] = 192;
        panel.sim.seed(123);
        auto expected = panel.sim;
        const i16 theme = 10003 + expected.rand2();
        open_end_dialog(panel);
        continue_end_dialog(panel, u16::wrap(ticks));
        CHECK(panel.sim == expected);
        CHECK(panel.schedule.clock.tick == u32::wrap(ticks));
        constexpr i16 intro = 10010;
        CHECK(panel.audio.size() == 3);
        Playback output;
        output.data = &data;
        u32 tick = 0;
        for (const auto& r : panel.audio) {
            while (tick < r.tick) {
                for (u32 n = output.frames(1); n; --n) output.advance();
                output.service();
                ++tick;
            }
            output.dispatch(r);
        }
        CHECK(output.song == (ticks < 3 ? intro : theme));
        CHECK(output.pending_music.empty());
    }
    return simant_test::result();
} catch (const std::exception& e) {
    std::fprintf(stderr, "%s\n", e.what());
    return 1;
}
