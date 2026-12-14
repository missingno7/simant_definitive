#pragma once

#include "simant/digging.hpp"
#include "simant/step.hpp"

namespace simant {

// Startup defaults are applied by Simulation's constructor. Supply the decoded
// sine words before generating any world with automatic food.
void generate_game(Simulation& g, i16 type);
void generate_tutorial(Simulation&, StepInput);
void rand_yard(Simulation& g);
// Patch coordinates select the terrain. The caller owns the yard phase,
// elapsed game time, transfer flag and player nest-started flag.
void rand_world(Simulation& g, u16 seed, i16 black_size, i16 red_size, i16 patch_x, i16 patch_y);

void init_sim_yard(Simulation& g);
void clear_arrays(Simulation& g);
void clear_history(Simulation& g, i16 new_game);
void convert_ideal_caste(Controls& controls);
void init_controls(Simulation& g);
void init_yellow_ant(Simulation& g, Cause cause = Cause::generation);
void make_queen(Simulation& g, Side side, i16 x, i16 y, i16 dir);
void add_ants(Simulation& g, Side side, i16 count);
void place_black_queen(Simulation& g);
void place_red_queen(Simulation& g);
i16 frac_sin(const Simulation& g, i16 angle);
i16 frac_cos(const Simulation& g, i16 angle);
void add_food(Simulation& g, i16 count, i16 sound = 0);

// Separate software clock samples supplied by the schedule.
void seed_sim(Simulation& g, u32 tick);
void seed_runtime(Simulation& g, u32 sim_tick, u32 runtime_tick);

}  // namespace simant
