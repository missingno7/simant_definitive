#include "../../core/src/session_internal.hpp"
#include <memory>

#include "check.hpp"
#include "simant/experiment_commands.hpp"
#include "simant/life_tiles.hpp"
#include "simant/observe.hpp"
#include "simant/session.hpp"
#include "simant/view_commands2.hpp"

using namespace simant;
using Kind = Command::Kind;

static Game world() {
    Game g;
    g.schedule.windows = {Window::edit, Window::map};
    g.view.prompts = {1, 26};
    g.view.advice = {100, 6};
    g.view.columns = 32;
    g.view.rows = 24;
    // Closing a dialog recomputes these dimensions from the Edit object.
    g.view.edit_rect[2] = g.view.columns * g.view.tile_width;
    g.view.edit_rect[3] = (g.view.rows - 1) * g.view.tile_height;
    g.view.plane = 1;
    g.type = game_type::quick;
    g.controls.tool = game_tool::normal;
    set_player_life(g, 1, 10, 10, 16, 2, 255);
    return g;
}

static void admission() {
    auto g = world();
    auto& p = g.player;
    auto& a = g.surface.ants;
    a.end = 1;
    a.x[0] = 11;
    a.y[0] = 10;
    g.surface.life[11][10] = a.type[0] = 16;
    p.mode = 1;
    CHECK(!availability(g, {Kind::recruit, 5}).allowed());
    CHECK(!availability(g, {Kind::recruit, 10}).allowed());
    CHECK(availability(g, {Kind::recruit, 1000}).allowed());
    submit(g, {Kind::recruit, 1000});
    CHECK(a.mode[0] == 6 && player_status(g).followers == 1);
    p.mode = 2;
    CHECK(!availability(g, {Kind::recruit, 1000}).allowed());
    p.mode = 0;
    CHECK(!availability(g, {Kind::drop, 12, 10}).allowed());
    p.type = 24;
    CHECK(!availability(g, {Kind::pick_up, 12, 10}).allowed());
    CHECK(availability(g, {Kind::drop, 12, 10}).allowed());
    g.view.plane = 0;
    CHECK(availability(g, {Kind::walk, 12, 10}).allowed());
    CHECK(availability(g, {Kind::request_food, 11, 10}).allowed());
    CHECK(availability(g, {Kind::experiment_inspect, 11, 10}).allowed());
    CHECK(!availability(g, {Kind::experiment_inspect, 10, 10}).allowed());
    submit(g, {Kind::walk, 12, 10});
    CHECK(p.goal_plane == 1 && p.goal_x == 12 && !p.command);
    submit(g, {Kind::request_food, 11, 10});
    CHECK(p.target_plane == 1 && p.goal_plane == 1 && p.command == 4);
    p.mode = 1;
    CHECK(availability(g, {Kind::spider_walk, 12, 10}).allowed());
    CHECK(availability(g, {Kind::spider_target, 11, 10}).allowed());
    submit(g, {Kind::spider_walk, 12, 10});
    CHECK(g.creatures.spider.user_x == 12);
    submit(g, {Kind::spider_target, 11, 10});
    CHECK(g.creatures.spider.target == 0 && g.creatures.spider.mode == 2);
    g.view.plane = 2;
    p.mode = 0;
    g.schedule.windows = {Window::map};
    CHECK(availability(g, {Kind::interact, 53, 54}).allowed());
    g.black.nest.terrain[53][54] = 0x20;
    CHECK(availability(g, {Kind::dig, 53, 54}).allowed());
    g.schedule.started = true;
    Command action{Kind::interact, 53, 54};
    action.plane = g.view.plane;
    CHECK(dispatch(g, std::span(&action, 1)).allowed());
    CHECK(p.command == 2 && p.goal_x == 53 && p.goal_y == 54);
    CHECK(!g.view.origin[0] && !g.view.origin[1]);
    g.schedule.windows = {Window::edit};
    CHECK(!availability(g, {Kind::interact, 53, 54}).allowed());
    g.type = game_type::experimental;
    g.view.plane = 0;
    CHECK(!availability(g, {Kind::experiment_inspect, 11, 10}).allowed());
    const Command focus{Kind::focus_player};
    g.lesson_temp = 0;
    g.audio.requests.clear();
    const auto refusal = availability(g, focus);
    CHECK(!refusal.allowed() && refusal.feedback && !g.lesson_temp);
    CHECK_FAULT(submit(g, focus));
    CHECK(g.lesson_temp == 1 && g.audio.requests.size() == 1 && g.audio.requests.back().args[0] == 1);
    g.lesson_temp = 0;
    CHECK(dispatch(g, std::span(&focus, 1)).allowed());
    CHECK(g.lesson_temp == 1 && g.audio.requests.back().args[0] == 1);
    g.schedule.windows = {Window::map, Window::edit};
    g.lesson_temp = 0;
    CHECK_FAULT(submit(g, focus));
    CHECK(g.lesson_temp == 1 && g.schedule.windows.front() == Window::map);
    g.type = game_type::quick;
    CHECK(availability(g, focus).allowed());
    g.creatures.spider.enabled = 0;
    g.audio.requests.clear();
    CHECK_FAULT(submit(g, {Kind::focus_spider}));
    CHECK(g.audio.requests.size() == 1 && g.audio.requests.back().args[0] == 1);
    g.creatures.spider.enabled = 1;
    CHECK(availability(g, {Kind::focus_spider}).allowed());
    g.schedule.windows = {Window::yard, Window::edit};
    g.black.castes[3] = 1;
    g.black.fly_away = 72;
    for (i16 type = 0; type <= 3; ++type) {
        g.type = type;
        g.black.stored_queens = 1;
        CHECK(availability(g, {Kind::yard_mating_flight}).allowed() == (type == game_type::full));
        CHECK(availability(g, {Kind::yard_select_patch, 11, 15}).allowed());
        CHECK(availability(g, {Kind::yard_queen_placement_mode, 1}).allowed());
        CHECK(availability(g, {Kind::yard_place_queen, 0, 0}).allowed());
        CHECK(!availability(g, {Kind::yard_place_queen, 4, 0}).allowed());
        submit(g, {Kind::yard_select_patch, 11, 15});
        CHECK(g.view.yard[0] == 11 && g.view.yard[1] == 15);
        submit(g, {Kind::yard_queen_placement_mode, 1});
        CHECK(tools(g).automatic_queen_release);
        submit(g, {Kind::yard_place_queen, 0, 0});
        CHECK(!tools(g).automatic_queen_release && !g.black.stored_queens && g.yard.black[0][0] == type + 1);
        CHECK(availability(g, {Kind::yard_place_queen, -1, 0}).reason == "No stored queen");
        if (type == game_type::full) {
            submit(g, {Kind::yard_mating_flight});
            CHECK(g.black.fly_away == 200);
            p.type = 0x40;
            CHECK(!availability(g, {Kind::yard_mating_flight}).allowed());
        } else CHECK(!availability(g, {Kind::yard_transfer_patch, 2, 4}).allowed());
    }
}

