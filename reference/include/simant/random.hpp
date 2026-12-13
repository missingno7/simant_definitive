#pragma once

#include "simant/game.hpp"

namespace simant {

// The platform sample at 046C:0000 is independent of the software clock and LCG.
u32 get_runtime_seed(u32 sample);
void set_runtime_seed();

// Separate software clock samples supplied by the schedule.
void seed_sim(Game& g, u32 tick);
void seed_runtime(Game& g, u32 sim_tick, u32 runtime_tick);

// Alternatively read the samples through the TickCount hook when reached.
void seed_sim(Game& g);
void seed_runtime(Game& g);

}  // namespace simant
