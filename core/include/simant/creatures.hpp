#pragma once

#include "simant/step.hpp"

namespace simant {

void init_ant_lions(Simulation& g, i16 count);
void add_rand_ant_lion(Simulation& g);
void add_ant_lion(Simulation& g, i16 x, i16 y);
void init_pillar(Simulation& g);
void init_sow(Simulation& g);

void do_sow(Simulation& g);
void do_ant_lions(Simulation& g, i16 interrupted = -1);
void set_ant_lion(Simulation& g, i16 index);
i16 find_in_lion_list(const Simulation& g, i16 x, i16 y);
void kill_ant_lion(Simulation& g, i16 index);
void do_pillar(Simulation& g);
void store_pillar_map(Simulation& g, i16 x, i16 y);
void replace_pillar_map(Simulation& g, i16 x, i16 y);
void make_a_pill(Simulation& g);
void place_pill_tile(Simulation& g, i16 x, i16 y, i16 value);
i16 pill_get_life(const Simulation& g, i16 x, i16 y);
i16 is_pill_dead(const Simulation& g);
void make_pill_food(Simulation& g);
void pill_food_tile(Simulation& g, i16 x, i16 y);

}  // namespace simant