static void pointer_actions() {
    using V = CellVerb;
    auto g = world();
    auto& p = g.player;
    p.health = 60;
    auto has = [&](V verb, i16 x = 11) {
        bool found = false;
        for (const auto& action : cell_actions(g, g.view.plane, x, 10)) {
            CHECK(availability(g, action.command).allowed());
            CHECK(action.command.value == x && action.command.y == 10 && action.command.plane == g.view.plane);
            if (action.verb == verb) found = true;
        }
        return found;
    };
    const auto rng = g.sim;
    const auto tick = g.schedule.clock.tick;
    CHECK(has(V::walk) && !has(V::pick_up) && !has(V::drop));
    auto& tile = g.surface.terrain[11][10];
    tile = 0x48;
    CHECK(has(V::pick_up) && !has(V::eat));
    p.wants_food = 1;
    CHECK(has(V::eat) && !has(V::pick_up));
    auto& life = g.surface.life[11][10];
    life = 3;
    CHECK(has(V::pick_up) && !has(V::eat)); // egg before food, independent of hunger latch
    p.health = 9;
    p.wants_food = 0;
    CHECK(has(V::eat) && !has(V::pick_up));
    life = 0;
    tile = 0x51;
    g.view.plane = 0;
    CHECK(has(V::pick_up));
    p.type = 24;
    CHECK(has(V::drop) && !has(V::pick_up));
    tile = 0x50;
    CHECK(has(V::enter_nest) && !has(V::walk));
    auto& a = g.surface.ants;
    a.end = 1;
    a.x[0] = 11;
    a.y[0] = 10;
    life = a.type[0] = 0x90;
    CHECK(has(V::attack) && !has(V::drop) && has(V::inspect));
    life = 16;
    CHECK(!has(V::request_food) && !has(V::drop)); // no matching list slot
    a.type[0] = life;
    CHECK(has(V::request_food) && !has(V::attack));
    g.view.plane = 2;
    g.black.nest.terrain[11][10] = 0x20;
    CHECK(has(V::dig) && !has(V::drop)); // diggable even when loaded
    g.view.plane = 1;
    p.type = 0x40;
    p.nest_started = 0;
    CHECK(has(V::dig, 10) && !has(V::walk, 10));
    p.nest_started = 1;
    CHECK(!has(V::dig, 10));
    CHECK(g.sim == rng && g.schedule.clock.tick == tick && !p.move && !g.schedule.inspection);
    CHECK(cell_actions(g, 3, 11, 10).empty() && cell_actions(g, 1, -1, 10).empty());
    g.schedule.prompt = Prompt::yes_no;
    CHECK(cell_actions(g, 1, 11, 10).empty());
}

