#include "../../reference/src/session_internal.hpp"
// Persistent peer of sim_compare.py. Frames contain inputs only. The state line
// is hex in binding order, low byte first, independent of host integer layout.
#include <algorithm>
#include <array>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "simant/ant_lists.hpp"
#include "simant/binding.hpp"
#include "simant/black_nest.hpp"
#include "simant/cheat_commands.hpp"
#include "simant/creatures.hpp"
#include "simant/digging.hpp"
#include "simant/experiment_commands.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/pheromones.hpp"
#include "simant/player_commands.hpp"
#include "simant/random.hpp"
#include "simant/red_initiator.hpp"
#include "simant/red_nest.hpp"
#include "simant/session.hpp"
#include "simant/spider.hpp"
#include "simant/strategy.hpp"
#include "simant/surface_ants.hpp"
#include "simant/tutorial.hpp"
#include "simant/view_commands.hpp"
#include "simant/view_commands2.hpp"
#include "simant/world_generation.hpp"
#include "simant/yard.hpp"
#include "simant/yard_commands.hpp"
#include "simant/yellow_ant.hpp"

using namespace simant;

static int width(ElementType t) { return 1 << (static_cast<int>(t) / 2); }

static void dump(const Game& g) {
    std::string bytes;
    constexpr char digits[] = "0123456789abcdef";
    for (const auto& b : bindings()) {
        for (std::size_t i = 0; i < b.count; ++i) {
            auto v = static_cast<std::uint32_t>(b.get(g, i));
            for (int j = 0; j < width(b.type); ++j, v >>= 8) {
                bytes += digits[(v >> 4) & 15];
                bytes += digits[v & 15];
            }
        }
    }
    std::cout << bytes << std::endl;
}

static void load(Game& g, const std::string& bytes) {
    std::size_t pos = 0;
    auto digit = [&]() -> unsigned {
        char c = bytes.at(pos++);
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        throw Fault("invalid state byte");
    };
    for (const auto& b : bindings()) {
        for (std::size_t i = 0; i < b.count; ++i) {
            std::uint32_t v = 0;
            for (int j = 0; j < width(b.type); ++j) {
                unsigned high = digit();
                v |= (high * 16 + digit()) << (8 * j);
            }
            b.set(g, i, v);
        }
    }
    if (pos != bytes.size()) throw Fault("trailing state bytes");
}

// Include primitive order and bounds even when a zero seed hides every draw.
struct Trace : DrawSink {
    std::string draws;
    void record(Draw d) override {
        draws += d.stream;
        if (d.stream == 'S') {
            draws += d.masked ? 'm' : 'r';
            draws += std::to_string(d.parameter);
        }
    }
};

