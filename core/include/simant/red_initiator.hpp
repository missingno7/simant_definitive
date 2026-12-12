#pragma once

#include "simant/presentation.hpp"

namespace simant {

void make_red_initiator(Game& g);
void do_red_initiator(Game& g, i16 i, ActionInput& action);
void get_new_red_task(Game& g);
i16 get_red_best_dirs(const Game& g, i16 plane, i16 x, i16 y, i16 a, i16 b);

}  // namespace simant
