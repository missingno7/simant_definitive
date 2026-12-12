#pragma once

#include "simant/yard.hpp"

namespace simant {

// All encounters in a step consume the same ordered action inputs.
void do_ant_sim(Game& g, YardInput& yard, std::optional<EndGameInput> end = {});
void do_smells(Game& g, ActionInput& action);
void clear_mode_pop(Game& g);
void tally_mode_pop(Game& g);
void feed_ants(Game& g);
void do_ant_sim_a(Game& g, ActionInput& action);
void sim_egg_a(Game& g, i16 index);
void sim_queen_a(Game& g, i16 index);
i16 lost_head_a(const Game& g, i16 x, i16 y, i16 life);
void do_rest_ant(Game& g, i16 index);
void do_repo_loit(Game& g, i16 index, ActionInput& action);
void do_repo_exit(Game& g, i16 index, ActionInput& action);
void do_repo_fly(Game& g, i16 index);
void do_defend_nest(Game& g, i16 index, ActionInput& action);
void do_rand_ant_a(Game& g, i16 index, ActionInput& action);
void do_rand_ant_aa(Game& g, i16 index, ActionInput& action);
void do_dig_out_ant_a(Game& g, i16 index);
void do_to_nest_ant(Game& g, i16 index, ActionInput& action);
void do_to_alarm(Game& g, i16 index, ActionInput& action);
void do_return_food_ant(Game& g, i16 index);
void do_forage_ant(Game& g, i16 index, ActionInput& action);
void do_recruit_ant(Game& g, i16 index, ActionInput& action);
void go_in_nest(Game& g, i16 x, i16 y, i16 index);
void start_fight_a(Game& g, i16 ant, i16 x, i16 y, i16 nx, i16 ny);
i16 get_winner(Game& g, i16 a, i16 b);
void do_fight_a(Game& g, i16 index);
void dead_ant_here(Game& g, i16 x, i16 y, i16 type);
i16 rand_turn(Game& g, i16 dir);
void do_attack_ant(Game& g, i16 index, ActionInput& action);

i16 is_surface_hole(const Game& g, i16 x, i16 y);
i16 is_surface_food(const Game& g, i16 tile);

}  // namespace simant