static void call(Game& g, const std::string& fn, const std::vector<i16>& args,
                 ActionInput input, std::optional<EndGameInput> end) {
    auto a = [&](std::size_t i) { return args.at(i); };
    auto points = [&](std::size_t start) {
        std::vector<Point> result;
        for (auto i = start; i < args.size(); i += 2) {
            auto& point = result.emplace_back();
            point[0] = a(i);
            point[1] = a(i + 1);
        }
        return result;
    };
    auto& black = g.black.nest;
    auto& red = g.red.nest;
    auto& edit = input.edit;
    auto keys = input.modifiers;
    const bool reverse = keys && (*keys & 8);
    const auto ticks_before = edit.ticks.size();
    // Neither win_Swap triggers an additional window draw in these cases.
    const std::array<i16, 2> swaps{0, 0};
    const YardViewInput payoff{!input.map_open, input.map_open, false, input, swaps};
    YardInput yard_input{input, &payoff};
    i16 x = -123, y = -124, type = -125, mode = -126, status = -127;
    using Kind = Command::Kind;
    // Refusals with original feedback must run through the checked boundary.
    auto refused_focus = [&](Kind kind) {
        g.schedule.windows = {Window::edit};
        const Command focus{kind};
        const auto refusal = availability(g, focus);
        if (refusal.allowed() || !refusal.feedback) throw Fault("wrong focus admission");
        try {
            submit(g, focus);
        } catch (const Fault& fault) {
            if (refusal.reason != fault.what()) throw;
            return;
        }
        throw Fault("expected focus refusal");
    };
    if (fn == "LoadGame") {
        g.schedule.clock.tick = edit.ticks.front();
        g.schedule.windows = {Window::edit, Window::map, Window::behavior, Window::caste};
        load(g, save(g));
    } else if (fn == "ui_choice_prompt") {
        open_prompt(g, static_cast<Prompt>(a(0).raw()));
        apply_command(g, {Kind::dialog_choose, a(1)});
        std::cout << g.schedule.dialog_result.value().raw();
    } else if (fn == "ToggleHistButton") {
        g.schedule.windows = {Window::history};
        apply_command(g, {Kind::history_toggle_series, a(0)});
    } else if (fn == "ProcInfoEvent") {
        g.schedule.windows = {Window::info};
        if (a(0) == 1) apply_command(g, {Kind::info_back});
        else if (a(0) > 1) apply_command(g, {Kind::info_follow_link, a(0)});
        else apply_command(g, {Kind::info_popup, -a(0)});
    } else if (fn == "CheatKeys" || fn == "MysteryButton" || fn == "MapToYellowAnt") {
        Command c{Kind::cheat};
        if (fn == "CheatKeys") c.cheat = static_cast<Cheat>(a(0).raw());
        else if (fn == "MapToYellowAnt") {
            const bool remove = (*keys & 8) != 0;
            if (*keys & 3) {
                c.cheat = remove ? Cheat::remove_ants : Cheat::add_ants;
                c.value = a(0);
            } else c.cheat = remove ? Cheat::remove_food : Cheat::add_food;
        }
        cheat_command(g, c, input, &payoff);
    } else if (fn == "CalcScore") {
        Array<i16, 8> scores;
        std::cout << calc_score(g, scores).raw();
        for (auto score : scores) std::cout << ' ' << score.raw();
    } else if (fn == "edit_scroll_and_redraw") {
        std::cout << scroll_view(g, a(0), a(1), edit).raw();
    } else if (fn == "GotoMapPoint") {
        goto_point(g, a(0), a(1), a(2), edit);
    } else if (fn == "GotoSpider") {
        if (g.creatures.spider.enabled) view_command(g, {Kind::focus_spider}, input);
        else refused_focus(Kind::focus_spider);
    }
    else if (fn == "GotoBQueen") view_command(g, {Kind::focus_black_queen}, input);
    else if (fn == "GotoRQueen") view_command(g, {Kind::focus_red_queen}, input);
    else if (fn == "EditScentMenu") {
        if (a(0) >= 0) view_command(g, {Kind::edit_scent, a(0) - 1}, input);
        else view_command(g, {Kind::cancel_popup}, input);
    } else if (fn == "MapAreaEvent" && args.size() == 2) {
        Command command{Kind::center_tile, a(0), a(1)};
        command.plane = g.view.plane;
        view_command(g, command, input);
    } else if (fn == "ProcMapEvent") {
        g.schedule.windows = {Window::map};
        if (a(0) == 0x10e) apply_command(g, {Kind::map_traces_toggle});
        else {
            constexpr std::array<i16, 5> modes = {4, 5, 8, 6, 7};
            apply_command(g, {Kind::map_mode, modes.at((a(0) - 0x109).raw())});
        }
    } else if (fn == "ProcMenu") {
        g.schedule.windows = {Window::edit};
        if (a(0) >= 0x21 && a(0) <= 0x24) {
            g.schedule.windows = {Window::yard};
            if (args.size() == 2) apply_command(g, {Kind::open, 0, 0, Window::yard});
            else view_command(g, {Kind::yard_mode, a(0) - 0x21}, input);
        } else if (a(0) >= 0x26 && a(0) <= 0x28) apply_command(g, {Kind::plane, a(0) - 0x25});
        else if (a(0) == 0x41) apply_command(g, {Kind::pause});
        else if (a(0) >= 0x43) apply_command(g, {Kind::speed, a(0) - 0x43});
        else apply_command(g, {Kind::option_toggle, a(0) - 0x31});
    } else if (fn == "ProcModeEvent" || fn == "ProcCasteEvent") {
        const bool caste = fn == "ProcCasteEvent";
        g.schedule.windows = {caste ? Window::caste : Window::behavior};
        Command command{caste ? Kind::caste_automatic : Kind::behavior_automatic};
        if (a(0) <= 2) command.value = 2 - a(0);
        else if (a(0) <= 5) {
            command.kind = caste ? Kind::caste_preset : Kind::behavior_preset;
            command.value = a(0) - 3;
        } else if (a(0) == 10) {
            command.kind = caste ? Kind::caste_weights : Kind::behavior_weights;
            for (std::size_t i = 0; i < 3; ++i) command.weights[i] = a(1 + i);
        } else command.kind = caste ? Kind::caste_display_toggle : Kind::behavior_display_toggle;
        apply_command(g, command);
    } else if (fn == "GetAntIndex") {
        auto result = get_ant_index(g, a(0), a(1), x, y, type, mode, status);
        std::cout << result.raw() << ' ' << x.raw() << ' ' << y.raw() << ' ' << type.raw()
                  << ' ' << mode.raw() << ' ' << status.raw();
    } else if (fn == "FindEggAt" || fn == "FindLifeAt") {
        auto find = fn == "FindEggAt" ? find_egg_at : find_life_at;
        auto result = find(g, x, a(0), a(1), a(2));
        std::cout << result.raw() << ' ' << x.raw();
    } else if (fn == "GetMyRandDirs" || fn == "GetMyInitialRandDir") {
        x = a(0);
        y = a(1);
        auto result = fn == "GetMyRandDirs"
                          ? get_my_rand_dirs(g, x, y, a(2), a(3), a(4), a(5), a(6))
                          : get_my_initial_rand_dir(g, x, y, a(2), a(3), a(4), a(5), a(6));
        std::cout << result.raw() << ' ' << x.raw() << ' ' << y.raw();
    } else if (fn == "CheckMyBestDirs") {
        auto result = check_my_best_dirs(g, x, a(0), a(1), a(2), a(3), a(4));
        std::cout << result.raw() << ' ' << x.raw();
    } else if (fn == "GetMyBestDirs")
        std::cout << get_my_best_dirs(g, a(0), a(1), a(2), a(3), a(4)).raw();
    else if (fn == "GetMyNextRandDirs")
        std::cout << get_my_next_rand_dirs(g, a(0), a(1), a(2), a(3), a(4)).raw();
    else if (fn == "GetMyBestDir")
        std::cout << get_my_best_dir(g, a(0), a(1), a(2), a(3), a(4)).raw();
    else if (fn == "GetMyDir")
        std::cout << get_my_dir(g, a(0), a(1), a(2), a(3), a(4), a(5)).raw();
    else if (fn == "GetMyDis")
        std::cout << get_my_dis(g, a(0), a(1), a(2), a(3), a(4), a(5)).raw();
    else if (fn == "EnterNest") enter_nest(g, edit);
    else if (fn == "ExitNest") exit_nest(g, edit);
    else if (fn == "DoAntSimY") do_ant_sim_y(g, input);
    else if (fn == "DoAntMoveY") do_ant_move_y(g, input);
    else if (fn == "YellowFight") yellow_fight(g, a(0), a(1), input);
    else if (fn == "AnimYellowFight")
        anim_yellow_fight(g, a(0), a(1), a(2), a(3), a(4), a(5), input);
    else if (fn == "AnimYellowInsane")
        anim_yellow_insane(g, a(0), a(1), a(2), a(3), a(4), input);
    else if (fn == "YellowDeath") {
        if (input.front == Window::yard) g.schedule.windows = {Window::yard};
        g.schedule.relocation_choices = points(1);
        yellow_death(g, a(0), input);
        if (g.schedule.relocating) throw Fault("YellowDeath: missing populated patch");
        if (!g.schedule.relocation_choices.empty()) throw Fault("YellowDeath: unused selection");
    }
    else if (fn == "MapAreaEvent") {
        g.schedule.windows = {Window::map};
        if (input.edit.open) g.schedule.windows.push_back(Window::edit);
        submit(g, {a(2) ? Kind::interact : Kind::walk, a(0), a(1)});
    } else if (fn == "processEdit") {
        if (args.size() == 4 && a(3)) {
            // Keep the sampled TickCount stream for the held click.
            g.schedule.windows = {input.front};
            if (input.edit.open && input.front != Window::edit) g.schedule.windows.push_back(Window::edit);
            const Command inspect{Kind::experiment_inspect, a(0), a(1)};
            const bool excluded = g.type == game_type::experimental && !g.view.plane;
            if (availability(g, inspect).allowed() == excluded) throw Fault("wrong held processEdit admission");
            experiment_command(g, inspect, input);
        } else if (!other_edit_selection(g, a(0), a(1), a(2) != 0, input)) {
            g.schedule.windows = {input.front, Window::edit};
            apply_command(g, {a(2) ? Command::Kind::dig : Command::Kind::walk, a(0), a(1)});
        }
    } else if (fn == "processSpider") process_spider(g, a(0), a(1), a(2));
    else if (fn == "CenterAnt") center_ant(g, edit);
    else if (fn == "ResetYellowVars") reset_yellow_vars(g, a(0), a(1), a(2));
    else if (fn == "RandWorld") rand_world(g, a(0), a(1), a(2), a(3), a(4));
    else if (fn == "InitYelloAnt") init_yellow_ant(g);
    else if (fn == "YellowCommandKey") {
        if (a(0) == 0x88) std::cout << stop_player(g, edit).raw();
        else if (a(0) == 0x824) {
            player_command(g, {Command::Kind::spider_laser_toggle}, input);
            std::cout << 1;
        } else throw Fault("unexpected player key");
    } else if (fn == "AntMenu") {
        using Kind = Command::Kind;
        i16 item = -1;
        if (g.player.mode <= 1) item = a(0);
        std::cout << item.raw();
        if (item >= 0) {
            const std::array<Command, 3> spider{{
                {Kind::spider_target_begin_or_cancel},
                {reverse ? Kind::spider_laser_toggle : Kind::spider_hunt_toggle},
                {Kind::exchange_begin_or_cancel}}};
            const std::array<Command, 2> queen{{
                {Kind::queen_drop_or_lift}, {Kind::queen_become_worker}}};
            const std::array<Command, 5> ant{{
                {Kind::recruit, 5}, {Kind::recruit, (keyboard_flags(keys) & 3) ? i16{1000} : i16{10}},
                {Kind::release}, {Kind::release, 1}, {Kind::exchange_begin_or_cancel}}};
            player_command(g, g.player.mode == 1 ? spider.at(item.raw()) :
                           g.player.type == 64 && !g.player.nest_started ? queen.at(item.raw()) :
                           ant.at(item.raw()), input);
        }
    } else if (fn == "DoHealthSetY" || fn == "DoWarnSetB")
        set_health_warning(g, fn == "DoWarnSetB", a(0), edit);
    else if (fn == "YellowCommand") {
        using Kind = Command::Kind;
        const std::array<Command, 12> commands{{
            {Kind::recruit, 5}, {Kind::recruit, 10}, {Kind::recruit, 1000},
            {Kind::release}, {Kind::release, 1}, {Kind::exchange_begin_or_cancel},
            {Kind::alarm_toggle}, {Kind::queen_drop_or_lift}, {Kind::queen_become_worker},
            {Kind::spider_target_begin_or_cancel}, {Kind::spider_hunt_toggle},
            {Kind::spider_laser_toggle}}};
        const auto& cmd = commands.at((a(0) - 1).raw());
        if (cmd.kind == Kind::recruit && cmd.value == 1000 && g.player.mode <= 1) {
            g.schedule.windows = {Window::edit};
            submit(g, cmd);
        } else yellow_command(g, cmd, input);
    }
    else if (fn == "YellowBirth") yellow_birth(g, a(0), a(1), a(2), a(3), a(4), input);
    else if (fn == "SetAlarmDropState") set_alarm_drop_state(g, a(0), a(1));
    else if (fn == "win_EditChanged") edit_changed(g);
    else if (fn == "DoLaserFire") laser_fire(g, input);
    else if (fn == "SpiderDialog") spider_dialog(g, input);
    else if (fn == "ABS") std::cout << absolute(a(0)).raw();
    else if (fn == "MacTickCount") std::cout << mac_tick(edit).raw();
    else if (fn == "InitSpider") init_spider(g);
    else if (fn == "MoveSpider") move_spider(g, input);
    else if (fn == "KillSpider") kill_spider(g);
    else if (fn == "ScanForAnts") std::cout << scan_for_ants(g).raw();
    else if (fn == "SFoundAnt") std::cout << spider_found_ant(g).raw();
    else if (fn == "SpiderScan") std::cout << spider_scan(g, input).raw();
    else if (fn == "SGetDis") std::cout << spider_distance(a(0), a(1), a(2), a(3)).raw();
    else if (fn == "InitSow") init_sow(g);
    else if (fn == "InitPillar") init_pillar(g);
    else if (fn == "InitAntLions") init_ant_lions(g, a(0));
    else if (fn == "AddRandAntLion") add_rand_ant_lion(g);
    else if (fn == "AddAntLion") add_ant_lion(g, a(0), a(1));
    else if (fn == "DoSow") do_sow(g);
    else if (fn == "SmoothEdgesB") smooth_edges(g, black, a(0), a(1));
    else if (fn == "SmoothEdgesR") smooth_edges(g, red, a(0), a(1));
    else if (fn == "DoAntLions") do_ant_lions(g, input);
    else if (fn == "SetAntLion") set_ant_lion(g, a(0));
    else if (fn == "KillAntLion") kill_ant_lion(g, a(0));
    else if (fn == "FindInLionList") std::cout << find_in_lion_list(g, a(0), a(1)).raw();
    else if (fn == "DoPillar") do_pillar(g);
    else if (fn == "StorePillarMap") store_pillar_map(g, a(0), a(1));
    else if (fn == "ReplacePillarMap") replace_pillar_map(g, a(0), a(1));
    else if (fn == "MakeAPill") make_a_pill(g);
    else if (fn == "PlacePillTile") place_pill_tile(g, a(0), a(1), a(2));
    else if (fn == "PillGetLife") std::cout << pill_get_life(g, a(0), a(1)).raw();
    else if (fn == "IsPillDead") std::cout << is_pill_dead(g).raw();
    else if (fn == "MakePillFood") make_pill_food(g);
    else if (fn == "PillFoodTile") pill_food_tile(g, a(0), a(1));
    else if (fn == "AddBlackAnts") add_black_ants(g, a(0));
    else if (fn == "AddRedAnts") add_red_ants(g, a(0));
    else if (fn == "GrabMap") std::cout << grab_map(g, a(0), a(1)).raw();
    else if (fn == "GenerateTutorial") generate_tutorial(g, input);
    else if (fn == "GiveLesson") give_lesson(g, a(0), input);
    else if (fn == "LessonDone") std::cout << lesson_done(g, a(0), input).raw();
    else if (fn == "RunTutor") run_tutor(g, input);
    else if (fn == "Feedback") feedback(g, input);
    else if (fn == "FullCount") full_count(g, input);
    else if (fn == "CountUpdate") count_update(g, input);
    else if (fn == "CompactListA") compact_surface_list(g);
    else if (fn == "CompactListB") compact_nest_list(g, black);
    else if (fn == "CompactListR") compact_nest_list(g, red);
    else if (fn == "RemoveFromAList") remove_surface_ant(g, a(0));
    else if (fn == "FindInAList") std::cout << find_surface_ant(g, a(0), a(1)).raw();
    else if (fn == "FindInBList") std::cout << find_nest_ant(black, a(0), a(1), a(2)).raw();
    else if (fn == "FindInRList") std::cout << find_nest_ant(red, a(0), a(1), a(2)).raw();
    else if (fn == "DrownBList") drown_nest_list(g, black, a(0));
    else if (fn == "DrownRList") drown_nest_list(g, red, a(0));
    else if (fn == "ExitHole") std::cout << exit_hole(g, a(0), a(1), a(2), a(3), a(4)).raw();
    else if (fn == "AddAntToAList") add_surface_ant(g, a(0), a(1), a(2), a(3), a(4));
    else if (fn == "GetFromAlist") std::cout << get_from_surface_list(g, a(0)).raw();
    else if (fn == "DigMyNewHole") std::cout << dig_my_new_hole(g, a(0), a(1)).raw();
    else if (fn == "CreateNewHole") create_new_hole(g, a(0), a(1));
    else if (fn == "FloodNestB") flood_black_nest(g);
    else if (fn == "DoWater") do_water(g);
    else if (fn == "PlaceDrop") place_drop(g, a(0));
    else if (fn == "InitWater") init_water(g);
    else if (fn == "AddWater") add_water(g, a(0));
    else if (fn == "DropWater") drop_water(g, a(0));
    else if (fn == "PickupFoodA") pickup_surface_food(g, a(0), a(1));
    else if (fn == "PickupFoodB") pickup_nest_food(g, g.black, a(0), a(1));
    else if (fn == "PickupFoodR") pickup_nest_food(g, g.red, a(0), a(1));
    else if (fn == "DropFoodA") std::cout << drop_surface_food(g, a(0), a(1)).raw();
    else if (fn == "FoodFall") food_fall(g, a(0), a(1));
    else if (fn == "PlaceEggB") place_egg(g, Side::black, a(0), a(1), a(2));
    else if (fn == "PlaceEggR") place_egg(g, Side::red, a(0), a(1), a(2));
    else if (fn == "GetDir") std::cout << get_dir(a(0), a(1), a(2), a(3)).raw();
    else if (fn == "GetDis") std::cout << get_dis(a(0), a(1), a(2), a(3)).raw();
    else if (fn == "InNestBounds") std::cout << in_nest_bounds(a(0), a(1)).raw();
    else if (fn == "GetExitDirB") std::cout << get_exit_dir(g, black, a(0), a(1), a(2)).raw();
    else if (fn == "GetExitDirR") std::cout << get_exit_dir(g, red, a(0), a(1), a(2)).raw();
    else if (fn == "GetEnterDirB") std::cout << get_enter_dir(g, black, a(0), a(1), a(2)).raw();
    else if (fn == "GetEnterDirR") std::cout << get_enter_dir(g, red, a(0), a(1), a(2)).raw();
    else if (fn == "TryAntTheme") try_ant_theme(g, edit);
    else if (fn == "SeedSRand") seed_sim(g, next_tick(edit));
    else if (fn == "SeedRRand") {
        const auto first = next_tick(edit);
        seed_runtime(g, first, next_tick(edit));
    }
    else if (fn == "FillHolesBN") fill_holes(g, g.black);
    else if (fn == "FillHolesRN") fill_holes(g, g.red);
    else if (fn == "ColonySmellBN") decay_home_scent(g.black);
    else if (fn == "ColonySmellRN") decay_home_scent(g.red);
    else if (fn == "ColonySmellBT") decay_black_trail(g);
    else if (fn == "ColonySmellRT") decay_red_trail(g);
    else if (fn == "SmoothAlarm") smooth_alarm(g);
    else if (fn == "AlarmHere") alarm_here(g, a(0), a(1), a(2));
    else if (fn == "AlarmHere2") alarm_here2(g, a(0), a(1), a(2));
    else if (fn == "JamScentBN") jam_scent(g, Scent::black_home, a(0), a(1), a(2));
    else if (fn == "JamScentRN") jam_scent(g, Scent::red_home, a(0), a(1), a(2));
    else if (fn == "JamScentBT") jam_scent(g, Scent::black_trail, a(0), a(1), a(2));
    else if (fn == "JamScentRT") jam_scent(g, Scent::red_trail, a(0), a(1), a(2));
    else if (fn == "DecTSmell") dec_trail(g, a(0), a(1), a(2));
    else if (fn == "GetSmellT") std::cout << get_smell_t(g, a(0), a(1), a(2), a(3)).raw();
    else if (fn == "SetAntIndex") set_ant_index(g, a(0), a(1), a(2), a(3), a(4), a(5), a(6));
    else if (fn == "FindLifeIndex")
        std::cout << find_life_index(g, a(0), a(1), a(2), a(3), a(4), a(5)).raw();
    else if (fn == "FindAntIndex") std::cout << find_ant_index(g, a(0), a(1), a(2), a(3)).raw();
    else if (fn == "AddAntToList")
        std::cout << add_ant_to_list(g, a(0), a(1), a(2), a(3), a(4), a(5)).raw();
    else if (fn == "IsThisEgg") std::cout << is_this_egg(a(0)).raw();
    else if (fn == "IsThisFood") std::cout << is_this_food(g, a(0), a(1)).raw();
    else if (fn == "IsItFoodAt") std::cout << is_food_at(g, a(0), a(1), a(2)).raw();
    else if (fn == "IsItAHole") std::cout << is_hole_at(g, a(0), a(1), a(2)).raw();
    else if (fn == "IsLiftable") std::cout << is_liftable(g, a(0), a(1), a(2)).raw();
    else if (fn == "DropPebble") drop_pebble(g, a(0), a(1), a(2));
    else if (fn == "DropMyFood")
        std::cout << drop_player_food(g, a(0), a(1), a(2), a(3), a(4), keys).raw();
    else if (fn == "DropMyRock")
        std::cout << drop_player_rock(g, a(0), a(1), a(2), a(3), a(4), keys).raw();
    else if (fn == "DropMyObject")
        std::cout << drop_player_object(g, a(0), a(1), a(2), a(3), a(4), keys).raw();
    else if (fn == "PickupMyFood") std::cout << pickup_player_food(g, a(0), a(1), a(2)).raw();
    else if (fn == "PickupMyObject") std::cout << pickup_player_object(g, a(0), a(1), a(2)).raw();
    else if (fn == "TryMyDropOrLift")
        std::cout << try_player_drop_or_lift(g, a(0), a(1), a(2), input).raw();
    else if (fn == "IsThisPebble") std::cout << is_this_pebble(a(0), a(1)).raw();
    else if (fn == "IsItNFood") std::cout << is_nest_food(a(0)).raw();
    else if (fn == "ClearLife") clear_life(g, a(0), a(1), a(2), a(3));
    else if (fn == "ClearMyLife") clear_player_life(g, a(0), a(1), a(2), a(3), a(4));
    else if (fn == "MoveMyLife") move_player_life(g, a(0), a(1), a(2), a(3), a(4));
    else if (fn == "DoEditAndMapUpdateDraw") edit_and_map_update_draw(g, edit);
    else if (fn == "GotoMyAnt") {
        if (g.type == game_type::experimental) refused_focus(Kind::focus_player);
        else goto_my_ant(g, edit);
    }
    else if (fn == "TargetAnt") target_ant(g);
    else if (fn == "EndTargetMode") end_target_mode(g);
    else if (fn == "StartLifeTransfer") start_life_transfer(g);
    else if (fn == "EndLifeTransferMode") end_life_transfer_mode(g);
    else if (fn == "ExchangeLives") exchange_lives(g, a(0), a(1), a(2), input);
    else if (fn == "DoLifeExchange") std::cout << do_life_exchange(g, a(0), a(1), a(2), keys).raw();
    else if (fn == "DropMyEgg")
        std::cout << drop_player_egg(g, a(0), a(1), a(2), a(3), a(4), keys).raw();
    else if (fn == "PickupMyRock") std::cout << pickup_player_rock(g, a(0), a(1), a(2)).raw();
    else if (fn == "EatMyFood") {
        if (args.size() == 1) eat_player_food(g, a(0), input);
        else {
            using E = EatingEvent;
            constexpr std::array routes{E::idle, E::pending, E::close, E::idle, E::outside, E::inside};
            const auto event = routes.at(a(1).raw());
            std::array<std::optional<i16>, 7> bios_keys{};
            // The held BIOS key arrives after the second sound.
            if (a(1) == 3) std::fill(bios_keys.begin() + 4, bios_keys.end(), i16{27});
            const i16 flags[] = {2, 2};
            g.schedule.clock.dialog_stamp = 100;
            g.schedule.clock.dialog_delay = 5400;
            g.schedule.windows = {Window::edit};
            if (input.front == Window::yard) g.schedule.windows.insert(g.schedule.windows.begin(), Window::yard);
            input.modal_edit_draws = {};
            input.eating = {true, {&event, 1}, bios_keys, flags};
            eat_player_food(g, a(0), input);
            std::cout << g.view.eating_overlay << ' ' << g.schedule.clock.dialog_stamp.raw()
                      << ' ' << g.schedule.clock.dialog_delay.raw();
        }
    }
    else if (fn == "PickupMyEgg") std::cout << pickup_player_egg(g, a(0), a(1), a(2)).raw();
    else if (fn == "TileCanBeMovedOn")
        std::cout << tile_can_be_moved_on(g, a(0), a(1), a(2), a(3), a(4), a(5), a(6)).raw();
    else if (fn == "IsNotBarrier") std::cout << is_not_barrier(g, a(0)).raw();
    else if (fn == "IsNotObstacle") std::cout << is_not_obstacle(g, a(0), a(1), a(2)).raw();
    else if (fn == "IsItYellow") std::cout << is_player_at(g, a(0), a(1), a(2)).raw();
    else if (fn == "IsLessThanHole") std::cout << is_less_than_hole(g, a(0)).raw();
    else if (fn == "IsSamePlane") std::cout << is_same_plane(g, a(0)).raw();
    else if (fn == "DoAntSimB") do_ant_sim_b(g, input);
    else if (fn == "DoNestAntB") do_nest_ant_b(g, a(0), a(1), a(2), input);
    else if (fn == "RaidInB") raid_in_b(g, a(0), a(1), a(2), input);
    else if (fn == "RaidOutB") raid_out_b(g, a(0), a(1), a(2), input);
    else if (fn == "DoRestB") do_rest_b(g, a(0), a(1), a(2), input);
    else if (fn == "DoDrownB") do_drown_b(g, a(0), a(1), a(2));
    else if (fn == "DoRandB") do_rand_b(g, a(0), a(1), a(2), a(3), input);
    else if (fn == "DoRecruitN") do_recruit_n(g, a(0), a(1), a(2), input);
    else if (fn == "DoNestFightB") do_nest_fight_b(g, a(0), a(1));
    else if (fn == "CheckNestFightB") std::cout << check_nest_fight_b(g, a(0), a(1), a(2), input).raw();
    else if (fn == "DropFoodB") std::cout << drop_food_b(g, a(0), a(1)).raw();
    else if (fn == "SimEggB") sim_egg_b(g, a(0), a(1));
    else if (fn == "SimQueenB") sim_queen_b(g, a(0), a(1), a(2), a(3), input);
    else if (fn == "GetBestDir") std::cout << get_best_dir(g, a(0), a(1), a(2), a(3), a(4)).raw();
    else if (fn == "QueenMoveB") std::cout << queen_move_b(g, a(0), a(1), a(2), input).raw();
    else if (fn == "MakeNewTailB") make_new_tail_b(g, a(0));
    else if (fn == "KillTailB") kill_tail_b(g, a(0));
    else if (fn == "LostHeadB") std::cout << lost_head_b(g, a(0), a(1), a(2)).raw();
    else if (fn == "LostTailB") std::cout << lost_tail_b(g, a(0), a(1), a(2)).raw();
    else if (fn == "TryMoveDirB") std::cout << try_move_dir_b(g, a(0), a(1), a(2), input).raw();
    else if (fn == "DoNestingB") do_nesting_b(g, a(0), a(1), a(2), a(3), input);
    else if (fn == "TryEatFoodB") try_eat_food_b(g, a(0), a(1));
    else if (fn == "EatFoodB") eat_food_b(g, a(0), a(1));
    else if (fn == "StealFoodB") steal_food_b(g, a(0), a(1));
    else if (fn == "DecEatB") dec_eat_b(g);
    else if (fn == "DoFoodInB") do_food_in_b(g, a(0), a(1), a(2), input);
    else if (fn == "DoDigInB") do_dig_in_b(g, a(0), a(1), a(2), a(3), input);
    else if (fn == "DoDigOutB") do_dig_out_b(g, a(0), a(1), a(2), input);
    else if (fn == "LeaveNestB") std::cout << leave_nest_b(g, a(0), a(1)).raw();
    else if (fn == "GetOutB") std::cout << get_out_b(g, a(0), input).raw();
    else if (fn == "DoAntSimR") do_ant_sim_r(g, input);
    else if (fn == "DoNestAntR") do_nest_ant_r(g, a(0), a(1), a(2), input);
    else if (fn == "RaidInR") raid_in_r(g, a(0), a(1), a(2));
    else if (fn == "StayInR") stay_in_r(g, a(0), a(1), a(2));
    else if (fn == "RaidOutR") raid_out_r(g, a(0), a(1), a(2));
    else if (fn == "DoRestR") do_rest_r(g, a(0), a(1), a(2), input);
    else if (fn == "DoDrownR") do_drown_r(g, a(0), a(1), a(2));
    else if (fn == "DoRandR") do_rand_r(g, a(0), a(1), a(2), a(3), input);
    else if (fn == "DoNestFightR") do_nest_fight_r(g, a(0), a(1));
    else if (fn == "CheckNestFightR") std::cout << check_nest_fight_r(g, a(0), a(1), a(2), input).raw();
    else if (fn == "DropFoodR") std::cout << drop_food_r(g, a(0), a(1)).raw();
    else if (fn == "SimEggR") sim_egg_r(g, a(0), a(1));
    else if (fn == "SimQueenR") sim_queen_r(g, a(0), a(1), a(2), a(3));
    else if (fn == "QueenMoveR") std::cout << queen_move_r(g, a(0), a(1), a(2)).raw();
    else if (fn == "MakeNewTailR") make_new_tail_r(g, a(0));
    else if (fn == "KillTailR") kill_tail_r(g, a(0));
    else if (fn == "LostHeadR") std::cout << lost_head_r(g, a(0), a(1), a(2)).raw();
    else if (fn == "LostTailR") std::cout << lost_tail_r(g, a(0), a(1), a(2)).raw();
    else if (fn == "TryMoveDirR") std::cout << try_move_dir_r(g, a(0), a(1), a(2)).raw();
    else if (fn == "DoNestingR") do_nesting_r(g, a(0), a(1), a(2), a(3));
    else if (fn == "TryEatFoodR") try_eat_food_r(g, a(0), a(1));
    else if (fn == "EatFoodR") eat_food_r(g, a(0), a(1));
    else if (fn == "StealFoodR") steal_food_r(g, a(0), a(1));
    else if (fn == "DecEatR") dec_eat_r(g);
    else if (fn == "DoFoodInR") do_food_in_r(g, a(0), a(1), a(2), input);
    else if (fn == "DoDigInR") do_dig_in_r(g, a(0), a(1), a(2), a(3), input);
    else if (fn == "DoDigOutR") do_dig_out_r(g, a(0), a(1), a(2), input);
    else if (fn == "GetOutR") std::cout << get_out_r(g, a(0)).raw();
    else if (fn == "FightBalloons")
        report_balloon(g.view, g.view.balloons.fight, a(0), a(1), a(2));
    else if (fn == "RestBalloons")
        report_balloon(g.view, g.view.balloons.rest, a(0), a(1), a(2));
    else if (fn == "QueenBalloons")
        report_balloon(g.view, g.view.balloons.queen, a(0), a(1), a(2));
    else if (fn == "EggBalloons")
        report_balloon(g.view, g.view.balloons.egg, a(0), a(1), a(2));
    else if (fn == "DoAntSim") {
        if (input.front == Window::yard) g.schedule.windows = {Window::yard};
        g.schedule.relocation_choices = points(0);
        do_ant_sim(g, yard_input, end ? &*end : nullptr);
        if (g.schedule.relocating) throw Fault("DoAntSim: missing populated patch");
        if (!g.schedule.relocation_choices.empty()) throw Fault("DoAntSim: unused selection");
    }
    else if (fn == "DoSmells") do_smells(g, input);
    else if (fn == "ClrModePop") clear_mode_pop(g);
    else if (fn == "TallyModePop") tally_mode_pop(g);
    else if (fn == "FeedAnts") feed_ants(g);
    else if (fn == "DoAntSimA") do_ant_sim_a(g, input);
    else if (fn == "SimEggA") sim_egg_a(g, a(0));
    else if (fn == "SimQueenA") sim_queen_a(g, a(0));
    else if (fn == "LostHeadA") std::cout << lost_head_a(g, a(0), a(1), a(2)).raw();
    else if (fn == "DoRestAnt") do_rest_ant(g, a(0));
    else if (fn == "DoRepoLoit") do_repo_loit(g, a(0), input);
    else if (fn == "DoRepoExit") do_repo_exit(g, a(0), input);
    else if (fn == "DoRepoFly") do_repo_fly(g, a(0));
    else if (fn == "DoDefendNest") do_defend_nest(g, a(0), input);
    else if (fn == "DoRandAntA") do_rand_ant_a(g, a(0), input);
    else if (fn == "DoRandAntAA") do_rand_ant_aa(g, a(0), input);
    else if (fn == "DoDigOutAntA") do_dig_out_ant_a(g, a(0));
    else if (fn == "DoToNestAnt") do_to_nest_ant(g, a(0), input);
    else if (fn == "DoToAlarm") do_to_alarm(g, a(0), input);
    else if (fn == "DoReturnFoodAnt") do_return_food_ant(g, a(0));
    else if (fn == "DoForageAnt") do_forage_ant(g, a(0), input);
    else if (fn == "DoRecruitAnt") do_recruit_ant(g, a(0), input);
    else if (fn == "GoInNest") go_in_nest(g, a(0), a(1), a(2));
    else if (fn == "StartFightA") start_fight_a(g, a(0), a(1), a(2), a(3), a(4));
    else if (fn == "GetWinner") std::cout << get_winner(g, a(0), a(1)).raw();
    else if (fn == "DoFightA") do_fight_a(g, a(0));
    else if (fn == "DeadAntHere") dead_ant_here(g, a(0), a(1), a(2));
    else if (fn == "RandTurn") std::cout << rand_turn(g, a(0)).raw();
    else if (fn == "DoAttackAnt") do_attack_ant(g, a(0), input);
    else if (fn == "IsItHole") std::cout << is_surface_hole(g, a(0), a(1)).raw();
    else if (fn == "IsItFood") std::cout << is_surface_food(g, a(0)).raw();
    else if (fn == "MakeRedInitiator") make_red_initiator(g);
    else if (fn == "DoRedInitiator") do_red_initiator(g, a(0), input);
    else if (fn == "GetNewRedTask") get_new_red_task(g);
    else if (fn == "GetRedBestDirs")
        std::cout << get_red_best_dirs(g, a(0), a(1), a(2), a(3), a(4)).raw();
    else if (fn == "EndGameDialog") end_game_dialog(g, end);
    else if (fn == "HistUpdate") history_update(g);
    else if (fn == "DoTroph") do_troph(g, a(0), a(1), a(2), input);
    else if (fn == "DoSimYard") do_sim_yard(g, yard_input);
    else if (fn == "SendBoyMsg") send_boy_msg(g, yard_input, a(0));
    else if (fn == "SimRain") sim_rain(g, yard_input);
    else if (fn == "SimKidOutside") sim_kid_outside(g, yard_input);
    else if (fn == "GetMowDir") std::cout << get_mow_dir(g, yard_input, a(0), a(1)).raw();
    else if (fn == "NotMowed") std::cout << not_mowed(g, a(0), a(1)).raw();
    else if (fn == "IsValidYard") std::cout << is_valid_yard(a(0), a(1)).raw();
    else if (fn == "InitGrassMap") init_grass_map(g);
    else if (fn == "SimKidInside") sim_kid_inside(g, yard_input);
    else if (fn == "SimBird") sim_bird(g);
    else if (fn == "SimCat") sim_cat(g, yard_input);
    else if (fn == "SimDog") sim_dog(g, yard_input);
    else if (fn == "FollowBoyDir") std::cout << follow_boy_dir(g, yard_input).raw();
    else if (fn == "FollowCatDir") std::cout << follow_cat_dir(g).raw();
    else if (fn == "MakeBark") make_bark(g, yard_input, a(0), a(1));
    else if (fn == "FootFall") foot_fall(g, a(0), a(1), input);
    else if (fn == "MowerFall") mower_fall(g, a(0), a(1), input);
    else if (fn == "MaintainSwarm") maintain_swarm(g);
    else if (fn == "SimColonies") sim_colonies(g, &payoff);
    else if (fn == "GetNearbyPatches") std::cout << get_nearby_patches(g, a(0), a(1)).raw();
    else if (fn == "Reproduce") reproduce(g, a(0), a(1), a(2));
    else if (fn == "StartMigrate") start_migrate(g, a(0), a(1));
    else if (fn == "EndMigrate") end_migrate(g, a(0), a(1));
    else if (fn == "XferPatch") xfer_patch(g, payoff);
    else if (fn == "YardArea") {
        const Command cmd{a(2) ? Kind::yard_transfer_patch : Kind::yard_select_patch, a(0), a(1)};
        if (!a(2) && a(0) >= 0 && a(0) < 12 && a(1) >= 0 && a(1) < 16) {
            g.schedule.windows = {input.front};
            submit(g, cmd);
        } else yard_command(g, cmd, input);
    } else if (fn == "ProcYardEvent") {
        using Kind = Command::Kind;
        if (a(0) == 0x190b) yard_command(g, {Kind::yard_mating_flight}, input);
        else if (a(0) == 0x1910) yard_command(g, {Kind::yard_place_queen, a(1), a(2)}, input);
        else {
            g.schedule.windows = {input.front};
            submit(g, {Kind::yard_queen_placement_mode, a(0) == 0x190d ? i16{1} : i16{0}});
        }
    } else if (fn == "SpecialXfer" || fn == "PlaceQueenInYard") {
        auto view = payoff;
        if (fn == "SpecialXfer") {
            begin_relocation(g, view);
            for (std::size_t i = 0; i < args.size(); i += 2)
                select_relocation(g, a(i), a(i + 1), view);
            if (g.schedule.relocating) throw Fault("missing populated patch");
        } else place_queen_in_yard(g, a(0), a(1), view, points(2));
    }
    else if (fn == "GetStrategy") get_strategy(g, edit);
    else if (fn == "GstrB") std::cout << gstr_b(g).raw();
    else if (fn == "SetCasteProd") set_caste_prod(g);
    else if (fn == "SetModeProd") set_mode_prod(g);
    else if (fn == "GstrR") std::cout << gstr_r(g, edit).raw();
    else if (fn == "StartAttack") start_attack(g, edit);
    else if (fn == "ForceModeA") force_mode_a(g, a(0), a(1), a(2));
    else if (fn == "ForceModeB") force_mode_b(g, a(0), a(1), a(2));
    else if (fn == "Recruit") recruit(g, a(0));
    else if (fn == "UnRecruit") unrecruit(g, a(0));
    else if (fn == "RecruitRed") recruit_red(g, a(0));
    else if (fn == "UnRecruitRed") unrecruit_red(g);
    else if (fn == "GetNewMode") std::cout << get_new_mode(g, a(0), a(1)).raw();
    else if (fn == "GetNewModeB") std::cout << get_new_mode_b(g, a(0)).raw();
    else if (fn == "GetNewModeR") std::cout << get_new_mode_r(g, a(0)).raw();
    else if (fn == "GetForageDir") std::cout << get_forage_dir(g, a(0), a(1), a(2), a(3)).raw();
    else if (fn == "GetNestDir") std::cout << get_nest_dir(g, a(0), a(1), a(2), a(3)).raw();
    else if (fn == "GetAlarmDir") std::cout << get_alarm_dir(g, a(0), a(1), a(2)).raw();
    else if (fn == "GetRandDir") std::cout << get_rand_dir(g, a(0), a(1), a(2)).raw();
    else if (fn == "GetDefendDir") std::cout << get_defend_dir(g, a(0), a(1), a(2)).raw();
    else if (fn == "GetRedDefendDir") std::cout << get_red_defend_dir(g, a(0), a(1), a(2)).raw();
    else if (fn == "Bounce") std::cout << bounce(g, a(0), a(1)).raw();
    else if (fn == "DoExpMenu" || fn == "EditToolsMenu" || fn == "MapToolsMenu") {
        std::optional<i16> subtype;
        if (a(1) >= 0) subtype = a(1);
        if (fn == "DoExpMenu") std::cout << experiment::choose_tool(g, a(0), subtype).raw();
        else experiment::tools_menu(g, a(0), subtype);
        std::cout << ' ' << g.schedule.clock.tick.raw();
    } else if (fn == "SetExpTool") experiment::set_tool(g, a(0));
    else if (fn == "MagnifyMenu") std::cout << experiment::magnify(g, a(0), a(1), a(2)).life.raw();
    else if (fn == "processExp") {
        experiment::process(g, a(0), a(1), points(2), reverse, input);
    } else if (fn == "DoTool") experiment::do_tool(g, a(0), a(1), reverse, input);
    else if (fn == "ReDrawMapEdit") experiment::redraw(g, a(0), input);
    else if (fn == "DropWall") experiment::wall(g, a(0), a(1), a(2), a(3), reverse);
    else if (fn == "ConnectAll") experiment::connect_all(g, a(0), a(1));
    else if (fn == "ConnectWall") experiment::connect_wall(g, a(0), a(1));
    else if (fn == "ExpDig") experiment::dig(g, a(0), a(1), a(2), a(3), reverse, edit);
    else if (fn == "ClearLifeB") experiment::clear_life(g, black, a(0), a(1));
    else if (fn == "ClearLifeR") experiment::clear_life(g, red, a(0), a(1));
    else if (fn == "FillDirtB") experiment::fill_dirt(g, black, a(0), a(1));
    else if (fn == "FillDirtR") experiment::fill_dirt(g, red, a(0), a(1));
    else if (fn == "ExpAddAnt") experiment::add_ant(g, a(0), a(1));
    else if (fn == "ExpAddFood") experiment::add_food(g, a(0), a(1), reverse);
    else if (fn == "IncFoodHere") std::cout << experiment::change_food(g, a(0), a(1), reverse).raw();
    else if (fn == "ExpIncSmell") experiment::scent(g, a(0), a(1), reverse);
    else if (fn == "SmoothMany") experiment::smooth_many(g, a(0), a(1));
    else if (fn == "SmoothACell") experiment::smooth_cell(g, a(0), a(1));
    else if (fn == "GetSM") std::cout << experiment::get_sm(g, a(0), a(1)).raw();
    else if (fn == "SetSM") experiment::set_sm(g, a(0), a(1), a(2));
    else if (fn == "ExpKillAnts") experiment::kill(g, a(0), a(1));
    else throw Fault("unknown simulation function " + fn);
    // A missed read can shift the next encounter without changing this call's state.
    std::cout << ' ' << (ticks_before - edit.ticks.size()) << '\n';
}