static void tiles() {
    auto g = world();
    auto& p = g.player;
    apply_command(g, {Kind::walk, 12, 12});
    CHECK(p.move && !p.command && p.goal_x == 12 && g.schedule.clock.tick == 6);
    apply_command(g, {Kind::stop});
    CHECK(!p.move && p.goal_x == p.x);
    apply_command(g, {Kind::center});
    CHECK(g.lesson_temp == 1);
    apply_command(g, {Kind::dig, 11, 10});
    CHECK(p.move && p.command == 1);
    apply_command(g, {Kind::pick_up, 11, 10});
    CHECK(p.command == 1 && p.goal_x == 11);
    p.type = 24;
    Command drop{Kind::drop, 11, 10};
    drop.retain_load = true;
    apply_command(g, drop);
    CHECK(g.schedule.retain_load && p.command == 1);
    auto& a = g.surface.ants;
    a.end = 1;
    a.x[0] = 11;
    a.y[0] = 10;
    g.surface.life[11][10] = a.type[0] = 0x90;
    apply_command(g, {Kind::attack, 11, 10});
    CHECK(p.command == 3 && p.target_index == 0 && !g.schedule.retain_load);
    g.surface.life[11][10] = a.type[0] = 16;
    g.view.plane = 0;
    apply_command(g, {Kind::request_food, 11, 10});
    CHECK(p.command == 4 && p.target_plane == 1 && p.goal_plane == 1);
    g.view.plane = 2;
    apply_command(g, {Kind::walk, 0, 1});
    CHECK(p.goal_x == 1 && p.goal_y == 1 && p.goal_plane == 2);
    g.black.nest.terrain[3][5] = 0x20;
    apply_command(g, {Kind::dig, 3, 5});
    CHECK(p.command == 2);
    g.type = game_type::experimental;
    apply_command(g, {Kind::walk, 1, 1});
    CHECK(p.command == 2 && p.goal_x == 3);
    g.type = game_type::quick;
    g.schedule.windows = {Window::map};
    apply_command(g, {Kind::walk, 63, 1});
    CHECK(p.goal_x == 62 && p.goal_y == 1 && p.command == 0);
    g.black.nest.terrain[54][53] = 0x20;
    apply_command(g, {Kind::dig, 54, 53});
    CHECK(p.goal_x == 54 && p.goal_y == 53 && p.command == 2);
}

