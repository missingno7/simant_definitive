#pragma once

#include "simant/game.hpp"

namespace simant {

void select_terrain(Game&, i16 id);
void fill_map(Game&, i16, i16, i16, i16, i16);
void fill_map_legs(Game&, i16, i16, i16, i16, i16);
void tile_frame1(Game&, i16, i16, i16, i16);
void tile_frame2(Game&, i16, i16, i16, i16);
void make_knob(Game&, i16, i16);
void make_penny(Game&, i16, i16);
void make_clip(Game&, i16, i16);
void make_plug_v(Game&, i16, i16);
void make_plug_h(Game&, i16, i16);
void make_outlet_v(Game&, i16, i16);
void make_outlet_h(Game&, i16, i16);
void make_sink(Game&);
void make_kitchen_wall(Game&);
void make_lint(Game&, i16, i16, i16, i16);
void carpet_floor_r(Game&);
void carpet_floor_l(Game&);
void floor_tiles(Game&);
void add_rock3(Game&, i16, i16, i16);
void add_rock5(Game&, i16, i16, i16);
void add_rocks(Game&);
void make_house_patch(Game& g, i16 n);
void make_yard_patch(Game& g);
void make_map(Game& g, i16 x, i16 y);

}  // namespace simant
