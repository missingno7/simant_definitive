#pragma once

#include "simant/digging.hpp"
#include "simant/presentation.hpp"

namespace simant {

// Startup defaults are applied by Game's constructor. Supply the decoded
// sine words before generating any world with automatic food.
void init_sim_vars(Game& g);
void new_game(Game& g, i16 type);
void rand_yard(Game& g);
// Patch coordinates select the terrain. The caller owns the yard phase,
// elapsed game time, transfer flag and player nest-started flag.
void rand_world(Game& g, u16 seed, i16 black_size, i16 red_size, i16 patch_x, i16 patch_y);

void init_sim_yard(Game& g);
void clear_arrays(Game& g);
void clear_history(Game& g, i16 new_game);
void init_controls(Game& g);
void init_yellow_ant(Game& g);
void make_queen(Game& g, Side side, i16 x, i16 y, i16 dir);
void add_black_ants(Game& g, i16 count);
void add_red_ants(Game& g, i16 count);
void generate_tutorial(Game& g, ActionInput& action);
i16 grab_map(const Game& g, i16 x, i16 y);
void place_black_queen(Game& g);
void place_red_queen(Game& g);
i16 frac_sin(const Game& g, i16 angle);
i16 frac_cos(const Game& g, i16 angle);
void add_food(Game& g, i16 count, i16 sound = 0);

}  // namespace simant
