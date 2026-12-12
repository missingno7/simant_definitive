#pragma once

#include "simant/presentation.hpp"

namespace simant {

void do_ant_move_y(Game& g, ActionInput& input);
void do_ant_sim_y(Game& g, ActionInput& input);
void enter_nest(Game& g, EditInput& edit);
void exit_nest(Game& g, EditInput& edit);
i16 get_my_dis(const Game& g, i16 p1, i16 x1, i16 y1, i16 p2, i16 x2, i16 y2);
i16 get_my_best_dirs(const Game& g, i16 plane, i16 x, i16 y, i16 a, i16 b);
i16 get_my_rand_dirs(const Game& g, i16& rot, i16& dir, i16 plane, i16 x, i16 y, i16 a, i16 b);
i16 check_my_best_dirs(const Game& g, i16& steps, i16 plane, i16 x, i16 y, i16 a, i16 b);
i16 get_my_next_rand_dirs(Game& g, i16 plane, i16 x, i16 y, i16 a, i16 b);
i16 get_my_initial_rand_dir(Game& g, i16&, i16&, i16 plane, i16 x, i16 y, i16 a, i16 b);
i16 get_my_best_dir(Game& g, i16 plane, i16 x, i16 y, i16 a, i16 b);
i16 get_my_dir(Game& g, i16 p1, i16 x1, i16 y1, i16 p2, i16 x2, i16 y2);
void anim_yellow_fight(Game& g, i16 plane, i16 x, i16 y, i16 dir, i16 type, i16 kind,
                       ActionInput& input);
void anim_yellow_insane(Game& g, i16 plane, i16 x, i16 y, i16 dir, i16 type, ActionInput& input);
void yellow_fight(Game& g, i16 list, i16 index, ActionInput& input);

}  // namespace simant
