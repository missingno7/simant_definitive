#pragma once

#include "simant/step.hpp"

namespace simant {

void feedback(Simulation& g, StepInput input);
void run_tutor(Simulation& g, StepInput input);
// These name the action requested by the lesson. Center, exchange, map help
// and population all set the same completion latch in the original.
enum class LessonGoal {
    none, advance, dig_and_stop, reach_surface, move_and_wait, scroll_or_wait,
    focus_map, focus_local, reach_food, health_above_90,
    carry_food, enter_black_nest, empty_worker, carry_pebble, two_followers,
    move_leaving_alarm, exchange_lives, center_player, map_help, inspect_population, view_yard, view_house,
    view_surface, focus_behavior, change_behavior, focus_caste, forty_one_followers,
    enter_either_nest
};
LessonGoal lesson_goal(i16 lesson);
bool lesson_food_target(const Simulation&, i16 x, i16 y);
struct LessonContent { i16 picture, text; };
LessonContent lesson_content(const Simulation&, i16 lesson);
void give_lesson(Simulation& g, i16 lesson, StepInput input);
i16 lesson_done(Simulation& g, i16 lesson, StepInput input);

}  // namespace simant
