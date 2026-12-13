#include "../../reference/src/session_internal.hpp"
#include "check.hpp"
#include "simant/control_commands.hpp"
#include "simant/view_commands2.hpp"

using namespace simant;
using Kind = Command::Kind;

static void start(Game& g, i16 type = game_type::quick, bool cancel = false) {
    for (i16 i = 0; i < 64; ++i) g.sine[i] = i * 512;
    g.view.edit_rect[2] = 320;
    g.view.edit_rect[3] = 192;
    g.view.alternate_edit_rect[2] = 576;
    g.view.alternate_edit_rect[3] = 400;
    g.view.prompts = {1, 26};
    g.view.advice = {100, 10};
    Command c{cancel ? Kind::cancel_new_game : Kind::new_game, type};
    c.startup = SessionSeeds{12345, 424242, {}};
    c.startup->startup_ticks[0] = 2;
    c.startup->startup_ticks[1] = 3;
    c.startup->startup_ticks[2] = 4;
    apply_command(g, c);
}

static void open(Game& g, Window window) {
    apply_command(g, {Kind::open_view, 0, 0, window});
    CHECK(g.schedule.windows.front() == window);
}

static void scenarios() {
    for (i16 type = 0; type <= 3; ++type) {
        Game g;
        auto& s = g.schedule;
        CHECK_FAULT(apply_command(g, {Kind::new_game, type}));
        start(g, type);
        CHECK(g.type == type && !g.dirty && s.started);
        CHECK(s.windows == (std::vector{Window::edit, Window::map, Window::behavior, Window::caste}));
        CHECK(g.player.nest_started == (type == game_type::full ? i16{0} : i16{1}));
        CHECK(g.view.plane == g.player.plane && g.view.plane == (type <= 1 ? i16{2} : i16{1}));
        CHECK(g.view.edit_zoomed == (type == game_type::tutorial));
        if (type == game_type::tutorial) CHECK(g.lesson == 1 && g.lesson_given == 0);
        if (type == game_type::experimental) CHECK(g.player.mode == 2 && g.surface.food == 0);
        for (int pass = 0; pass < 3; ++pass) {
            CHECK(begin_pass(g));
            CHECK_FAULT(apply_command(g, {Kind::cancel_new_game}));
            finish_pass(g);
        }
        apply_command(g, {Kind::speed, 3});
        apply_command(g, {Kind::cancel_new_game});
        CHECK(!g.dirty && !s.cancelled && g.type == type && g.clocks.game_time == 3);
        const auto tick = s.clock.tick;
        open(g, Window::history);
        apply_command(g, {Kind::new_game, (type + 1) & 3});
        CHECK(g.type == ((type + 1) & 3) && !g.dirty && !g.clocks.game_time);
        CHECK(s.windows.front() == Window::edit && s.open(Window::history));
        CHECK(!s.first_step && s.phase == 3 && s.clock.tick == tick);
        CHECK(g.clocks.speed == 3 && g.clocks.iteration == 3);
        CHECK_FAULT(apply_command(g, {Kind::new_game, 4}));
    }
    Game g;
    start(g, 0, true);
    CHECK(g.schedule.cancelled && g.schedule.windows.empty());
    CHECK_FAULT(begin_pass(g));
}

static void yard_stamp_lifetime() {
    Game g;
    start(g);
    SaveBytes before_refresh;
    apply_command(g, {.kind = Kind::save, .buffer = &before_refresh});
    apply_command(g, {Kind::yard_mode, 3});
    begin_pass(g);
    finish_pass(g);
    const i32 stamp = g.schedule.yard_stamp;
    CHECK(stamp != 0x7FE20000);
    apply_command(g, {Kind::new_game, game_type::full});
    CHECK(g.schedule.yard_stamp == stamp);
    apply_command(g, {.kind = Kind::load, .buffer = &before_refresh});
    CHECK(g.type == game_type::quick && g.schedule.yard_stamp == stamp);
}