// processEdit.cross-plane-walk. Exercise both ends of all five fields,
// including the extra slot skipped by SaveRec, with the surface in front.
static void cross_plane_walk() {
    for (int offset : {0, 160, 1000, 1001, 2001, 2002, 3002, 3003, 4003, 4004, 4095}) {
        for (int plane : {2, 3}) {
            for (int value : {0, 253, 254, 255}) {
                auto g = world();
                auto& p = g.player;
                p.plane = i16::wrap(plane);
                const i16 x = 64 + i16::wrap(offset / 64), y = i16::wrap(offset % 64);
                g.view.origin[0] = x - x % g.view.columns;
                g.view.origin[1] = y - y % g.view.rows;
                auto& a = g.surface.ants;
                std::array fields = {&a.x, &a.y, &a.mode, &a.type, &a.status};
                auto& cell = plane == 2 ? g.red.nest.life[x - 64][y] :
                            (*fields.at(static_cast<std::size_t>(offset / 1001)))[i16::wrap(offset % 1001)];
                cell = u8::wrap(value);
                CHECK(get_life(g, p.plane, x, y) == -1);
                CHECK(is_player_at(g, p.plane, x, y) == (value >= 254 ? i16{1} : i16{0}));
                const auto old_goal = p.goal_x;
                submit(g, {Kind::walk, x, y});
                CHECK(g.schedule.clock.tick == 6 && cell.raw() == value);
                if (value >= 254) {
                    CHECK(!p.move && p.goal_x == old_goal && g.view.plane == p.plane && g.lesson_temp);
                } else {
                    CHECK(p.move && !p.command && p.goal_plane == 1 && p.goal_x == x && p.goal_y == y);
                }
            }
        }
    }
}

static void deferred_drop() {
    for (bool retain : {false, true}) {
        auto g = world();
        g.water_table = 64;
        g.player.health = 100;
        g.player.type = 24;
        g.clocks.paused = 1;
        Command drop{Kind::drop, 11, 10};
        drop.retain_load = retain;
        submit(g, drop);
        CHECK(!g.surface.food && g.player.move);
        CHECK(begin_pass(g));
        CHECK(g.surface.food == 1 && g.surface.terrain[11][10] == 0x48);
        CHECK(((g.player.type & 8) != 0) == retain && !g.schedule.retain_load);
        finish_pass(g);
    }
}

static void deferred_actions() {
    for (auto verb : {CellVerb::pick_up, CellVerb::eat, CellVerb::enter_nest}) {
        auto g = world();
        g.water_table = 64;
        g.clocks.paused = 1;
        g.player.warn_health = 30;
        set_player_health(g, verb == CellVerb::eat ? i16{20} : i16{90});
        g.surface.terrain[11][10] = verb == CellVerb::enter_nest ? u8{0x50} : u8{0x48};
        g.surface.food = 1;
        const auto actions = cell_actions(g, 1, 11, 10);
        bool submitted = false;
        for (const auto& action : actions) {
            if (action.verb != verb) continue;
            submit(g, action.command);
            submitted = true;
            break;
        }
        CHECK(submitted && g.player.move);
        CHECK(begin_pass(g));
        if (verb == CellVerb::enter_nest) CHECK(g.player.plane == 2 && g.player.x == 10);
        else if (verb == CellVerb::eat) CHECK(!g.surface.food && g.player.health == 100 && g.player.type == 16);
        else CHECK(!g.surface.food && g.player.type == 24);
        finish_pass(g);
    }
}

// An isolated processEdit still has a front window, but win_Close is
// outside the call. A session must run its state hook and exposure redraw.
static void popup_exposure() {
    auto g = world();
    const auto columns = g.view.columns;
    g.view.columns = 128;
    g.surface.life[7][9] = 16;
    g.view.edit_dirty = 1;
    const i32 ticks[] = {0, 6};
    ActionInput sampled{u8{0}, {true, ticks}, Window::edit};
    const Command inspect{Kind::experiment_inspect, 7, 9};
    experiment_command(g, inspect, sampled);
    CHECK(g.schedule.inspection && sampled.edit.ticks.empty());
    CHECK(g.view.columns == 128 && g.view.edit_dirty);
    // EditScentMenu itself forces one update even with win_DoProxMenu hooked.
    view_command(g, {Kind::edit_scent, 0}, sampled);
    CHECK(g.view.columns == 128 && !g.view.edit_dirty && !g.schedule.clock.tick);
    submit(g, inspect);
    CHECK(g.view.columns == columns && g.schedule.clock.tick == 6);

    g.view.columns = 128;
    experiment::tools_menu(g, 0, {});
    CHECK(g.type == game_type::experimental && g.view.columns == 128 && g.schedule.clock.tick == 6);
    // DoExpMenu owns these polls. The two closes belong to the window system.
    experiment::tools_menu(g, 5, i16{1});
    CHECK(g.view.columns == 128 && g.schedule.clock.tick == 8);
}

