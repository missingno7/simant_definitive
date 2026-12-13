#pragma once

#include "simant/game.hpp"
#include "simant/world_generation.hpp"

namespace simant {

// Alternatively read the samples through the TickCount hook when reached.
void seed_sim(Game& g);
void seed_runtime(Game& g);

}  // namespace simant