static void controls() {
    Game g;
    start(g);
    for (i16 i = 0; i < 4; ++i) {
        apply_command(g, {Kind::speed, i});
        CHECK(g.clocks.speed == i);
    }
    for (i16 tool : {game_tool::normal, game_tool::life_transfer, game_tool::spider_target}) {
        g.controls.tool = tool;
        apply_command(g, {Kind::pause});
        CHECK(g.clocks.paused && g.view.edit_message);
        apply_command(g, {Kind::pause});
        CHECK(!g.clocks.paused && g.controls.tool == game_tool::normal && !g.view.edit_message);
    }
    auto& o = g.controls;
    i16 index = 0;
    for (auto* word : {&o.autotrack, &o.music, &o.effects, &o.picture_dialogs, &o.messages, &o.silly}) {
        const i16 previous = *word;
        apply_command(g, {Kind::option_toggle, index});
        CHECK(*word == (previous ^ 1));
        apply_command(g, {Kind::option_toggle, index++});
        CHECK(*word == previous);
    }
    CHECK_FAULT(apply_command(g, {Kind::option_toggle, 6}));
    for (bool caste : {false, true}) {
        auto& a = caste ? o.caste : o.activity;
        const auto automatic = caste ? Kind::caste_automatic : Kind::behavior_automatic;
        const auto preset = caste ? Kind::caste_preset : Kind::behavior_preset;
        const auto display = caste ? Kind::caste_display_toggle : Kind::behavior_display_toggle;
        const auto window = caste ? Window::caste : Window::behavior;
        apply_command(g, {automatic, 0});
        CHECK(a.automatic == 1); // background
        open(g, window);
        apply_command(g, {automatic, 0});
        CHECK(a.automatic == 0);
        apply_command(g, {automatic, 1});
        CHECK(a.automatic == 1);
        const auto saved = a.levels;
        apply_command(g, {preset, 2});
        CHECK(a.automatic == 0 && a.preset == 2 && a.presets[0] == saved);
        Command drag{caste ? Kind::caste_weights : Kind::behavior_weights};
        drag.weights[1] = 65535;
        apply_command(g, drag);
        CHECK(a.levels == drag.weights && a.presets[2] == a.levels);
        if (caste) CHECK(o.ideal_caste[0] == 100 && !o.ideal_caste[1]);
        apply_command(g, {preset, 0});
        CHECK(a.levels == saved);
        CHECK_FAULT(apply_command(g, {preset, 3}));
        apply_command(g, {display});
        CHECK(!a.display_percent && a.show_percent == 1);
        apply_command(g, {Kind::window_close});
        apply_command(g, {display});
        CHECK(!a.display_percent); // closed
    }
}

