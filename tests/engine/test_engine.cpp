#include "access.hpp"
#include <algorithm>
#include <vector>

#include "check.hpp"
#include "simant/engine.hpp"
#include "simant/life_tiles.hpp"
#include "simant/observations.hpp"
#include "simant/orders.hpp"
#include "simant/yard.hpp"

using namespace simant;

namespace {
Engine start() {
    Array<i16, 64> sine;
    for (i16 i = 0; i < 64; ++i) sine[i] = i * 512;
    return Engine(game_type::quick, {123, 12345, 424242}, sine);
}

std::vector<std::uint64_t> replay(unsigned chunk, unsigned interval, bool observe) {
    auto engine = start();
    auto& g = EngineTestAccess::state(engine);
    std::vector<std::uint64_t> log;
    for (unsigned n = 0; n < 840; n += 120) {
        if (observe) engine.order({Plane::black_nest, 32, n % 240 ? 5 : 8}, false);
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
                (void)player_status(g);
                (void)colony_status(g, Side::black);
                (void)cell_state(g, g.player.plane, g.player.x, g.player.y);
                (void)tools(g);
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
    auto& g = EngineTestAccess::state(engine);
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
    CHECK(engine.advance(33 * 9) == 33 && g.yard.boy_message);
    CHECK(engine.step() && !g.yard.boy_message);
    CHECK_FAULT(engine.advance(1, 0));
    g.over = 1;
    CHECK(!engine.step() && !engine.advance(600));
}

void theme_and_bark() {
    auto engine = start();
    auto& g = EngineTestAccess::state(engine);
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
        CHECK(g.audio[0].id == 10004 && g.audio[0].tick == 7200);
        CHECK(g.audio[1].id == 0x15 && g.audio[1].tick == 7200);
    }
}

void pause_walk() {
    auto engine = start();
    auto& g = EngineTestAccess::state(engine);
    pause_game(g, 1);
    const auto before = engine.state_hash();
    CHECK(!engine.step() && !engine.advance(1000) && engine.state_hash() == before);
    CHECK(!g.clocks.iteration && !g.clocks.game_time);
    CHECK(g.sim.state() == 12345 && g.runtime.state() == 424242);
    order_player(g, 2, g.player.x, g.player.y + 1, true);
    CHECK(g.player.move);
    start_life_transfer(g);
    CHECK(!engine.step());
    end_life_transfer_mode(g);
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
    pause_walk();
    return simant_test::result();
}
