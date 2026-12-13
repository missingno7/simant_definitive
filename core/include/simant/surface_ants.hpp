#pragma once

#include "simant/yard.hpp"

namespace simant {

// All encounters in a step consume the same ordered action inputs.
void do_ant_sim(Simulation& g, YardInput& yard, const EndGameInput* end = nullptr);
void do_smells(Simulation& g, StepInput action);
void clear_mode_pop(Simulation& g);
void tally_mode_pop(Simulation& g);
void feed_ants(Simulation& g);
void do_ant_sim_a(Simulation& g, StepInput action);
void sim_egg_a(Simulation& g, i16 index);
void sim_queen_a(Simulation& g, i16 index);
i16 lost_head_a(const Simulation& g, i16 x, i16 y, i16 life);
void do_rest_ant(Simulation& g, i16 index);
void do_repo_loit(Simulation& g, i16 index, StepInput action);
void do_repo_exit(Simulation& g, i16 index, StepInput action);
void do_repo_fly(Simulation& g, i16 index);
void do_defend_nest(Simulation& g, i16 index, StepInput action);
void do_rand_ant_a(Simulation& g, i16 index, StepInput action);
void do_rand_ant_aa(Simulation& g, i16 index, StepInput action);
void do_dig_out_ant_a(Simulation& g, i16 index);
void do_to_nest_ant(Simulation& g, i16 index, StepInput action);
void do_to_alarm(Simulation& g, i16 index, StepInput action);
void do_return_food_ant(Simulation& g, i16 index);
void do_forage_ant(Simulation& g, i16 index, StepInput action);
void do_recruit_ant(Simulation& g, i16 index, StepInput action);
void go_in_nest(Simulation& g, i16 x, i16 y, i16 index);
void start_fight_a(Simulation& g, i16 ant, i16 x, i16 y, i16 nx, i16 ny);
i16 get_winner(Simulation& g, i16 a, i16 b);
i16 choose_winner(Simulation& g, i16 a, i16 b, bool* first);
void do_fight_a(Simulation& g, i16 index);
void dead_ant_here(Simulation& g, i16 x, i16 y, i16 type);
i16 rand_turn(Simulation& g, i16 dir);
void do_attack_ant(Simulation& g, i16 index, StepInput action);

i16 is_surface_hole(const Simulation& g, i16 x, i16 y);
i16 is_surface_food(const Simulation& g, i16 tile);

}  // namespace simant
