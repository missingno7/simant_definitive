#pragma once

#include "simant/step.hpp"

namespace simant {

void do_ant_move_y(Simulation& g, StepInput input);
void do_ant_sim_y(Simulation& g, StepInput input);
void enter_nest(Simulation& g, StepTime edit);
void exit_nest(Simulation& g, StepTime edit);
i16 get_my_dis(const Simulation& g, i16 p1, i16 x1, i16 y1, i16 p2, i16 x2, i16 y2);
i16 get_my_best_dirs(const Simulation& g, i16 plane, i16 x, i16 y, i16 a, i16 b);
i16 get_my_rand_dirs(const Simulation& g, i16& rot, i16& dir, i16 plane, i16 x, i16 y, i16 a, i16 b);
i16 check_my_best_dirs(const Simulation& g, i16& steps, i16 plane, i16 x, i16 y, i16 a, i16 b);
i16 get_my_next_rand_dirs(Simulation& g, i16 plane, i16 x, i16 y, i16 a, i16 b);
i16 get_my_initial_rand_dir(Simulation& g, i16&, i16&, i16 plane, i16 x, i16 y, i16 a, i16 b);
i16 get_my_best_dir(Simulation& g, i16 plane, i16 x, i16 y, i16 a, i16 b);
i16 get_my_dir(Simulation& g, i16 p1, i16 x1, i16 y1, i16 p2, i16 x2, i16 y2);
void yellow_fight(Simulation& g, i16 list, i16 index, StepInput input);

void release_cargo(Simulation& g, std::optional<u8> modifiers);
// Returns 0 (none), 1 (egg) or 2 (live ant, writes life).
i16 find_replacement(Simulation& g, i16& life);
void finish_birth(Simulation& g, i16 x, i16 y, i16 type, i16 mode);

}  // namespace simant
