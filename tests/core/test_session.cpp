#include "../../reference/src/session_internal.hpp"
#include "check.hpp"
#include "simant/presentation.hpp"
#include "simant/session.hpp"

using namespace simant;
using Kind = Command::Kind;

static void logical_clock() {
    LogicalClock clock;
    clock.countdown = 7;
    EditInput reads{true, {}, &clock};
    CHECK(next_tick(reads) == 0 && mac_tick(reads) == 0);
    clock.advance();
    CHECK(next_tick(reads) == 1 && mac_tick(reads) == 3 && clock.countdown == 2);
    clock.advance();
    CHECK(clock.countdown == 0 && clock.bios == 0xc005a);
    i32 stamp = 5;
    CHECK(clock.waited_enough(stamp, 8) && stamp == 2); // backwards
    CHECK(!clock.waited_enough(stamp, 8) && stamp == 2);
    clock.wait_dialog(1);
    CHECK(clock.tick == 20 && clock.dialog_stamp == 20);
    clock.delay(1);
    CHECK(clock.tick == 20);
    clock.delay(45);
    CHECK(clock.tick == 35);
    clock.delay(45); // secondary DialogAbortOrCont expires on the third charged poll
    CHECK(clock.tick == 38 && clock.dialog_stamp == 38);
    clock.tick = 0xc0057;
    clock.advance();
    CHECK(clock.bios == 0 && clock.midnight);
    clock.advance();
    CHECK(clock.bios == 1 && clock.midnight);
    clock.tick = u32{0xffffffff};
    CHECK(clock.mac() == -3);
    clock.advance();
    CHECK(clock.tick == 0 && clock.mac() == 0 && clock.bios == 0xc0058);
    clock.charged = 16384;
    CHECK_FAULT(clock.advance());
}

// Synthetic resource inputs, independent of the installed DOS assets.
static void session() {
    Game g;
    SessionSeeds seeds{12345, 0x12345678, {}};
    seeds.startup_ticks[0] = 2;
    seeds.startup_ticks[1] = 3;
    seeds.startup_ticks[2] = 4;
    for (i16 i = 0; i < 64; ++i) g.sine[i] = i * 512;
    g.view.edit_rect[2] = 16 * 20;
    g.view.edit_rect[3] = 16 * 12;
    g.view.prompts = {1, 26};
    g.view.advice = {100, 10};
    CHECK_FAULT(begin_pass(g));
    start_quick(g, seeds);
    const auto& s = g.schedule;
    CHECK(s.clock.tick == 72 + 40 * 18 + 15 * 18);
    CHECK(s.phase == 0 && g.view.columns == 20 && g.view.rows == 13);
    CHECK(s.windows == (std::vector{Window::edit, Window::map, Window::behavior, Window::caste}));
    CHECK_FAULT(start_quick(g, seeds));
    CHECK_FAULT(finish_pass(g));
    CHECK_FAULT(apply_command(g, {Kind::speed, 4}));
    CHECK_FAULT(apply_command(g, {Kind::walk, 0, 63}));
    CHECK_FAULT(apply_command(g, {Kind::close, 0, 0, Window::yard}));

    apply_command(g, {Kind::pause});
    CHECK(!begin_pass(g));
    CHECK_FAULT(begin_pass(g));
    CHECK_FAULT(apply_command(g, {Kind::pause}));
    finish_pass(g);
    CHECK(s.phase == 1 && s.clock.tick == 1063 && s.first_step);
    CHECK(g.clocks.iteration == 1 && g.clocks.game_time == 0);
    apply_command(g, {Kind::pause});
    apply_command(g, {Kind::speed, 3});
    for (i16 phase = 1; phase <= 4; ++phase) {
        CHECK(begin_pass(g));
        CHECK(s.clock.tick == 1063 && s.phase == phase && !s.first_step);
        finish_pass(g);
    }
    CHECK(s.clock.tick == 1064 && g.clocks.game_time == 4);
    apply_command(g, {Kind::speed, 0});
    CHECK(begin_pass(g));
    const auto before = s.clock.tick;
    finish_pass(g);
    CHECK(s.clock.tick == before + 7);
    CHECK(begin_pass(g));
    for (i16 i = 0; i < 8; ++i) g.schedule.clock.advance();
    finish_pass(g); // A synchronous wait does not suppress the first pump.
    CHECK(s.clock.tick == before + 7 + 8 + 1);

    apply_command(g, {Kind::open, 0, 0, Window::yard});
    CHECK(s.windows.front() == Window::yard && !s.open(Window::map));
    CHECK(g.view.mode == 0 && g.view.plane == 0);
    apply_command(g, {Kind::open, 0, 0, Window::map});
    CHECK(s.windows.front() == Window::map && !s.open(Window::yard));
    CHECK(g.view.mode == 1 && g.view.plane == 1);
    apply_command(g, {Kind::map_mode, 8});
    CHECK(g.view.mode == 8);
    apply_command(g, {Kind::map_mode, 8});
    CHECK(g.view.mode == 1);

    // DrawRain consumes 14 pairs per visible DrawYard. With Map already
    // closed only win_Open draws. A swap also draws on both SetMapModeAnt calls.
    apply_command(g, {Kind::close, 0, 0, Window::map});
    g.yard.rain = 1;
    g.creatures.spider.enabled = 0;
    SimRng expected = g.sim;
    for (int draws : {1, 3}) {
        for (int i = 0; i < draws * 14; ++i) {
            expected.below(400);
            expected.below(150);
        }
        apply_command(g, {Kind::open, 0, 0, Window::yard});
        CHECK(g.sim == expected);
        apply_command(g, {Kind::open, 0, 0, Window::map});
    }
    // ProcMenu changes the mode before switching planes. With Yard already
    // open, only SetYardMode draws rain. Repeating the selection draws none.
    for (int previous = 1; previous <= 3; ++previous) {
        apply_command(g, {Kind::yard_mode, i16::wrap(previous)});
        expected = g.sim;
        for (int i = 0; i < 14; ++i) {
            expected.below(400);
            expected.below(150);
        }
        apply_command(g, {Kind::open, 0, 0, Window::yard});
        CHECK(g.view.yard_mode == 0 && g.view.plane == 0 && s.open(Window::yard));
        CHECK(g.sim == expected);
        apply_command(g, {Kind::open, 0, 0, Window::yard});
        CHECK(g.sim == expected);
    }
}

int main() {
    logical_clock();
    session();
    return simant_test::result();
}