static void feedback() {
    struct Feedback final : EffectSink {
        std::int64_t sound{}, pitch{}, picture{}, forced{}, labels{};
        EffectReply call(std::string_view name, std::span<const EffectArg> args) override {
            if (name == "myBeginSound") {
                sound = args[0].value;
                pitch = args[1].value;
            } else if (name == "PictStrnDialog") {
                picture = args[1].value;
                forced = args[2].value;
            } else if (name == "win_PrintfAtObj") ++labels;
            return {};
        }
    } feedback;
    auto g = world();
    g.effects = &feedback;
    submit(g, {Kind::experiment_inspect, 12, 11});
    CHECK(g.player.move && g.player.goal_x == 12 && !feedback.labels);
    g.surface.life[12][12] = 3;
    submit(g, {Kind::experiment_inspect, 12, 12});
    CHECK(feedback.labels == 3 && g.player.goal_y == 11 && g.schedule.clock.tick == 12);
    apply_command(g, {Kind::yard_mode, 3});
    CHECK(!g.view.plane && g.schedule.windows.front() == Window::yard);
    submit(g, {Kind::experiment_inspect, 12, 12});
    CHECK(feedback.labels == 5 && g.player.goal_y == 11 && g.schedule.clock.tick == 12);
    apply_command(g, {Kind::open_view, 0, 0, Window::edit});
    submit(g, {Kind::experiment_inspect, 12, 12});
    CHECK(feedback.labels == 7 && g.player.goal_y == 11 && g.schedule.clock.tick == 18);
    auto yard = experiment::inspect(g, 12, 12, 0);
    CHECK(yard.life == 3 && !yard.activity);
    CHECK(experiment::inspect(g, 12, 12, 1).activity == i16{0});
    g.view.plane = 1;
    apply_command(g, {Kind::spider_hunt_toggle});
    CHECK(!feedback.sound && !g.creatures.spider.command);
    g.player.mode = 1;
    apply_command(g, {Kind::spider_hunt_toggle});
    CHECK(feedback.sound == 2 && feedback.pitch == 0x2b77);
    apply_command(g, {Kind::spider_hunt_toggle});
    CHECK(feedback.sound == 2 && feedback.pitch == 0x56ee);
    apply_command(g, {Kind::alarm_toggle});
    CHECK(feedback.sound == 1 && !g.player.drop_alarm);
    g.player.mode = 0;
    g.player.type = 64;
    feedback.sound = 0;
    apply_command(g, {Kind::queen_become_worker});
    CHECK(feedback.sound == 1 && g.player.type == 64);
    g.schedule.windows = {Window::yard};
    feedback.sound = 0;
    apply_command(g, {Kind::yard_transfer_patch, 2, 4});
    CHECK(feedback.sound == 1 && feedback.picture == 0x2710 && feedback.forced == 1);
    apply_command(g, {Kind::walk, 3, 5});
    CHECK(g.player.goal_x == 12);
}

static void actions() {
    auto g = world();
    auto& a = g.surface.ants;
    a.end = 6;
    for (i16 i = 0; i < a.end; ++i) a.type[i] = 16;
    apply_command(g, {Kind::recruit, 5});
    CHECK(!a.mode[0] && a.mode[1] == 6 && a.mode[5] == 6);
    g.black.mode_counts[6] = 5;
    apply_command(g, {Kind::release});
    CHECK(!a.mode[4] && a.mode[3] == 6);
    apply_command(g, {Kind::release, 1});
    CHECK(!a.mode[1] && !a.mode[3]);
    apply_command(g, {Kind::alarm_toggle});
    CHECK(g.player.drop_alarm && g.view.scent_layer == 0);
    apply_command(g, {Kind::exchange_begin_or_cancel});
    CHECK(g.clocks.paused && g.controls.tool == game_tool::life_transfer);
    apply_command(g, {Kind::exchange, 10, 10});
    CHECK(!g.clocks.paused && g.controls.tool == game_tool::normal);
    apply_command(g, {Kind::health_warning, -1});
    apply_command(g, {Kind::colony_health_warning, 101});
    CHECK(g.player.warn_health == -1 && g.warn_black_health == 101);
    g.schedule.windows = {Window::map};
    apply_command(g, {Kind::health_warning, 0});
    CHECK(g.player.warn_health == -1);
    g.player.mode = 2;
    apply_command(g, {Kind::recruit, 1000});
    CHECK(!a.mode[5]);
}

