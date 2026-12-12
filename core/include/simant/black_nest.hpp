#pragma once

#include "simant/presentation.hpp"

namespace simant {

void do_ant_sim_b(Game& g, ActionInput& action);
void do_nest_ant_b(Game& g, i16 x, i16 y, i16 attr, ActionInput& action);
void raid_in_b(Game& g, i16 x, i16 y, i16 dir_hint, ActionInput& action);
void raid_out_b(Game& g, i16 x, i16 y, i16 attr, ActionInput& action);
void do_rest_b(Game& g, i16 x, i16 y, i16 attacker, ActionInput& action);
void do_drown_b(Game& g, i16 x, i16 y, i16 attr);
void do_rand_b(Game& g, i16 x, i16 y, i16 attr, i16 caste, ActionInput& action);
void do_recruit_n(Game& g, i16 x, i16 y, i16 attr, ActionInput& action);
void do_nest_fight_b(Game& g, i16 x, i16 y);
i16 check_nest_fight_b(Game& g, i16 x, i16 y, i16 attacker, ActionInput& action);
i16 drop_food_b(Game& g, i16 x, i16 y);
void sim_egg_b(Game& g, i16 x, i16 y);
void sim_queen_b(Game& g, i16 x, i16 y, i16 caste, i16 attr, ActionInput& action);
i16 get_best_dir(const Game& g, i16 plane, i16 x, i16 y, i16 a, i16 b);
i16 queen_move_b(Game& g, i16 x, i16 y, i16 dir_hint, ActionInput& action);
void make_new_tail_b(Game& g, i16 index);
void kill_tail_b(Game& g, i16 index);
i16 lost_head_b(const Game& g, i16 x, i16 y, i16 attr);
i16 lost_tail_b(const Game& g, i16 x, i16 y, i16 attr);
i16 try_move_dir_b(Game& g, i16 x, i16 y, i16 dir, ActionInput& action);
void do_nesting_b(Game& g, i16 x, i16 y, i16 attr, i16 caste, ActionInput& action);
void try_eat_food_b(Game& g, i16 x, i16 y);
void eat_food_b(Game& g, i16 x, i16 y);
void steal_food_b(Game& g, i16 x, i16 y);
void dec_eat_b(Game& g);
void do_food_in_b(Game& g, i16 x, i16 y, i16 attr, ActionInput& action);
void do_dig_in_b(Game& g, i16 x, i16 y, i16 attr, i16 caste, ActionInput& action);
void do_dig_out_b(Game& g, i16 x, i16 y, i16 attr, ActionInput& action);
i16 leave_nest_b(Game& g, i16 x, i16 y);
i16 get_out_b(Game& g, i16 x, ActionInput& action);

}  // namespace simant
