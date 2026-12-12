#pragma once

#include "simant/digging.hpp"
#include "simant/presentation.hpp"

namespace simant {

void do_water(Game& g);
void place_drop(Game& g, i16 i);
void init_water(Game& g);
void add_water(Game& g, i16 y);
void drop_water(Game& g, i16 y);
void pickup_surface_food(Game& g, i16 x, i16 y);
i16 drop_surface_food(Game& g, i16 x, i16 y);
void food_fall(Game& g, i16 a, i16 b);
void pickup_nest_food(Game& g, Colony& colony, i16 x, i16 y);
void place_egg(Game& g, Side side, i16 x, i16 y, i16 life);
i16 get_dir(i16 x1, i16 y1, i16 x2, i16 y2);
i32 get_dis(i16 x1, i16 y1, i16 x2, i16 y2);
i16 in_nest_bounds(i16 x, i16 y);
i16 get_exit_dir(Game& g, const Nest& nest, i16 x, i16 y, i16 dir);
i16 get_enter_dir(Game& g, const Nest& nest, i16 x, i16 y, i16 dir);

void full_count(Game& g, ActionInput& input);
void count_update(Game& g, ActionInput& input);

void try_ant_theme(Game& g, EditInput& input);

}  // namespace simant