static void queen() {
    auto g = world();
    set_player_life(g, 2, 10, 3, 64, 2, 255);
    g.view.plane = 2;
    g.black.castes[4] = 1;
    apply_command(g, {Kind::queen_drop_or_lift});
    CHECK(g.player.type == 64);
    apply_command(g, {Kind::queen_become_worker});
    CHECK(g.player.type == 16 && g.player.nest_started && g.black.castes[5] == 1);
}

static void yard() {
    auto g = world();
    g.type = game_type::full;
    g.yard.patch[0] = 4;
    g.yard.patch[1] = 6;
    g.yard.black_colonies = 2;
    g.yard.black[4][6] = 2;
    g.yard.black[5][6] = 8;
    g.yard.seeds[6][5] = 1234;
    for (i16 i = 0; i < 64; ++i) g.sine[i] = i * 512;
    apply_command(g, {Kind::yard_select_patch, 1, 2});
    CHECK(g.view.yard[0] == 0);
    g.schedule.windows = {Window::yard, Window::edit};
    apply_command(g, {Kind::yard_select_patch, 11, 15});
    CHECK(g.view.yard[0] == 11 && g.view.yard[1] == 15);
    apply_command(g, {Kind::yard_transfer_patch, 11, 15});
    CHECK(g.yard.patch[0] == 4);
    apply_command(g, {Kind::yard_mating_flight});
    CHECK(g.black.fly_away == 0);
    g.black.castes[4] = 1;
    apply_command(g, {Kind::yard_mating_flight});
    CHECK(g.black.fly_away == 200);
    apply_command(g, {Kind::yard_queen_placement_mode, 1});
    CHECK(g.controls.lay_down_queen == 1);
    g.black.stored_queens = 1;
    apply_command(g, {Kind::yard_place_queen, 8, 8});
    CHECK(!g.controls.lay_down_queen && g.black.stored_queens == 1);
    apply_command(g, {Kind::yard_place_queen, 7, 9});
    CHECK(!g.black.stored_queens && g.yard.black[7][9] == 1);
    apply_command(g, {Kind::yard_transfer_patch, 5, 6});
    // RandWorld calls CountAnts, which consumes JustXfered.
    CHECK(g.yard.patch[0] == 5 && g.yard.patch[1] == 6 && !g.just_transferred);
}

// YellowDeath includes queen heads in the search for an existing ant.
// SetMyLife rejects the location but ResetYellowVars retains it.
static void reborn_at_queen() {
    auto g = world();
    auto& a = g.black.nest.ants;
    a.end = 1;
    a.type[0] = 0x62;
    a.mode[0] = 9;
    a.x[0] = 73;
    a.y[0] = 32;
    g.red.nest.life[9][32] = 0x62;
    ActionInput action{u8{0}, {true, {}, &g.schedule.clock}, Window::edit};
    yellow_death(g, 0, action);
    CHECK(!g.over && !a.type[0] && !g.red.nest.life[9][32]);
    CHECK(g.player.plane == 2 && g.player.x == 73 && g.player.y == 32 && g.player.type == 16);
}

