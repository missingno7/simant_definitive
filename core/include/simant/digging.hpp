#pragma once

#include "simant/game.hpp"

namespace simant {

enum class Side { black, red };

void make_new_hole(Game& g, Side side, i16 x);
void dig_tile(Game& g, Side side, i16 x, i16 y);
i16 dig_tile_them(Game& g, Side side, i16 x, i16 y);
void dig_my_tile(Game& g, i16 plane, i16 x, i16 y);
void dig_out_nest(Game& g, Side side, i16 count);

}  // namespace simant