int main() try {
    std::ios::sync_with_stdio(false);
    for (const auto& b : bindings())
        std::cout << b.name << ' ' << static_cast<int>(b.type) << ' ' << b.count << '\n';
    std::cout << "-" << std::endl;
    std::string line, bytes;
    std::array<int, 8> lengths;
    if (!std::getline(std::cin, line)) throw Fault("missing list metadata");
    std::istringstream sizes(line);
    for (auto& length : lengths)
        if (!(sizes >> length)) throw Fault("missing list length");
    while (std::getline(std::cin, line)) {
        Game g;
        auto& b = g.view.balloons;
        std::size_t next = 0;
        for (auto* list : {&g.view.prompts, &b.spider.messages, &b.black.messages, &b.red.messages,
                           &b.eggs.messages, &b.queens.messages, &b.resting.messages, &g.view.advice}) {
            list->length = i16::wrap(lengths.at(next++));
        }
        std::istringstream in(line);
        std::string name;
        in >> name;
        if (name == "startup") {
            int choice, passes, restart, v;
            bool population;
            in >> choice >> passes >> restart >> population;
            for (auto& sample : g.sine) {
                if (!(in >> v)) throw Fault("missing sine sample");
                sample = i16::wrap(v);
            }
            u32 token = 0x93000000;
            for (auto* list : {&g.view.prompts, &b.spider.messages, &b.black.messages, &b.red.messages,
                               &b.eggs.messages, &b.queens.messages, &b.resting.messages, &g.view.advice}) {
                list->first = token;
                token += 0x100000;
            }
            g.view.edit_rect[2] = 320;
            g.view.edit_rect[3] = 192;
            g.view.alternate_edit_rect[2] = 576;
            g.view.alternate_edit_rect[3] = 400;
            SessionSeeds seeds{12345, 424242, {}};
            seeds.startup_ticks[0] = 2;
            seeds.startup_ticks[1] = 3;
            seeds.startup_ticks[2] = 4;
            dump(g); // before the independent startup seed calls
            using Kind = Command::Kind;
            Command c{choice < 0 ? Kind::cancel_new_game : Kind::new_game, i16::wrap(choice)};
            c.startup = seeds;
            apply_command(g, c);
            auto observe = [&] {
                const auto& clock = g.schedule.clock;
                std::cout << clock.tick.raw() << ' ' << clock.dialog_stamp.raw() << ' '
                          << clock.dialog_delay.raw() << ' ' << g.schedule.yard_stamp.raw()
                          << ' ' << g.view.edit_zoomed;
                for (auto w : g.schedule.windows) std::cout << ' ' << static_cast<int>(w);
                std::cout << '\n';
                dump(g);
            };
            observe();
            if (population) apply_command(g, {Kind::yard_mode, 3});
            for (int i = 0; i < passes; ++i) {
                if (population) g.yard.colony_update = 1;
                begin_pass(g);
                finish_pass(g);
                observe();
            }
            std::string op;
            while (in >> op) {
                if (op == "YellowDialog" || op == "YellowBirth" || op == "SpiderDialog") {
                    ActionInput action{u8{0}, {true, {}, &g.schedule.clock}, Window::edit};
                    action.map_open = true;
                    if (op == "YellowDialog") eating_dialog(g, action);
                    else if (op == "YellowBirth") yellow_birth(g, 2, 18, 20, 16, 0, action);
                    else spider_dialog(g, action);
                } else if (op == "SimColonies") {
                    g.clocks.yard_cycle = 32;
                    g.red.adults = 0;
                    for (auto& column : g.yard.red) column.fill(0);
                    for (auto& column : g.yard.black) column.fill(1);
                    sim_colonies(g);
                } else if (op == "CountAnts") {
                    g.surface.ants.end = g.black.nest.ants.end = g.red.nest.ants.end = 0;
                    g.red.castes[5] = 1;
                    g.just_transferred = 0;
                    count_ants(g);
                }
                else if (op == "OpenEditWindow") apply_command(g, {Kind::open_view, 0, 0, Window::edit});
                else if (op == "OpenMapYard") apply_command(g, {Kind::open_view, 0, 0, Window::map});
                else if (op == "OpenModeWindow") apply_command(g, {Kind::open_view, 0, 0, Window::behavior});
                else if (op == "OpenCasteWindow") apply_command(g, {Kind::open_view, 0, 0, Window::caste});
                else if (op == "OpenHistoryWindow") apply_command(g, {Kind::open_view, 0, 0, Window::history});
                else if (op == "OpenInfoWindow") apply_command(g, {Kind::open_view, 0, 0, Window::info});
                else if (op == "DoTab") apply_command(g, {Kind::switch_primary});
                else if (op == "win_Close") apply_command(g, {Kind::window_close});
                else if (op == "win_lower_or_dismiss") apply_command(g, {Kind::window_lower});
                else if (op == "win_track_move") apply_command(g, {Kind::window_move});
                else if (op == "win_track_resize") apply_command(g, {Kind::window_resize});
                else if (op == "win_toggle_zoom") apply_command(g, {Kind::window_zoom});
                else if (op == "win_step_object_focus") apply_command(g, {Kind::window_focus_step, 1});
                else if (op == "win_dispatch_desktop_click")
                    apply_command(g, {Kind::window_focus_or_dismiss, 0, 0, Window::map});
                else if (op == "ProcMapEvent") apply_command(g, {Kind::help, 0, 0, Window::map});
                else if (op == "MapAreaEvent") {
                    Command center{Kind::center_tile, 127, 63};
                    center.plane = i16{1};
                    center.double_click = true;
                    apply_command(g, center);
                }
                else if (op == "ProcHistoryEvent") apply_command(g, {Kind::history_inspect});
                else if (op == "ui_prompt_save_discard_cancel") {
                    int decision;
                    in >> decision;
                    open_prompt(g, Prompt::save_decision);
                    apply_command(g, {Kind::dialog_save_decision, i16::wrap(decision)});
                    std::cout << g.schedule.dialog_result.value().raw() << ' ';
                }
                else if (op == "YellowCommand") {
                    apply_command(g, {Kind::help, 0, 0, Window::player_help});
                    Command done{Kind::dialog_continue};
                    done.elapsed = 1;
                    apply_command(g, done);
                } else if (op == "CheatKeys") {
                    int row, elapsed;
                    in >> row >> elapsed;
                    Command cheat{Kind::cheat};
                    cheat.cheat = static_cast<Cheat>(row);
                    cheat.elapsed = cheat.second_elapsed = u16::wrap(elapsed);
                    apply_command(g, cheat);
                } else if (op == "EndGameDialog") {
                    end_game_dialog(g, std::nullopt);
                    Command done{Kind::end_game_continue};
                    if (choice == game_type::full.raw()) done.elapsed = 1800;
                    apply_command(g, done);
                    apply_command(g, {Kind::new_game, i16::wrap(choice)});
                }
                else if (op == "YardToMap") apply_command(g, {Kind::return_patch});
                else if (op == "OpenMiniMapWin") {
                    apply_command(g, {Kind::minimap});
                    apply_command(g, {Kind::open_view, 0, 0, Window::map});
                } else if (op == "ProcMenu" || op == "ProcYardEvent") {
                    int mode;
                    in >> mode;
                    apply_command(g, {Kind::yard_mode, i16::wrap(mode), 0,
                                      op == "ProcMenu" ? Window::other : Window::yard});
                } else if (op == "DrawCastePopUp") apply_command(g, {Kind::population});
                else if (op == "ScoreDialog") {
                    apply_command(g, {Kind::score});
                    apply_command(g, {Kind::dialog_continue});
                } else throw Fault("unknown desktop test action " + op);
                observe();
            }
            if (restart != -2) {
                apply_command(g, {restart < 0 ? Kind::cancel_new_game : Kind::new_game, i16::wrap(restart)});
                observe();
            }
            continue;
        } else if (name == "world") {
            int seed, v;
            in >> seed;
            for (auto& sample : g.sine) {
                if (!(in >> v)) throw Fault("missing sine sample");
                sample = i16::wrap(v);
            }
            g.type = game_type::quick;
            g.just_transferred = 1;
            g.runtime = RuntimeRng(424242);
            rand_world(g, u16::wrap(seed), 1, 1, 11, 8);
        } else {
            int keys, v, open;
            std::int64_t tick, sample;
            if (!(in >> keys >> tick >> sample >> open)) throw Fault("missing command inputs");
            int front, complete, map_open, song, scenario, dismiss, directed;
            if (!(in >> front >> complete >> map_open >> song >> scenario >> dismiss >> directed))
                throw Fault("missing presentation inputs");
            std::optional<EndGameInput> end;
            if (scenario >= 0) end = EndGameInput{song != 0, i16::wrap(scenario)};
            std::array<i32, 1024> ticks;
            std::array<bool, 512> songs{}, events{}, animation_open{};
            animation_open.fill(open != 0);
            for (int i = 0; i < 512; ++i) songs[i] = i >= complete;
            std::array<bool, 512> abort{};
            abort.at(dismiss) = true;
            if (name == "SpiderDialog" && front) events[0] = true;
            std::array<i16, 16> modal{};
            for (std::size_t i = 0; i < ticks.size(); ++i)
                ticks[i] = i32::wrap(tick) + i32::wrap(i);
            ticks[1] = i32::wrap(sample);
            std::vector<i16> args;
            while (in >> v) args.push_back(i16::wrap(v));
            if (!std::getline(std::cin, bytes)) throw Fault("missing initial state");
            load(g, bytes);
            Trace trace;
            if (directed) {
                g.sim.trace(&trace);
                g.runtime.trace(&trace);
            }
            call(g, name, args, {u8::wrap(keys), {open != 0, ticks},
                                 static_cast<Window>(front), songs, events,
                                 modal, map_open != 0, front != 0, abort, animation_open}, end);
            if (directed) std::cout << g.black_mode_residue.raw() << ' ' << trace.draws << '\n';
        }
        dump(g);
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
