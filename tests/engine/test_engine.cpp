#include "simant/engine.hpp"
#include "simant/step.hpp"
#include <algorithm>
#include <vector>

#include "check.hpp"
#include "simant/engine.hpp"
#include "simant/ant_lists.hpp"
#include "simant/digging.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/observations.hpp"
#include "simant/orders.hpp"
#include "simant/yard.hpp"

using namespace simant;

namespace {
SineTable test_sine() {
    SineTable sine;
    for (unsigned i = 0; i < 64; ++i) sine[i] = static_cast<std::int16_t>(i * 512);
    return sine;
}

Engine start() {
    return Engine(GameType::quick, {123, 12345, 424242}, test_sine());
}

std::vector<std::uint64_t> replay(unsigned chunk, unsigned interval, bool observe) {
    auto engine = start();
    auto& g = engine.fixture_state();
    std::vector<std::uint64_t> log;
    for (unsigned n = 0; n < 840; n += 120) {
        if (observe) engine.apply(Walk{{Plane::black_nest, 32, n % 240 ? 5 : 8}});
        else order_player(g, 2, 32, n % 240 ? i16{5} : i16{8}, false);
        if (n == 240) order_recruit(g, 5);
        if (n == 480) order_release(g, 1);
        for (unsigned i = 0; i < 120; i += chunk) {
            const unsigned steps = std::min(chunk, 120 - i);
            if (interval) CHECK(engine.advance(interval * steps, interval) == steps);
            else CHECK(steps == 1 && engine.step());
            if (observe) {
                const auto before = engine.state_hash();
                const auto requests = g.audio.size();
                (void)overview(g);
                (void)colony_status(g, Side::black);
                (void)cell_state(g, g.player.plane, g.player.x, g.player.y);
                (void)engine.state();
                (void)engine.statistics();
                (void)engine.default_action({Plane::surface, 23, 45});
                (void)engine.player_at({Plane::surface, 23, 45});
                CHECK(before == engine.state_hash() && g.audio.size() == requests);
                g.audio.clear();
            }
        }
        log.push_back(engine.state_hash());
    }
    return log;
}

void clock_and_hash() {
    auto engine = start();
    auto& g = engine.fixture_state();
    CHECK(g.sim.state() == 12345 && g.runtime.state() == 424242);
    CHECK(!g.clocks.iteration && !g.clocks.game_time);
    const auto initial = engine.state_hash();
    const auto s = g.sim;
    g.sim.rand2();
    CHECK(engine.state_hash() != initial);
    g.sim = s;
    const auto r = g.runtime;
    g.runtime.rand();
    CHECK(engine.state_hash() != initial);
    g.runtime = r;
    CHECK(engine.state_hash() == initial);
    CHECK(engine.advance(8) == 0 && engine.state_hash() != initial);
    CHECK(engine.advance(1) == 1 && g.clocks.game_time == 1);
    CHECK(g.clocks.iteration == 1 && g.audio_tick() == 3);
    CHECK(g.mac_time() == 9);
    CHECK(g.yard.cat_delay == 209 && g.yard.bird_delay == 21);
    StepInput input{};
    input.mac = g.mac_time();
    send_boy_msg(g, input, 1);
    CHECK(g.yard.boy_message_count == 309);
    CHECK(engine.state().environment.speech == SpeechKey::needs_mowing);
    CHECK(std::get<HumanMessage>(g.events.back().data).message == SpeechKey::needs_mowing);
    CHECK(engine.advance(33 * 9) == 33 && g.yard.boy_message);
    CHECK(engine.step() && !g.yard.boy_message);
    try { engine.advance(1, 0); CHECK(false); }
    catch (const std::invalid_argument&) {}
    g.over = 1;
    CHECK(!engine.step() && !engine.advance(600));
}

void yard_outputs() {
    auto engine = start();
    auto& g = engine.fixture_state();
    for (int phase = 0; phase <= 5; ++phase) {
        g.yard.boy_here = i16::wrap(phase);
        CHECK(engine.state().environment.pushing_mower() == (phase == 3 || phase == 4));
    }
    g.yard.patch[0] = 11;
    for (int route : {20, 21}) {
        g.yard.node_number = i16::wrap(route);
        g.yard.node_count = 0;
        for (int i = 1; i <= (route == 20 ? 7 : 4); ++i) {
            engine.take_events();
            engine.take_transitions();
            engine.take_audio();
            play_sound(g, AudioCue::reject);
            sim_kid_inside(g, {});
            play_song(g, AudioCue::ant_theme_one);
            const auto audio = engine.take_audio();
            const auto events = engine.take_events();
            const auto moves = engine.take_transitions();
            const bool door = route == 20 ? i == 3 || i == 6 : i == 1 || i == 3;
            CHECK(events.size() == (door ? 1u : 0u));
            if (door && !events.empty()) CHECK(std::holds_alternative<DoorMovement>(events.front().data));
            CHECK(audio.size() == 2);
            if (audio.size() == 2) {
                CHECK(!audio.front().events_before && !audio.front().transitions_before);
                CHECK(audio.back().events_before == events.size());
                CHECK(audio.back().transitions_before == moves.size());
            }
        }
    }
}

void theme_and_bark() {
    auto engine = start();
    auto& g = engine.fixture_state();
    // TryAntTheme threshold 0x1c20 = 7200 private ticks.
    g.clocks.iteration = 2399;
    g.audio.clear();
    try_theme(g);
    CHECK(g.audio.empty());
    ++g.clocks.iteration;
    try_theme(g);
    try_theme(g);
    StepInput input{};
    input.mac = g.mac_time();
    g.sim.seed(1);
    make_bark(g, input, 1);
    make_bark(g, input, 1);
    CHECK(g.sim.state() == 2 && g.yard.dog_bark_delay == 21662);
    CHECK(g.audio.size() == 2);
    if (g.audio.size() == 2) {
        CHECK(g.audio[0].cue == AudioCue::ant_theme_two && g.audio[0].tick == 7200);
        CHECK(g.audio[1].cue == AudioCue::bark_one && g.audio[1].tick == 7200);
    }
}

// MagnifyMenu uses the visible marker and the last surface position match.
// The two can differ, and neither replaces the individual lookup.
void layers() {
    auto engine = start();
    auto& g = engine.fixture_state();
    add_surface_ant(g, 14, 8, 0x10, 2, 0);
    const auto worker = subject(g, 1, g.surface.ants.end - 1);
    add_surface_ant(g, 14, 8, 0x83, 8, 0);
    const auto brood = subject(g, 1, g.surface.ants.end - 1);
    g.surface.terrain[14][8] = 0x4b;
    g.surface.alarm[7][4] = 231;
    g.black.home_scent[7][4] = 255;
    g.red.trail_scent[7][4] = 17;
    g.black.nest.terrain[12][47] = 0;
    g.black.nest.terrain[13][47] = 0x2e;
    add_water(g, 47);
    g.black.nest.terrain[15][0] = 0x18;
    g.black.nest.holes[15] = 23;
    const auto before = engine.state_hash();
    const auto cell = engine.inspect({Plane::surface, 14, 8}).value();
    CHECK(cell.food == 4 && cell.occupant->id == brood && cell.occupant->brood_phase == 3);
    CHECK(engine.individual(worker)->activity == Activity::foraging);
    CHECK(engine.individual(brood)->brood_phase == 3);
    CHECK(cell.scent->alarm == 231 && cell.scent->black_home == 255);
    CHECK(engine.inspect({Plane::surface, 15, 9})->scent->red_trail == 17);
    CHECK(engine.inspect({Plane::black_nest, 12, 47})->terrain == Terrain::flooded_tunnel);
    CHECK(engine.inspect({Plane::black_nest, 13, 47})->terrain == Terrain::flooded_soil);
    CHECK(engine.inspect({Plane::black_nest, 15, 0})->entrance->surface_x == 23);
    CHECK(!engine.inspect({Plane::black_nest, 64, 0}) && !engine.inspect({Plane::yard, 0, 0}));
    CHECK(engine.state().red.larvae == 1);
    CHECK(before == engine.state_hash());

    // DoAntMoveY checks the terrain set before either electrical contact.
    const Location contact{Plane::surface, 7, 5};
    g.surface.terrain[7][5] = 0x76;
    CHECK(engine.inspect(contact)->terrain == Terrain::rain);
    g.surface.terrain_set = 1;
    CHECK(engine.inspect(contact)->terrain == Terrain::live_outlet);
    g.surface.terrain[7][5] = 0x78;
    CHECK(engine.inspect(contact)->terrain == Terrain::live_outlet);
    g.surface.terrain[7][5] = 0x77;
    CHECK(engine.inspect(contact)->terrain == Terrain::house_obstacle);
}

// SmoothEdgesB/R write the selected mask to the nest before DoCalcTile.
// Check the stored variants, before the resource bank conversion.
void artwork() {
    auto engine = start();
    auto& g = engine.fixture_state();
    for (auto plane : {Plane::black_nest,Plane::red_nest}) {
        auto& nest = plane == Plane::black_nest ? g.black.nest : g.red.nest;
        auto& t = nest.terrain;
        for (int mask = 0; mask < 16; ++mask) {
            t[20][19] = u8::wrap(mask & 1 ? 32 : 0);
            t[21][20] = u8::wrap(mask & 2 ? 79 : 0);
            t[20][21] = u8::wrap(mask & 4 ? 47 : 0);
            t[19][20] = u8::wrap(mask & 8 ? 94 : 0);
            for (bool wet : {false,true}) {
                t[20][20] = u8::wrap(wet ? 79 : 32);
                smooth_edges(g,nest,20,20);
                const auto before = engine.state_hash();
                const auto variant = engine.inspect({plane,20,20})->terrain_variant;
                if (!wet && !mask) CHECK(variant <= 7);
                else CHECK(variant == (wet ? 78 : 31) + mask);
                CHECK(before == engine.state_hash());
            }
        }
    }
    g.surface.terrain_set = 1;
    CHECK(engine.plane(Plane::red_nest)->house);
    g.surface.life[7][8] = 0xdb;
    CHECK(engine.inspect({Plane::surface,7,8})->occupant->mark == AntMark::unnamed_a);
    CHECK(engine.inspect({Plane::surface,7,8})->occupant->heading == Heading::south_east);
    g.surface.life[7][8] = 0x7b;
    CHECK(engine.inspect({Plane::surface,7,8})->occupant->mark == AntMark::unnamed_b);
    g.surface.life[7][8] = 0xfe;
    g.player.type = 0x10;
    g.player.direction = 5;
    const auto residual = engine.inspect({Plane::surface,7,8})->occupant.value();
    CHECK(residual.controlled && residual.caste == Caste::worker && residual.part == Segment::tail);
    CHECK(residual.heading == Heading::south_west);
    auto& spider = g.creatures.spider;
    spider.enabled = 1;
    spider.mode = 1;
    spider.cycle = 513;
    CHECK(engine.state().spider->motion_phase == 1);
    spider.mode = 5;
    spider.cycle = 3;
    CHECK(engine.state().spider->motion_phase == 3);
}

// HistUpdate caps the scaling interval at 63. drawHistGraph traverses all 64.
void statistics() {
    auto engine = start();
    auto& g = engine.fixture_state();
    for (i16 i = 1; i <= 70; ++i) {
        g.black.adults = i;
        g.red.health = i;
        g.black.eaten = i * 2;
        g.black.expired = i * 3;
        history_update(g);
        if (i == 1) {
            const auto first = engine.statistics();
            CHECK(first.history.size() == 1);
            CHECK(first.retained_history[62].black_population == 0);
            CHECK(first.retained_history[63].black_population == 1);
        }
    }
    const auto before = engine.state_hash();
    const auto stats = engine.statistics();
    CHECK(stats.history.size() == 63 && stats.history.front().black_population == 8);
    CHECK(stats.history.back().black_eaten == 140 && stats.history.back().black_expired == 210);
    CHECK(stats.history.back().red_health == 70 && stats.history.back().black_population == 70);
    CHECK(engine.state().player.health == g.player.health.raw());
    CHECK(engine.state().type == GameType::quick && !engine.state().winner);
    CHECK(stats.score == score_dialog(g).total.raw());
    CHECK(engine.state().black.adults == 70 && engine.yard()[11][8].current);
    CHECK(before == engine.state_hash());
    engine.take_events();
    engine.take_audio();
    engine.take_transitions();
    auto loaded = Engine::load(engine.save(), test_sine());
    CHECK(std::holds_alternative<Engine>(loaded));
    auto restored = std::get<Engine>(loaded).statistics();
    CHECK(restored.history.size() == 63 && restored.history.front().black_population == 8);
    for (int j = 0; j < 64; ++j) {
        const auto index = static_cast<std::size_t>(j);
        CHECK(stats.retained_history[index].black_population == 7 + j);
        CHECK(restored.retained_history[index].black_expired == 3 * (7 + j));
    }
}

void pause_walk() {
    auto engine = start();
    auto& g = engine.fixture_state();
    pause_game(g, 1);
    const auto before = engine.state_hash();
    CHECK(!engine.step() && !engine.advance(1000) && engine.state_hash() == before);
    CHECK(!g.clocks.iteration && !g.clocks.game_time);
    CHECK(g.sim.state() == 12345 && g.runtime.state() == 424242);
    order_player(g, 2, g.player.x, g.player.y + 1, true);
    CHECK(g.player.move);
    start_life_transfer(g);
    CHECK(!engine.step());
    end_selection(g);
    const auto steps = engine.advance(900);
    CHECK(steps > 0 && steps < 100 && !g.player.move && g.clocks.paused);
    CHECK(g.clocks.game_time.raw() == steps && g.clocks.yard_cycle.raw() + 1 == static_cast<int>(steps));
    CHECK(!engine.step());
    pause_game(g, 0);
    CHECK(!engine.advance(8) && engine.advance(1) == 1);
}
}  // namespace

int main() {
    const auto expected = replay(1, 9, false);
    CHECK(expected == replay(1, 9, false));
    CHECK(expected == replay(1, 0, true));
    CHECK(expected == replay(7, 9, false));
    CHECK(expected == replay(60, 9, false));
    CHECK(expected == replay(7, 21, false));
    CHECK(expected == replay(60, 1, false));
    clock_and_hash();
    theme_and_bark();
    yard_outputs();
    layers();
    artwork();
    statistics();
    pause_walk();
    return simant_test::result();
}
