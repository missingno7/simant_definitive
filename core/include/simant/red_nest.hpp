#pragma once

#include "simant/presentation.hpp"

namespace simant {

void do_ant_sim_r(Game& g, ActionInput& action);
void do_nest_ant_r(Game& g, i16 x, i16 y, i16 attr, ActionInput& action);
void raid_in_r(Game& g, i16 x, i16 y, i16 dir_hint);
void stay_in_r(Game& g, i16 x, i16 y, i16 dir_hint);
void raid_out_r(Game& g, i16 x, i16 y, i16 attr);
void do_rest_r(Game& g, i16 x, i16 y, i16 attacker, ActionInput& action);
void do_drown_r(Game& g, i16 x, i16 y, i16 attr);
void do_rand_r(Game& g, i16 x, i16 y, i16 attr, i16 mode_arg, ActionInput& action);
void do_nest_fight_r(Game& g, i16 x, i16 y);
i16 check_nest_fight_r(Game& g, i16 x, i16 y, i16 attacker, ActionInput& action);
i16 drop_food_r(Game& g, i16 x, i16 y);
void sim_egg_r(Game& g, i16 x, i16 y);
void sim_queen_r(Game& g, i16 x, i16 y, i16 caste, i16 attr);
i16 queen_move_r(Game& g, i16 x, i16 y, i16 dir_hint);
void make_new_tail_r(Game& g, i16 index);
void kill_tail_r(Game& g, i16 index);
i16 lost_head_r(const Game& g, i16 x, i16 y, i16 attr);
i16 lost_tail_r(const Game& g, i16 x, i16 y, i16 attr);
i16 try_move_dir_r(Game& g, i16 x, i16 y, i16 dir);
void do_nesting_r(Game& g, i16 x, i16 y, i16 attr, i16 caste);
void try_eat_food_r(Game& g, i16 y, i16 x);
void eat_food_r(Game& g, i16 x, i16 y);
void steal_food_r(Game& g, i16 x, i16 y);
void dec_eat_r(Game& g);
void do_food_in_r(Game& g, i16 x, i16 y, i16 attr, ActionInput& action);
void do_dig_in_r(Game& g, i16 x, i16 y, i16 attr, i16 caste, ActionInput& action);
void do_dig_out_r(Game& g, i16 x, i16 y, i16 attr, ActionInput& action);
i16 get_out_r(Game& g, i16 x);

}  // namespace simant
