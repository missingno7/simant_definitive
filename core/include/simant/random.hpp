#pragma once

#include "simant/game.hpp"

namespace simant {

// Separate software clock samples supplied by the schedule.
void seed_sim(Game& g, u32 tick);
void seed_runtime(Game& g, u32 sim_tick, u32 runtime_tick);

}  // namespace simant
