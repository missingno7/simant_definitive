#include "simant/lessons.hpp"
#include "simant/life_tiles.hpp"
#include "simant/world_generation.hpp"
#include "simant/table.hpp"

namespace simant {

// recon: Feedback (src/simulation/tutorial.c)
void feedback(Simulation& g, StepInput input) {
    if (g.type == game_type::tutorial) run_tutor(g, input);
    if (!g.controls.messages) return;
    auto advice = [&](AdviceKey key, i16 mode) {
        const bool personal = key == AdviceKey::starving || key == AdviceKey::hungry;
        notify(g, Advice{key, mode != 0}, personal ? subject(g, identity::player) : IndividualId{}, personal ? player_at(g) : patch_at(g));
    };
    const auto& p = g.player;
    if (!p.mode && (p.warn_health > p.health || p.health < 10)) {
        if (p.health < 10)
            advice(AdviceKey::starving, 1);
        else
            advice(AdviceKey::hungry, 0);
    } else if (g.black.health < g.warn_black_health) {
        advice(AdviceKey::low_colony_health, 0);
    } else if (g.black.adults > g.black.nest.dug) {
        if (!p.mode && !p.nest_started && !g.black.nest.dug)
            advice(AdviceKey::start_nest, 0);
        else
            advice(AdviceKey::enlarge_nest, 0);
    } else {
        notify(g, Advice{AdviceKey::clear, false}, {}, patch_at(g));
    }
}

// recon: RunTutor (src/simulation/tutorial.c)
void run_tutor(Simulation& g, StepInput input) {
    if (++g.tutor_count > 1024) g.tutor_count = 0;
    if (g.tutor_count & 7) return;
    g.lesson_wait++;
    g.exercise = {};
    if (!g.lesson_given) {
        give_lesson(g, g.lesson, input);
        g.lesson_given = 1;
        g.lesson_wait = 0;
    } else if (lesson_done(g, g.lesson, input)) {
        g.lesson++;
        g.lesson_given = 0;
    } else if (g.lesson_wait > 15 && input.mac > g.lesson_threshold) {
        g.lesson_given = 0;
    }
}

// recon: GiveLesson (src/simulation/tutorial.c)
LessonContent lesson_content(const Simulation& g, i16 lesson) {
    using enum PictureKey;
    constexpr auto pictures = table<PictureKey>({
        none, lesson_yellow_ant, none, none, lesson_go_outside, none, none, none, none, none,
        lesson_map_overview, none, lesson_food, lesson_food, none, none, lesson_health_setpoint,
        lesson_return_to_nest, none, none, lesson_pick_up_rock, none, none, none, none, none, none,
        none, none, none, none, none, lesson_open_yard, none, none, lesson_open_house, none,
        lesson_return_to_patch, lesson_behavior, lesson_behavior, lesson_behavior, none, lesson_help,
        lesson_help, lesson_colony_bars, lesson_colony_bars, lesson_caste, lesson_caste, none,
        lesson_center_on_ant, none, none, none, none, none, none});
    i16 text = 11000 + 2 * (lesson - 1);
    if (lesson == 56 || (lesson == 55 && g.lesson_temp)) text += 2;
    return {pictures[lesson - 1], text};
}

// recon: GiveLesson (src/simulation/tutorial.c)
void give_lesson(Simulation& g, i16 lesson, StepInput input) {
    // All 56 cards force PictStrnDialog. On 55 LessonTemp selects only the text.
    if (lesson < 1 || lesson > 56) return;
    // recon: GiveLesson (simantw_recon/src/recovered/tu_simtwo_78CA_Feedback)
    // Windows skips the obsolete Help exercise within this very poll.
    if (lesson == 43) lesson = ++g.lesson;
    if (lesson == 23) add_ants(g, Side::black, 10);
    const auto card = lesson_content(g, lesson);
    notify(g, LessonGiven{lesson.raw(), card.text.raw(), card.picture}, {}, patch_at(g));
    const auto& levels = g.controls.activity.levels;
    switch (lesson.raw()) {
    case 3:
        g.lesson_threshold = g.black.nest.dug + 2;
        break;
    case 4:
        g.lesson_threshold = g.black.nest.dug + 10;
        break;
    case 7:
    case 26:
        g.lesson_temp = g.player.y + g.player.x;
        g.lesson_threshold = input.mac + i32{600};
        break;
    case 8:
    case 30:
    case 46:
    case 50:
        g.lesson_temp = 0;
        break;
    case 9:
        g.lesson_temp = input.lesson.navigation;
        g.lesson_threshold = input.mac + i32{600};
        break;
    case 14:
        set_player_health(g, 8);
        break;
    case 27:
        g.lesson_temp = g.player.y + g.player.x;
        break;
    case 41:
        g.lesson_temp = levels[1] + levels[0];
        break;
    case 49:
        add_ants(g, Side::black, 0x50);
        for (i16 row = 0; row < 64; ++row)
            for (i16 col = 0; col < 32; ++col)
                g.surface.alarm[row][col] = 0;
        break;
    }
}

// recon: LessonDone (src/simulation/tutorial.c)
LessonGoal lesson_goal(i16 lesson) {
    switch (lesson.raw()) {
    case 1:
    case 2:
    case 6:
    case 11:
    case 15:
    case 17:
    case 23:
    case 25:
    case 28:
    case 29:
    case 31:
    case 34:
    case 35:
    case 37:
    case 40:
    case 44:
    case 45:
    case 48:
    case 51:
    case 53:
    case 55:
    case 56:
        return LessonGoal::advance;
    case 3:
    case 4:
        return LessonGoal::dig_and_stop;
    case 5:
    case 20:
        return LessonGoal::reach_surface;
    case 7:
    case 26:
        return LessonGoal::move_and_wait;
    case 9:
        return LessonGoal::scroll_or_wait;
    case 10:
    case 32:
    case 42:
        return LessonGoal::focus_map;
    case 12:
    case 49:
        return LessonGoal::focus_local;
    case 13:
        return LessonGoal::reach_food;
    case 14:
        return LessonGoal::health_above_90;
    case 16:
        return LessonGoal::carry_food;
    case 18:
        return LessonGoal::enter_black_nest;
    case 19:
    case 22:
        return LessonGoal::empty_worker;
    case 21:
        return LessonGoal::carry_pebble;
    case 24:
        return LessonGoal::two_followers;
    case 27:
        return LessonGoal::move_leaving_alarm;
    case 30:
        return LessonGoal::exchange_lives;
    case 8:
    case 50:
        return LessonGoal::center_player;
    case 43:
        return LessonGoal::map_help;
    case 46:
        return LessonGoal::inspect_population;
    case 33:
        return LessonGoal::view_yard;
    case 36:
        return LessonGoal::view_house;
    case 38:
        return LessonGoal::view_surface;
    case 39:
        return LessonGoal::focus_behavior;
    case 41:
        return LessonGoal::change_behavior;
    case 47:
        return LessonGoal::focus_caste;
    case 52:
        return LessonGoal::forty_one_followers;
    case 54:
        return LessonGoal::enter_either_nest;
    default: return LessonGoal::none;
    }
}

// recon: LessonDone (src/simulation/tutorial.c)
// The tutorial accepts every surface tile from the first food tile
// upwards, including some non-food terrain. Keep the broader test.
bool lesson_food_target(const Simulation& g, i16 x, i16 y) {
    return g.surface.terrain[x][y] > 0x47;
}

// recon: LessonDone (src/simulation/tutorial.c)
i16 lesson_done(Simulation& g, i16 lesson, StepInput input) {
    const auto& p = g.player;
    const auto& levels = g.controls.activity.levels;
    auto result = [](bool value) { return value ? i16{1} : i16{0}; };
    const auto goal = lesson_goal(lesson);
    switch (goal) {
    case LessonGoal::focus_map:
    case LessonGoal::focus_local:
    case LessonGoal::view_yard:
    case LessonGoal::view_house:
    case LessonGoal::view_surface:
    case LessonGoal::focus_behavior:
    case LessonGoal::focus_caste:
        return result(input.lesson.action == goal);
    case LessonGoal::none: break;
    case LessonGoal::advance:
        return 1;
    case LessonGoal::dig_and_stop:
        return result(g.black.nest.dug > g.lesson_threshold && !p.move);
    case LessonGoal::reach_surface:
        return result(p.plane == 1);
    case LessonGoal::move_and_wait:
        return result(p.y + p.x != g.lesson_temp && !p.distance &&
                      input.mac > g.lesson_threshold);
    case LessonGoal::scroll_or_wait:
        return result(input.lesson.navigation != g.lesson_temp ||
                      input.mac > g.lesson_threshold);
    case LessonGoal::reach_food:
        return result(p.plane == 1 && valid_surface(p.x, p.y) && lesson_food_target(g, p.x, p.y));
    case LessonGoal::health_above_90:
        return result(p.health > 0x5a);
    case LessonGoal::carry_food:
        return result(p.type == 0x18);
    case LessonGoal::enter_black_nest:
        return result(p.plane == 2);
    case LessonGoal::empty_worker:
        return result(p.type == 0x10);
    case LessonGoal::carry_pebble:
        return result(p.type == 0x28);
    case LessonGoal::two_followers:
        return result(g.black.activity_counts[5] > 1);
    case LessonGoal::move_leaving_alarm:
        return result(p.y + p.x != g.lesson_temp && p.drop_alarm && !p.distance);
    case LessonGoal::exchange_lives:
        if (p.drop_alarm) set_alarm_drop_state(g, 0, 1);
        [[fallthrough]];
    case LessonGoal::center_player:
    case LessonGoal::map_help:
    case LessonGoal::inspect_population:
        return result(g.lesson_temp != 0);
    case LessonGoal::change_behavior:
        return result(levels[1] + levels[0] != g.lesson_temp);
    case LessonGoal::forty_one_followers:
        return result(g.black.activity_counts[5] > 0x28);
    case LessonGoal::enter_either_nest:
        if (p.plane == 3) {
            g.lesson_temp = 0;
            return 1;
        }
        if (p.plane == 2) {
            g.lesson_temp = 1;
            return 1;
        }
        break;
    }
    return 0;
}

// recon: GotoMyAnt, CenterAnt (src/ui/view_commands.c)
// recon: ExchangeLives (src/simulation/life_tiles.c)
// recon: ProcMapEvent (src/ui/map_window.c)
void record_lesson_action(Simulation& g) { g.lesson_temp = 1; }

}  // namespace simant
