#pragma once

#include "simant/step.hpp"

namespace simant {

void make_red_initiator(Simulation& g);
void do_red_initiator(Simulation& g, i16 i, StepInput action);
void get_new_red_task(Simulation& g);
i16 get_red_best_dirs(const Simulation& g, i16 plane, i16 x, i16 y, i16 a, i16 b);

}  // namespace simant
