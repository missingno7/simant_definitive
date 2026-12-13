#pragma once

#include "simant/digging.hpp"
#include "simant/step.hpp"

namespace simant {

void do_water(Simulation& g);
void place_drop(Simulation& g, i16 i);
void init_water(Simulation& g);
void add_water(Simulation& g, i16 y);
void drop_water(Simulation& g, i16 y);
void pickup_surface_food(Simulation& g, i16 x, i16 y);
i16 drop_surface_food(Simulation& g, i16 x, i16 y);
void food_fall(Simulation& g, i16 a, i16 b);
void pickup_nest_food(Simulation& g, Colony& colony, i16 x, i16 y);
void place_egg(Simulation& g, Side side, i16 x, i16 y, i16 life);
i16 get_dir(i16 x1, i16 y1, i16 x2, i16 y2);
i32 get_dis(i16 x1, i16 y1, i16 x2, i16 y2);
i16 in_nest_bounds(i16 x, i16 y);
i16 get_exit_dir(Simulation& g, const Nest& nest, i16 x, i16 y, i16 dir);
i16 get_enter_dir(Simulation& g, const Nest& nest, i16 x, i16 y, i16 dir);

void full_count(Simulation& g, StepInput input);
void count_update(Simulation& g, StepInput input);

}  // namespace simant