static void views() {
    Game g;
    start(g);
    auto& s = g.schedule;
    auto& v = g.view;
    apply_command(g, {Kind::edit_scent, 4});
    apply_command(g, {Kind::cancel_popup});
    CHECK(v.scent_layer == 4);
    apply_command(g, {Kind::edit_scent, -1});
    apply_command(g, {Kind::plane, 1});
    apply_command(g, {Kind::minimap});
    CHECK(s.windows.front() == Window::minimap);
    CHECK_FAULT(begin_pass(g));
    Command center{Kind::center_tile, 127, 63};
    center.plane = i16{1};
    apply_command(g, center);
    CHECK(v.origin[0] == 128 - v.columns && v.origin[1] == 64 - v.rows);
    apply_command(g, {Kind::window_focus_or_dismiss});
    CHECK(!s.open(Window::minimap));
    center.value = center.y = 0;
    apply_command(g, center); // background Map
    CHECK(v.origin[0] == 128 - v.columns && v.origin[1] == 64 - v.rows);
    apply_command(g, {Kind::scroll, -127, -63});
    CHECK(v.origin[0] == 0 && v.origin[1] == 0);
    apply_command(g, {Kind::window_zoom});
    CHECK(v.edit_zoomed && v.columns == 36);
    apply_command(g, {Kind::window_zoom});
    CHECK(!v.edit_zoomed && v.columns == 20);
    v.edit_rect[2] = 352;
    apply_command(g, {Kind::window_resize});
    CHECK(v.columns == 22);
    apply_command(g, {Kind::window_move});
    apply_command(g, {Kind::window_focus_step, 1});
    apply_command(g, {Kind::switch_primary});
    CHECK(s.windows.front() == Window::map);
    center.double_click = true;
    center.plane = i16{3};
    apply_command(g, center);
    CHECK(s.windows.front() == Window::map); // wrong plane
    center.plane = i16{1};
    apply_command(g, center);
    CHECK(s.windows.front() == Window::edit);
    open(g, Window::map);
    apply_command(g, {Kind::map_traces_toggle});
    CHECK(v.hide_map_actors);
    apply_command(g, {Kind::help, 0, 0, Window::map});
    CHECK(g.lesson_temp);
    g.lesson_temp = 0;
    apply_command(g, {Kind::population});
    CHECK(g.lesson_temp && !s.open(Window::population));
    apply_command(g, {Kind::map_mode, 4});
    CHECK(v.mode == 4);
    apply_command(g, {Kind::window_lower});
    CHECK(s.windows.back() == Window::map);
    apply_command(g, {Kind::map_traces_toggle});
    CHECK(v.hide_map_actors);
    apply_command(g, {Kind::window_focus_or_dismiss, 0, 0, Window::map});
    CHECK(s.windows.front() == Window::map);
    apply_command(g, {Kind::window_close});
    apply_command(g, {Kind::map_mode, 8});
    CHECK(v.mode == 4);
    open(g, Window::map);
    apply_command(g, {Kind::focus_black_queen});
    CHECK(v.plane == 2);
    g.creatures.spider.enabled = 0;
    apply_command(g, {Kind::focus_spider});
    CHECK(v.plane == 2);
    g.creatures.spider.enabled = 1;
    apply_command(g, {Kind::focus_spider});
    CHECK(v.plane == 1);
    apply_command(g, {Kind::focus_red_queen});
    CHECK(v.plane == 3);
    apply_command(g, {Kind::focus_player});
    CHECK(v.plane == g.player.plane);
    s.yard_stamp = i32{0};
    apply_command(g, {Kind::yard_mode, 1, 0, Window::yard});
    CHECK(!s.open(Window::yard));
    for (i16 mode = 0; mode <= 3; ++mode) {
        apply_command(g, {Kind::yard_mode, mode});
        CHECK(v.plane == 0 && v.yard_mode == mode && s.open(Window::yard) && !s.open(Window::map));
        begin_pass(g);
        finish_pass(g);
    }
    // main.yard-stamp: the reference launch's stamp is later than the tick, so
    // the first mode 3 test is due, draws fully and takes a fresh sample.
    s.yard_stamp = i32{0x7FE20000};
    g.yard.colony_update = 1;
    apply_command(g, {Kind::yard_mode, 3, 0, Window::yard});
    CHECK(!g.yard.colony_update);
    begin_pass(g);
    g.yard.colony_update = 1;
    finish_pass(g);
    CHECK(s.yard_stamp != 0x7FE20000 && !g.yard.colony_update);
    // Not due again within 72 ticks: mode 3 leaves the flag alone.
    begin_pass(g);
    g.yard.colony_update = 1;
    finish_pass(g);
    CHECK(g.yard.colony_update == 1);
    apply_command(g, {Kind::window_close});
    CHECK(!s.open(Window::map) && !s.open(Window::yard));
    apply_command(g, {Kind::open_view, 0, 0, Window::map});
    CHECK(s.windows.front() == Window::yard);
    apply_command(g, {Kind::return_patch});
    CHECK(s.open(Window::map) && !s.open(Window::yard) && v.plane == 1);
    apply_command(g, {Kind::score});
    CHECK(s.windows.front() == Window::score && g.history.score != 0);
    Command done{Kind::dialog_continue};
    done.elapsed = 3;
    const auto now = s.clock.tick;
    apply_command(g, done);
    CHECK(!s.open(Window::score) && s.clock.tick == now + 3);
    apply_command(g, {Kind::about});
    while (!s.windows.empty()) apply_command(g, {Kind::window_close});
    begin_pass(g);
    finish_pass(g);
    open(g, Window::edit);
    apply_command(g, {Kind::new_game, game_type::experimental});
    apply_command(g, {Kind::focus_red_queen});
    g.lesson_temp = 0;
    apply_command(g, {Kind::focus_player});
    CHECK(v.plane == 3 && g.lesson_temp);
}

