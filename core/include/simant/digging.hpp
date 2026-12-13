#pragma once

#include "simant/simulation.hpp"

namespace simant {

enum class Side { black, red };

i16 can_be_house_hole(i16 value);
void hole_border(Simulation& g, i16 x, i16 y);
i16 smoothing_solid(i16 value);
void smooth_edges(Simulation& g, Nest& nest, i16 x, i16 y);
void fix_exit_map(Simulation& g, Nest& nest, i16 x, i16 y);
void make_new_hole(Simulation& g, Side side, i16 x);
void dig_tile(Simulation& g, Side side, i16 x, i16 y);
i16 dig_tile_them(Simulation& g, Side side, i16 x, i16 y);
void dig_my_tile(Simulation& g, i16 plane, i16 x, i16 y);
void dig_out_nest(Simulation& g, Side side, i16 count);

i16 dig_my_new_hole(Simulation& g, i16 x, i16 y);
void create_new_hole(Simulation& g, i16 x, i16 y);
void flood_black_nest(Simulation& g);

}  // namespace simant
