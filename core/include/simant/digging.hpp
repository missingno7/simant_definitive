#pragma once

#include "simant/game.hpp"

namespace simant {

enum class Side { black, red };

i16 can_be_house_hole(i16 value);
void hole_border(Game& g, i16 x, i16 y);
i16 smoothing_solid(i16 value);
void smooth_edges(Game& g, Nest& nest, i16 x, i16 y);
void fix_exit_map(const Game& g, Nest& nest, i16 x, i16 y);
void make_new_hole(Game& g, Side side, i16 x);
void dig_tile(Game& g, Side side, i16 x, i16 y);
i16 dig_tile_them(Game& g, Side side, i16 x, i16 y);
void dig_my_tile(Game& g, i16 plane, i16 x, i16 y);
void dig_out_nest(Game& g, Side side, i16 count);

i16 dig_my_new_hole(Game& g, i16 x, i16 y);
void create_new_hole(Game& g, i16 x, i16 y);
void flood_black_nest(Game& g);

}  // namespace simant