static void navigation() {
    Game g;
    start(g);
    apply_command(g, {Kind::history_toggle_series, 0});
    CHECK(!g.history.shown[0]);
    open(g, Window::history);
    for (i16 i = 0; i < 5; ++i) apply_command(g, {Kind::history_toggle_series, i});
    CHECK(!g.history.shown[0] && g.history.colors[4] == 0 && !g.history.free_colors);
    apply_command(g, {Kind::history_inspect});
    apply_command(g, {Kind::history_toggle_series, 2});
    CHECK(!g.history.shown[2] && g.history.free_colors == 4 && g.history.graphs[3] == -32768);
    open(g, Window::info);
    apply_command(g, {Kind::info_back});
    CHECK(g.view.info_index == 0 && g.view.info_card == 128);
    for (i16 i = 0; i < 18; ++i) apply_command(g, {Kind::info_follow_link, 200 + i});
    apply_command(g, {Kind::info_popup, 300});
    CHECK(g.view.info_card == 217);
    apply_command(g, {Kind::info_back});
    CHECK(g.view.info_card == 216 && g.view.info_index == 17);
    apply_command(g, {Kind::window_close});
    apply_command(g, {Kind::info_follow_link, 999});
    CHECK(g.view.info_card == 216);
    open(g, Window::info);
    CHECK(g.view.info_index == 0 && g.view.info_card == 128);
}

static void dialogs() {
    Game g;
    start(g);
    for (auto prompt : {Prompt::yes_no, Prompt::yes_no_cancel, Prompt::retry_cancel, Prompt::save_decision}) {
        const bool save = prompt == Prompt::save_decision;
        const Kind answer = save ? Kind::dialog_save_decision : Kind::dialog_choose;
        const i16 count = save || prompt == Prompt::yes_no_cancel ? i16{3} : i16{2};
        for (i16 result = 0; result < count; ++result) {
            open_prompt(g, prompt);
            CHECK(modal_window(g) && !g.schedule.dialog_result);
            CHECK(g.schedule.open(Window::save_prompt) == save);
            apply_command(g, {save ? Kind::dialog_choose : Kind::dialog_save_decision, 0});
            CHECK(modal_window(g));
            CHECK_FAULT(apply_command(g, {answer, count}));
            apply_command(g, {answer, result});
            CHECK(!modal_window(g) && g.schedule.dialog_result == result);
            apply_command(g, {answer, 0});
            CHECK(g.schedule.dialog_result == result);
        }
    }
    apply_command(g, {Kind::help, 0, 0, Window::player_help});
    CHECK(g.schedule.open(Window::player_help));
    Command advance{Kind::dialog_continue};
    advance.elapsed = 600;
    const auto now = g.schedule.clock.tick;
    apply_command(g, advance);
    CHECK(g.schedule.clock.tick == now + 540 && !modal_window(g));
    apply_command(g, {Kind::help, 0, 0, Window::player_help});
    apply_command(g, {Kind::dialog_continue});
    CHECK(g.schedule.clock.tick == now + 541 && !modal_window(g));
    g.player.mode = 2;
    apply_command(g, {Kind::help, 0, 0, Window::player_help});
    CHECK(!modal_window(g));
    g.player.mode = 0;
    g.over = 1;
    CHECK(begin_pass(g));
    CHECK(g.schedule.open(Window::end_game));
    CHECK_FAULT(finish_pass(g));
    SimRng expected = g.sim;
    expected.rand2();
    apply_command(g, {Kind::end_game_continue});
    CHECK(g.schedule.end_chooser && g.sim == expected);
    CHECK_FAULT(finish_pass(g));
    apply_command(g, {Kind::new_game, game_type::full});
    CHECK(!g.over && g.dirty && g.type == game_type::full);
    finish_pass(g);
    g.over = 1;
    CHECK(begin_pass(g));
    Command timeout{Kind::end_game_continue};
    timeout.elapsed = 1900;
    const auto entered = g.schedule.clock.tick;
    apply_command(g, timeout);
    CHECK(g.schedule.clock.tick == entered + 1800);
    apply_command(g, {Kind::cancel_new_game});
    CHECK(g.schedule.cancelled);
}

