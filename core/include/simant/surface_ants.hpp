#pragma once

#include "simant/game.hpp"

namespace simant {

i16 is_surface_food(const Game& g, i16 tile);
i16 is_surface_hole(const Game& g, i16 x, i16 y);

}  // namespace simant
