#pragma once

#include "simant/presentation.hpp"

namespace simant {

void feedback(Game& g, ActionInput& input);
void run_tutor(Game& g, ActionInput& input);
void give_lesson(Game& g, i16 lesson, ActionInput& input);
i16 lesson_done(Game& g, i16 lesson, ActionInput& input);

}  // namespace simant