static void cheats() {
    for (int i = 0; i <= static_cast<int>(Cheat::mystery); ++i) {
        Game g;
        start(g);
        Command c{Kind::cheat, 1};
        c.cheat = static_cast<Cheat>(i);
        if (c.cheat >= Cheat::add_ants) {
            const auto before = g.sim;
            apply_command(g, c);
            CHECK(g.sim == before);
            open(g, Window::map);
        }
        apply_command(g, c);
        if (c.cheat == Cheat::payoff_animation) CHECK(g.schedule.open(Window::yard) && !g.view.plane);
        if (c.cheat == Cheat::invincible_toggle) CHECK(g.controls.invincible);
        if (c.cheat == Cheat::remove_food) CHECK(!g.surface.food);
        if (c.cheat == Cheat::black_queen_stock) CHECK(g.black.stored_queens == 10);
        if (c.cheat == Cheat::create_red_queen) {
            const auto before = g.surface.ants.x;
            const auto queens = g.red.queens;
            constexpr i16 blocked_columns[] = {62, 128};
            for (i16 x : blocked_columns) {
                g.player.x = x;
                apply_command(g, c);
                CHECK(g.surface.ants.x == before && g.red.queens == queens);
            }
        }
    }
}

static void admission() {
    Game g;
    CHECK(!availability(g, {Kind::pause}).allowed());
    start(g);
    const auto before = g.sim;
    CHECK(!availability(g, {Kind::speed, 4}).allowed());
    CHECK(availability(g, {Kind::speed, 3}).allowed());
    CHECK(!availability(g, {Kind::experiment_select_tool, 0}).allowed());
    CHECK(!availability(g, {Kind::yard_mating_flight}).allowed());
    Command walk{Kind::walk, g.view.origin[0], g.view.origin[1]};
    CHECK(availability(g, walk).allowed());
    auto target = walk;
    target.kind = Kind::interact;
    CHECK(availability(g, target).allowed());
    target.kind = Kind::attack;
    const auto attack = availability(g, target);
    target.kind = Kind::request_food;
    CHECK(!attack.allowed() || !availability(g, target).allowed());
    walk.plane = i16{3};
    CHECK(!availability(g, walk).allowed());
    CHECK(!availability(g, {Kind::walk, -1, 0}).allowed());
    CHECK(g.sim == before);
    open(g, Window::behavior);
    auto top = allocation_at(AllocationKind::behavior, 32767, 0);
    CHECK(top && top->weights[0] == 65535 && availability(g, *top).allowed());
    CHECK(!allocation_at(AllocationKind::behavior, 0, 0));
    CHECK(!availability(g, {Kind::behavior_weights}).allowed());
    CHECK(!availability(g, {Kind::caste_automatic, 1}).allowed());
    CHECK(warning_percent(65535) == 100 && warning_percent(0) == 1);
    open_prompt(g, Prompt::yes_no);
    CHECK(!availability(g, {Kind::speed, 1}).allowed());
    const auto front = g.schedule.windows.front();
    const Command focus{Kind::focus_player};
    CHECK(!dispatch(g, std::span(&focus, 1)).allowed());
    CHECK(g.schedule.windows.front() == front);
    CHECK(!availability(g, {Kind::dialog_choose, 2}).allowed());
    CHECK(availability(g, {Kind::dialog_choose, 0}).allowed());
}

int main() {
    admission();
    scenarios();
    yard_stamp_lifetime();
    controls();
    views();
    navigation();
    dialogs();
    cheats();
    return simant_test::result();
}
