#pragma once

#include "simant/presentation.hpp"

namespace simant {

void init_ant_lions(Game& g, i16 count);
void add_rand_ant_lion(Game& g);
void add_ant_lion(Game& g, i16 x, i16 y);
void init_pillar(Game& g);
void init_sow(Game& g);

void do_sow(Game& g);
void do_ant_lions(Game& g, ActionInput& input);
void set_ant_lion(Game& g, i16 index);
i16 find_in_lion_list(const Game& g, i16 x, i16 y);
void kill_ant_lion(Game& g, i16 index);
void do_pillar(Game& g);
void store_pillar_map(Game& g, i16 x, i16 y);
void replace_pillar_map(Game& g, i16 x, i16 y);
void make_a_pill(Game& g);
void place_pill_tile(Game& g, i16 x, i16 y, i16 value);
i16 pill_get_life(const Game& g, i16 x, i16 y);
i16 is_pill_dead(const Game& g);
void make_pill_food(Game& g);
void pill_food_tile(Game& g, i16 x, i16 y);

}  // namespace simant