static void relocation() {
    auto g = world();
    g.type = game_type::full;
    g.schedule.windows = {Window::yard, Window::edit};
    g.yard.black_colonies = 2;
    g.yard.black[0][0] = 10;
    g.yard.black[2][4] = 8;
    g.yard.seeds[4][2] = 1234;
    for (i16 i = 0; i < 64; ++i) g.sine[i] = i * 512;
    ActionInput action{u8{0}, {true, {}, &g.schedule.clock}, Window::yard};
    yellow_death(g, 3, action);
    CHECK(g.schedule.relocating && g.view.yard_mode == 2 && !g.yard.black[0][0]);
    apply_command(g, {Kind::yard_relocate_after_death, -1, -1});
    CHECK(g.schedule.relocating && g.view.edit_message == 11);
    apply_command(g, {Kind::yard_relocate_after_death, 0, 0});
    CHECK(g.schedule.relocating && g.view.edit_message == 20);
    CHECK_FAULT(begin_pass(g));
    apply_command(g, {Kind::yard_relocate_after_death, 2, 4});
    CHECK(!g.schedule.relocating && !g.view.edit_message && g.yard.patch[0] == 2);
}

static void nested_relocation() {
    auto g = world();
    g.type = game_type::full;
    g.schedule.windows = {Window::yard, Window::edit};
    g.yard.black_colonies = 2;
    g.yard.black[0][0] = 10;
    g.yard.black[2][4] = 8;
    g.yard.seeds[4][2] = 1234;
    for (i16 i = 0; i < 64; ++i) g.sine[i] = i * 512;
    g.player.health = 0;
    g.player.health_countdown = 99;
    g.water_table = 64;
    auto content = std::make_shared<Content>();
    content->lists[i16{1010}].resize(26, "prompt");
    for (int id : {10006, 10007, 10040, 10058})
        content->lists[i16::wrap(id)].push_back("event");
    g.content = content;
    struct Input final : SessionInput {
        int calls{};
        u16 notice(const Request& p) override { return p.ticks; }
        Command relocate(const Game& state, const Request& request) override {
            CHECK(state.schedule.relocating);
            CHECK(request.kind == RequestKind::relocate && request.choices.size() == 1);
            CHECK(request.choices.front().command.value == 2 && request.choices.front().command.y == 4);
            if (++calls == 1) return {Kind::yard_relocate_after_death, 0, 0};
            CHECK(calls == 2 && state.view.edit_message == 20);
            return {Kind::yard_relocate_after_death, 2, 4};
        }
    } input;
    auto live = std::make_unique<Game>(g);
    live->input = &input;
    CHECK(begin_pass(*live));
    CHECK(input.calls == 2 && !live->schedule.relocating);
    finish_pass(*live);
    g.schedule.relocation_choices.resize(2);
    g.schedule.relocation_choices[1][0] = 2;
    g.schedule.relocation_choices[1][1] = 4;
    CHECK(begin_pass(g));
    CHECK(!g.schedule.relocating && g.yard.patch[0] == 2 && g.yard.patch[1] == 4);
    CHECK(!g.yard.black[0][0] && g.schedule.relocation_choices.empty());
    finish_pass(g);
    CHECK(live->yard.patch[0] == g.yard.patch[0] && live->yard.patch[1] == g.yard.patch[1]);
    CHECK(live->sim.state() == g.sim.state() && live->schedule.clock.tick == g.schedule.clock.tick);
}

static void spider() {
    auto g = world();
    g.player.mode = 1;
    auto& s = g.creatures.spider;
    apply_command(g, {Kind::spider_walk, 12, 11});
    CHECK(s.user_x == 12 && s.user_y == 11 && s.target == -2);
    apply_command(g, {Kind::stop});
    CHECK(s.user_x == 10 && s.user_y == 10);
    apply_command(g, {Kind::spider_target_begin_or_cancel});
    apply_command(g, {Kind::spider_target, 11, 11});
    CHECK(g.clocks.paused && g.controls.tool == game_tool::spider_target);
    auto& a = g.surface.ants;
    a.end = 1;
    a.x[0] = a.y[0] = 11;
    g.surface.life[11][11] = a.type[0] = 16;
    apply_command(g, {Kind::spider_target, 11, 11});
    CHECK(!g.clocks.paused && s.target == 0 && s.command == 6 && s.mode == 2);
    apply_command(g, {Kind::spider_hunt_toggle});
    CHECK(s.command == 7);
    apply_command(g, {Kind::spider_laser_toggle});
    CHECK(s.command == 8);
    apply_command(g, {Kind::spider_laser_toggle});
    CHECK(!s.command);
}

