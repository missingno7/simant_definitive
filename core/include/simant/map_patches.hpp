#pragma once

#include "simant/simulation.hpp"

namespace simant {

void select_terrain(Simulation&, i16 id);
void fill_map(Simulation&, i16, i16, i16, i16, i16);
void fill_map_legs(Simulation&, i16, i16, i16, i16, i16);
void tile_frame1(Simulation&, i16, i16, i16, i16);
void tile_frame2(Simulation&, i16, i16, i16, i16);
void make_knob(Simulation&, i16, i16);
void make_penny(Simulation&, i16, i16);
void make_clip(Simulation&, i16, i16);
void make_plug_v(Simulation&, i16, i16);
void make_plug_h(Simulation&, i16, i16);
void make_outlet_v(Simulation&, i16, i16);
void make_outlet_h(Simulation&, i16, i16);
void make_sink(Simulation&);
void make_kitchen_wall(Simulation&);
void make_lint(Simulation&, i16, i16, i16, i16);
void carpet_floor_r(Simulation&);
void carpet_floor_l(Simulation&);
void floor_tiles(Simulation&);
void add_rock3(Simulation&, i16, i16, i16);
void add_rock5(Simulation&, i16, i16, i16);
void add_rocks(Simulation&);
void make_house_patch(Simulation& g, i16 n);
void make_yard_patch(Simulation& g);
void make_map(Simulation& g, i16 x, i16 y);

}  // namespace simant
