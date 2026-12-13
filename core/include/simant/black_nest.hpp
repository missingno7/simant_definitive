#pragma once

#include "simant/step.hpp"

namespace simant {

void do_ant_sim_b(Simulation& g, const Pending* resume = nullptr);
void do_nest_ant_b(Simulation& g, i16 x, i16 y, i16 attr);
void raid_in_b(Simulation& g, i16 x, i16 y, i16 dir_hint);
void raid_out_b(Simulation& g, i16 x, i16 y, i16 attr);
void do_rest_b(Simulation& g, i16 x, i16 y, i16 attacker);
void do_drown_b(Simulation& g, i16 x, i16 y, i16 attr);
void do_rand_b(Simulation& g, i16 x, i16 y, i16 attr, i16 caste);
void do_recruit_n(Simulation& g, i16 x, i16 y, i16 attr);
void do_nest_fight_b(Simulation& g, i16 x, i16 y);
i16 check_nest_fight_b(Simulation& g, i16 x, i16 y, i16 attacker);
i16 drop_food_b(Simulation& g, i16 x, i16 y);
void sim_egg_b(Simulation& g, i16 x, i16 y);
void sim_queen_b(Simulation& g, i16 x, i16 y, i16 caste, i16 attr);
i16 get_best_dir(const Simulation& g, i16 plane, i16 x, i16 y, i16 a, i16 b);
i16 queen_move_b(Simulation& g, i16 x, i16 y, i16 dir_hint);
void make_new_tail_b(Simulation& g, i16 index);
void kill_tail_b(Simulation& g, i16 index);
i16 lost_head_b(const Simulation& g, i16 x, i16 y, i16 attr);
i16 lost_tail_b(const Simulation& g, i16 x, i16 y, i16 attr);
i16 try_move_dir_b(Simulation& g, i16 x, i16 y, i16 dir);
void do_nesting_b(Simulation& g, i16 x, i16 y, i16 attr, i16 caste);
void try_eat_food_b(Simulation& g, i16 x, i16 y);
void eat_food_b(Simulation& g, i16 x, i16 y);
void steal_food_b(Simulation& g, i16 x, i16 y);
void dec_eat_b(Simulation& g);
void do_food_in_b(Simulation& g, i16 x, i16 y, i16 attr);
void do_dig_in_b(Simulation& g, i16 x, i16 y, i16 attr, i16 caste);
void do_dig_out_b(Simulation& g, i16 x, i16 y, i16 attr);
i16 leave_nest_b(Simulation& g, i16 x, i16 y);
i16 get_out_b(Simulation& g, i16 x);

}  // namespace simant