static void experiment_tools() {
    auto g = world();
    auto select = [&](i16 tool, i16 subtype) {
        Command menu{Kind::experiment_select_tool, tool};
        if (subtype >= 0) menu.subtype = subtype;
        apply_command(g, menu);
    };
    g.type = game_type::full;
    apply_command(g, {Kind::experiment_enter});
    CHECK(g.type == game_type::full);
    g.type = game_type::quick;
    apply_command(g, {Kind::experiment_enter});
    CHECK(g.type == game_type::experimental && g.player.mode == 2 && !g.surface.life[10][10]);
    select(0, -1);
    apply_command(g, {Kind::experiment_inspect, 7, 9});
    apply_command(g, {Kind::experiment_add_ant, 7, 9});
    CHECK(!g.surface.ants.end);
    select(3, 1);
    apply_command(g, {Kind::experiment_add_ant, 7, 9});
    CHECK(g.surface.ants.end == 1 && (g.surface.life[7][9] & 0x80));
    select(0, -1);
    apply_command(g, {Kind::experiment_inspect, 7, 9});
    select(6, 1);
    apply_command(g, {Kind::experiment_kill, 7, 9});
    CHECK(!g.surface.life[7][9] && !g.surface.ants.type[0]);
    select(4, 0);
    apply_command(g, {Kind::experiment_add_food, 127, 63});
    CHECK(g.surface.food == 1 && g.surface.terrain[127][63] == 0x48);
    select(1, 0);
    Point path[2];
    path[0][0] = 4;
    path[0][1] = 2;
    path[1][0] = 4;
    path[1][1] = 3;
    Command wall{Kind::experiment_wall, 2, 2};
    wall.held_tiles = path;
    apply_command(g, wall);
    CHECK(g.schedule.phase == 2 && g.surface.terrain[3][2] >= 0x60);
    wall.reverse = true;
    apply_command(g, wall);
    CHECK(g.surface.terrain[3][2] < 16);
    select(5, 4);
    CHECK_FAULT(select(5, 5));
    CHECK(g.controls.experiment_subtypes[5] == 4);
    g.controls.experiment_subtypes[5] = 5;
    CHECK(experiment::get_sm(g, 64, 31) == -1);
    try {
        experiment::get_sm(g, 63, 31);
        CHECK(false);
    } catch (const Fault& error) {
        CHECK(std::string_view(error.what()).starts_with("GetSM.invalid-scent"));
    }
    select(5, 4);
    Command scent{Kind::experiment_scent, 4, 2};
    scent.held_tiles = path;
    apply_command(g, scent);
    CHECK(g.surface.alarm[2][1] && g.schedule.phase == 6 && !g.controls.experiment_repeat);
    g.view.plane = 2;
    select(2, 1);
    apply_command(g, {Kind::experiment_dig, 7, 9});
    CHECK(g.black.nest.terrain[7][9] >= 0x20);
    select(3, -1);
    CHECK(g.controls.experiment_subtypes[3] == 1);
    apply_command(g, {Kind::experiment_add_ant, 7, 0});
    CHECK(!g.black.nest.ants.end);
    apply_command(g, {Kind::experiment_add_ant, 7, 9});
    CHECK(g.black.nest.ants.mode[0] == 7 && g.black.nest.terrain[7][9] < 0x1c);
    select(4, 0);
    Command food{Kind::experiment_add_food, 5, 5};
    apply_command(g, food);
    food.reverse = true;
    apply_command(g, food);
    CHECK(g.black.food == 1 && g.black.nest.terrain[5][5] < 8);
    g.player.reborn_x = 12;
    g.player.reborn_y = 9;
    apply_command(g, {Kind::experiment_leave});
    CHECK(g.type == game_type::quick && g.controls.experimental_tool == 7);
    CHECK(g.player.mode == 0 && g.black.nest.life[12][9] == 255);
}

int main() {
    admission();
    pointer_actions();
    tiles();
    cross_plane_walk();
    deferred_drop();
    deferred_actions();
    popup_exposure();
    feedback();
    actions();
    queen();
    spider();
    yard();
    reborn_at_queen();
    relocation();
    nested_relocation();
    experiment_tools();
    return simant_test::result();
}
