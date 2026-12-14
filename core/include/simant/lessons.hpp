#pragma once

#include "simant/step.hpp"

namespace simant {

void feedback(Simulation& g, StepInput input);
void run_tutor(Simulation& g, StepInput input);
LessonGoal lesson_goal(i16 lesson);
bool lesson_food_target(const Simulation&, i16 x, i16 y);
struct LessonContent { PictureKey picture; i16 text; };
LessonContent lesson_content(const Simulation&, i16 lesson);
void give_lesson(Simulation& g, i16 lesson, StepInput input);
i16 lesson_done(Simulation& g, i16 lesson, StepInput input);

}  // namespace simant
