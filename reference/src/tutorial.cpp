#include "simant/tutorial.hpp"
#include "simant/game_commands.hpp"
#include "simant/life_tiles.hpp"
#include "simant/world_generation.hpp"
#include "session_view.hpp"
#include "simant/table.hpp"

namespace simant {

// recon: Feedback (src/simulation/tutorial.c)
void feedback(Game& g, ActionInput& input) {
    // sink: native
    if (g.effects) return effect(g, "Feedback");
    if (g.type == game_type::tutorial) run_tutor(g, input);
    if (!g.controls.messages) return;
    auto advice = [&](i16 n, i16 mode) {
        std::optional<Anchor> source;
        if (n >= 2) source = Anchor{Anchor::Kind::black_colony, 0, g.yard.patch[0], g.yard.patch[1]};
        timed_message(g, message_token(g.view.advice, n), 120, mode, input.edit, source);
    };
    const auto& p = g.player;
    if (!p.mode && (p.warn_health > p.health || p.health < 10)) {
        if (p.health < 10)
            advice(0, 1);
        else
            advice(1, 0);
    } else if (g.black.health < g.warn_black_health) {
        advice(2, 0);
    } else if (g.black.adults > g.black.nest.dug) {
        if (!p.mode && !p.nest_started && !g.black.nest.dug)
            advice(3, 0);
        else
            advice(4, 0);
    } else {
        set_default_prompt(g, 0);
    }
}

// recon: RunTutor (src/simulation/tutorial.c)
void run_tutor(Game& g, ActionInput& input) {
    // effect: rule tutorial-observations
    if (++g.tutor_count > 1024) g.tutor_count = 0;
    if (g.tutor_count & 7) return;
    g.lesson_wait++;
    if (!g.lesson_given) {
        give_lesson(g, g.lesson, input);
        g.lesson_given = 1;
        g.lesson_wait = 0;
    } else if (lesson_done(g, g.lesson, input)) {
        g.lesson++;
        g.lesson_given = 0;
    } else if (g.lesson_wait > 15 && mac_tick(input.edit) > g.view.time_temp) {
        g.lesson_given = 0;
    }
}

// recon: GiveLesson (src/simulation/tutorial.c)
LessonContent lesson_content(const Game& g, i16 lesson) {
    constexpr auto pictures = table<i16>({
        0,17000,0,0,17001,0,0,0,0,0,17014,0,17002,17002,
        0,0,17013,17003,0,0,17004,0,0,0,0,0,0,0,
        0,0,0,0,17005,0,0,17006,0,17007,17008,17008,17008,0,
        17009,17009,17010,17010,17011,17011,0,17012,0,0,0,0,0,0});
    i16 text = 11000 + 2 * (lesson - 1);
    if (lesson == 56 || (lesson == 55 && g.lesson_temp)) text += 2;
    return {pictures[lesson - 1], text};
}

// recon: GiveLesson (src/simulation/tutorial.c)
void give_lesson(Game& g, i16 lesson, ActionInput& input) {
    // All 56 cards force PictStrnDialog. On 55 LessonTemp selects only the text.
    if (lesson < 1 || lesson > 56) return;
    // effect: rule tutorial-observations
    if (lesson == 23) add_black_ants(g, 10);
    if (input.edit.clock) {
        const auto [picture, text] = lesson_content(g, lesson);
        run_picture_window(g, 15 * 18, picture, text);
    } else modal_draws(g, input);
    const auto& levels = g.controls.activity.levels;
    switch (lesson.raw()) {
    case 3:
        g.view.time_temp = g.black.nest.dug + 2;
        break;
    case 4:
        g.view.time_temp = g.black.nest.dug + 10;
        break;
    case 7:
    case 26:
        g.lesson_temp = g.player.y + g.player.x;
        g.view.time_temp = mac_tick(input.edit) + i32{600};
        break;
    case 8:
    case 30:
    case 43:
    case 46:
    case 50:
        g.lesson_temp = 0;
        break;
    case 9:
        g.lesson_temp = g.view.origin[1] + g.view.origin[0];
        g.view.time_temp = mac_tick(input.edit) + i32{600};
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
        add_black_ants(g, 0x50);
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
bool lesson_food_target(const Game& g, i16 x, i16 y) {
    return g.surface.terrain[x][y] > 0x47;
}

// recon: LessonDone (src/simulation/tutorial.c)
i16 lesson_done(Game& g, i16 lesson, ActionInput& input) {
    const auto& p = g.player;
    const auto& v = g.view;
    const auto& levels = g.controls.activity.levels;
    auto result = [](bool value) { return value ? i16{1} : i16{0}; };
    // effect: rule tutorial-observations
    switch (lesson_goal(lesson)) {
    case LessonGoal::none: break;
    case LessonGoal::advance:
        return 1;
    case LessonGoal::dig_and_stop:
        return result(g.black.nest.dug > v.time_temp && !p.move);
    case LessonGoal::reach_surface:
        return result(p.plane == 1);
    case LessonGoal::move_and_wait:
        return result(p.y + p.x != g.lesson_temp && !p.distance &&
                      mac_tick(input.edit) > v.time_temp);
    case LessonGoal::scroll_or_wait:
        return result(v.origin[1] + v.origin[0] != g.lesson_temp ||
                      mac_tick(input.edit) > v.time_temp);
    case LessonGoal::focus_map:
        return result(input.front == Window::map); // win_IsWinInFront
    case LessonGoal::focus_local:
        return result(input.front == Window::edit);
    case LessonGoal::reach_food:
        if (p.plane == 1 && !valid_surface(p.x, p.y))
            // stop: invalid
            throw Fault("LessonDone: MeLocX/MeLocY outside MapA");
        return result(p.plane == 1 && lesson_food_target(g, p.x, p.y));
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
    case LessonGoal::view_yard:
        return result(v.plane == 0);
    case LessonGoal::view_house:
        return result(v.yard_mode == 1);
    case LessonGoal::view_surface:
        return result(v.plane == 1);
    case LessonGoal::focus_behavior:
        return result(input.front == Window::behavior);
    case LessonGoal::change_behavior:
        return result(levels[1] + levels[0] != g.lesson_temp);
    case LessonGoal::focus_caste:
        return result(input.front == Window::caste);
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

}  // namespace simant
