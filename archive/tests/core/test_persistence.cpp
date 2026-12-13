#include "../../reference/src/session_internal.hpp"
#include <algorithm>
#include <string_view>
#include "engine/roster.hpp"

#include "check.hpp"
#include "simant/session.hpp"
#include "simant/world_generation.hpp"

namespace {
using namespace simant;
using Kind = Command::Kind;

// Synthetic resource inputs, as in test_session.
Game recipient() {
    Game g;
    for (i16 i = 0; i < 64; ++i) g.sine[i] = i * 512;
    g.view.edit_rect[2] = 320;
    g.view.edit_rect[3] = 192;
    g.view.prompts = {1, 26};
    g.view.advice = {100, 6};
    return g;
}

Game world() {
    Game g = recipient();
    start_quick(g, {12345, 0x12345678, {}});
    return g;
}

void records() {
    auto from = world();
    from.dirty = 1;
    from.surface.terrain[0][0] = 0xa5;
    from.yard.red[2][0] = 0x80;
    from.yard.red[11][15] = 0xee;
    from.yard.seeds[15][11] = -2;
    from.black.eaten = -1234567;
    from.clocks.game_time = u32{0x89abcdef};
    from.view.surface[0] = -2;
    from.view.surface[1] = 0x1234;
    from.history.graph_colors[19] = 20;
    from.history.graph_colors[20] = 21;
    from.history.graph_colors[39] = 40;
    from.history.graph_colors[40] = 41;
    from.controls.autotrack = -1;
    from.controls.music = 0;
    from.controls.effects = 3;
    from.controls.picture_dialogs = 4;
    from.controls.messages = 5;
    from.controls.silly = 6;
    from.surface.next_feed = -70;
    from.initiator.active = 9;
    const auto expected = save(from);
    CHECK(from.dirty == 1);
    SaveBytes data;
    CHECK_FAULT(apply_command(from, {Kind::save}));
    apply_command(from, {.kind = Kind::save, .buffer = &data});
    CHECK(from.dirty == 0 && data == expected);
    CHECK(data.size() == 48386);
    CHECK(data.at(0) == 0xa5);
    CHECK(data.at(45168) == 0x80 && data.at(45327) == 0xee);
    CHECK(data.at(45710) == 0xfe && data.at(45711) == 0xff);
    CHECK(data.at(45740) == 0xef && data.at(45743) == 0x89);
    CHECK(data.at(45784) == 0xfe && data.at(45785) == 0xff);
    CHECK(data.at(45786) == 0x34 && data.at(45787) == 0x12);
    CHECK(data.at(47942) == 21 && data.at(47961) == 40);
    CHECK(data.at(47962) == 255 && data.at(47963) == 255);
    CHECK(data.at(47964) == 0 && data.at(47966) == 3 && data.at(47968) == 4);
    CHECK(data.at(47970) == 5 && data.at(47972) == 6);
    CHECK(data.at(48220) == 186 && data.at(48378) == 9);

    auto g = recipient();
    g.dirty = 1;
    g.history.graph_colors[19] = 111;
    g.history.graph_colors[40] = 112;
    g.controls.silly_tail[0] = 77;
    data.push_back(42); // overwriting a longer file leaves a tail
    CHECK_FAULT(apply_command(g, {Kind::load}));
    apply_command(g, {.kind = Kind::load, .buffer = &data});
    CHECK(g.type == game_type::quick && g.clocks.paused && !g.dirty);
    CHECK(g.clocks.game_time == from.clocks.game_time && g.black.eaten == -1234567);
    CHECK(g.view.surface == from.view.surface && g.yard.seeds == from.yard.seeds);
    CHECK(g.yard.red == from.yard.red);
    CHECK(g.history.graph_colors[19] == 111 && g.history.graph_colors[40] == 112);
    CHECK(g.history.graph_colors[20] == 21 && g.history.graph_colors[39] == 40);
    CHECK(g.controls.silly == 6 && g.controls.silly_tail[0] == 77);
    CHECK(g.surface.next_feed == -70 && g.initiator.active == 9);
    CHECK(g.schedule.open(Window::map) && g.schedule.windows.front() == Window::edit);
    CHECK(g.view.edit_message == g.view.prompts.first + 2);
    CHECK(!begin_pass(g));
    CHECK_FAULT(apply_command(g, {.kind = Kind::load, .buffer = &data}));
    CHECK_FAULT(apply_command(g, {.kind = Kind::save, .buffer = &data}));
    finish_pass(g);
}

void selected_file() {
    auto g = world();
    auto& clock = g.schedule.clock;
    const auto now = clock.tick;
    const auto stamp = clock.dialog_stamp;
    const auto windows = g.schedule.windows;
    SaveBytes data;
    Command file{Kind::save};
    file.file_select = true;
    file.buffer = &data;
    apply_command(g, file);
    CHECK(clock.tick == now + 0x21c && clock.dialog_stamp == stamp);
    CHECK(!g.dirty && g.schedule.windows == windows);
    g.dirty = 1;
    file.kind = Kind::load;
    apply_command(g, file);
    CHECK(clock.tick == now + 0x21c && clock.dialog_stamp == stamp);
    // SetDefaultWindows raises Caste and Behavior, leaves an already open
    // Map where it is, then raises Edit.
    const std::vector<Window> restored{Window::edit, Window::behavior, Window::caste, Window::map};
    CHECK(g.clocks.paused && !g.dirty && g.schedule.windows == restored);
}

// Reduced from soak seed 220. The queen dies between censuses. Loading
// the saved Yard over Map closes the census pictures before SetDefaultWindows.
void load_yard_with_queen_notice() {
    Game g = recipient();
    SessionSeeds seeds{5, 0x12345678, {}};
    seeds.startup_ticks[0] = 2;
    seeds.startup_ticks[1] = 3;
    seeds.startup_ticks[2] = 4;
    start_quick(g, seeds);
    apply_command(g, {.kind = Kind::cheat, .cheat = Cheat::kill_red_colony});
    apply_command(g, {Kind::yard_mode, 0});
    CHECK(begin_pass(g));
    finish_pass(g);
    CHECK(g.red.castes[5] && !g.over && g.schedule.open(Window::yard));
    SaveBytes data;
    apply_command(g, {.kind = Kind::save, .buffer = &data, .file_select = true});
    apply_command(g, {Kind::open, 0, 0, Window::map});
    apply_command(g, {.kind = Kind::load, .buffer = &data, .file_select = true});
    CHECK(g.over && g.black_won && !g.red.castes[5] && g.clocks.paused);
    CHECK(g.schedule.open(Window::map) && !g.schedule.open(Window::yard));
    CHECK(g.view.plane == 1 && g.view.mode == 1 && g.schedule.windows.front() == Window::edit);
}

void lists() {
    auto from = world();
    auto& a = from.surface.ants;
    a.end = 1000;
    a.x.fill(0);
    a.y.fill(0);
    a.type.fill(0);
    a.x[1] = a.x[2] = 12;
    a.y[1] = a.y[2] = 13;
    a.type[2] = 19; // overwritten by tombstone 1 on rebuild
    a.x[999] = 127;
    a.y[999] = 63;
    a.type[999] = 0x93;
    const auto data = save(from);
    a.x[1000] = 25;
    a.y[1000] = 31;
    a.mode[1000] = 2;
    a.type[1000] = 19;
    a.status[1000] = 120;
    CHECK(save(from) == data);
    auto fresh = recipient();
    load(fresh, data);
    CHECK(fresh.surface.life[25][31] == 0);
    load(from, data);
    CHECK(from.surface.life[25][31] == 19);
    CHECK(a.mode[1000] == 2 && a.status[1000] == 120);
    // LoadGame.surface-slot-1000. Reload the same prefix at and below capacity.
    load(from, data);
    CHECK(a.x[1000] == 25 && a.y[1000] == 31 && a.type[1000] == 19);
    CHECK(a.mode[1000] == 2 && a.status[1000] == 120);
    CHECK(from.surface.life[12][13] == 0);
    CHECK(from.surface.life[127][63] == 0x93);
    CHECK(from.black.nest.life[from.player.x][from.player.y] == 255);
    CHECK(from.census == fresh.census); // CountAnts uses the exclusive bound
    CHECK(!from.just_transferred);
    fresh.surface.ants.end = 999;
    load(from, save(fresh));
    CHECK(!from.surface.life[25][31] && a.type[1000] == 19);
    fresh.surface.ants.end = 1000;
    fresh.surface.ants.x[3] = 25;
    fresh.surface.ants.y[3] = 31;
    fresh.surface.ants.type[3] = 147;
    load(from, save(fresh));
    CHECK(from.surface.life[25][31] == 147 && a.type[1000] == 19);
}

// CheatKeys.queen-right-edge. The save includes the inactive AlistX
// bytes missing from snapshots. Rebuild must write them again after A.
void queen_edges() {
    for (int column : {62, 63, 64, 127}) {
        auto g = world();
        g.player.mode = 2;
        g.player.x = i16::wrap(column);
        g.player.y = 32;
        // Historical files can contain stamps that new placement rejects.
        for (auto side : {Side::black, Side::red})
            make_queen(g, side, g.player.x + 2, g.player.y, 2);
        const i16 x = g.player.x + 2;
        const i16 k = 64 * (x - 64) + 32;
        auto& a = g.surface.ants;
        if (x < 128) {
            CHECK(g.red.nest.life[x - 64][32] == 0x62 && a.x[k] == 0xe2);
            if (x == 64) CHECK(g.black.nest.life[63][32] == 0x6a && g.red.nest.life[63][32] == 0xea);
            else CHECK(g.red.nest.life[x - 65][32] == 0x6a && a.x[k - 64] == 0xea);
            CHECK(save(g).at(24576u + u16(k).raw()) == 0xe2);
            a.x[k] = 0;
        } else {
            CHECK(a.x[k - 4096] == 0x62 && a.status[k - 4004] == 0xe2);
            a.status[k - 4004] = 0;
        }
        auto restored = recipient();
        load(restored, save(g));
        const auto& b = restored.surface.ants;
        if (x < 128) {
            CHECK(restored.red.nest.life[x - 64][32] == 0x62 && b.x[k] == 0xe2);
            if (x > 64) CHECK(restored.red.nest.life[x - 65][32] == 0x6a && b.x[k - 64] == 0xea);
        } else CHECK(b.x[k - 4096] == 0x62 && b.status[k - 4004] == 0xe2);
    }
}

// The inclusive A slot can already hold a queen byte when the file is read.
void inactive_coordinates() {
    auto g = world();
    g.player.mode = 2;
    auto& a = g.surface.ants;
    a.end = 1;
    a.type[1] = 17;
    a.x[1] = 226;
    a.y[1] = 55;
    a.type[0] = 0;
    g.black.nest.ants = {};
    g.red.nest.ants = {};
    auto copy = recipient();
    load(copy, save(g));
    CHECK(copy.red.nest.life[34][55] == 17);
    a.x[1] = 126;
    a.y[1] = 226;
    load(copy, save(g));
    CHECK(copy.black.nest.life[1][34] == 17);
    // Formerly rejected file bytes are reachable after movement.
    // The full input pair addresses LifeA linearly, even across a plane.
    a.type[0] = 17;
    a.x[0] = 128;
    a.y[0] = 0;
    // Keep the inclusive black slot from subsequently clearing (0,0).
    g.black.nest.ants.x[0] = 1;
    load(copy, save(g));
    CHECK(copy.black.nest.life[0][0] == 17 && copy.surface.ants.x[0] == 128);
    a.x[0] = 0;
    a.y[0] = 64;
    load(copy, save(g));
    CHECK(copy.surface.life[1][0] == 17 && copy.surface.ants.y[0] == 64);
    // A higher slot can change the next X before the descending read.
    a.x[1] = 255;
    a.y[1] = 64;
    a.type[1] = 31;
    load(copy, save(g));
    CHECK(copy.surface.ants.x[0] == 31 && copy.surface.life[32][0] == 17);
    // B deposits first. The unused red slot at (0,0) overwrites its spill.
    g.black.nest.ants.x[0] = 64;
    g.black.nest.ants.type[0] = 98;
    load(copy, save(g));
    CHECK(!copy.red.nest.life[0][0]);
}

void errors() {
    auto from = world();
    auto bytes = save(from);
    bytes.resize(45741);
    bytes.back() = 0xab;
    auto g = recipient();
    auto before = g.runtime;
    CHECK_FAULT(load(g, bytes));
    CHECK(g.type == -1 && g.runtime != before);
    CHECK(g.clocks.game_time == 0xab && !g.clocks.paused);

    auto bad = [&](std::size_t offset, std::uint8_t lo, std::string_view field) {
        auto file = save(from);
        file.at(offset) = lo;
        try {
            load(g, file);
            CHECK(false);
        } catch (const Fault& e) {
            CHECK(std::string_view(e.what()).find(field) != std::string_view::npos);
        }
    };
    bad(48133, 4, "ListIndexA");
    bad(48135, 2, "ListIndexB");
    bad(48137, 2, "ListIndexR");
    bad(48054, 4, "CurGameType");
    bad(48142, 4, "MapPlane");
    bad(48342, 5, "YardMode");
    bad(48211, 1, "MeType");
    from.player.type = 0x60;
    bad(48156, 8, "MeDir");

    from = world();
    from.type = game_type::tutorial;
    from.tutor_count = 7;
    from.lesson = 13;
    from.lesson_given = 1;
    from.player.plane = 1;
    bad(48180, 128, "MeLocX");

    from = world();
    from.view.plane = 1;
    from.player.plane = 1;
    auto& spider = from.creatures.spider;
    spider.enabled = 1;
    spider.x = from.player.x * 16;
    spider.y = from.player.y * 16;
    bad(48282, 8, "SpidDir");
    spider.mode = 5;
    bad(48278, 4, "Scycle");

    // GameSpeed is consumed only when advancing, never during the transfer.
    from = world();
    from.clocks.speed = 4;
    load(g, save(from));
    apply_command(g, {Kind::pause});
    CHECK_FAULT(begin_pass(g));
}

// SaveGame and LoadGame store no identity links, even for an unchanged world.
void unpaired_load() {
    Game g = recipient();
    identity::begin(g);
    start_quick(g, {12345, 424242, {}});
    simant_test::Roster roster;
    roster.check(g);
    const auto old = roster.live;
    const auto bytes = save(g);
    load(g, bytes);
    const auto& events = g.identities.events;
    CHECK(std::ranges::count(events, Change::regenerated, &Transition::change) == 1);
    for (const auto& event : events) CHECK(event.cause == Cause::load);
    roster.check(g);
    for (auto id : old) CHECK(!roster.live.contains(id));
}
}  // namespace

int main() {
    unpaired_load();
    records();
    selected_file();
    load_yard_with_queen_notice();
    lists();
    queen_edges();
    inactive_coordinates();
    errors();
    return simant_test::result();
}
