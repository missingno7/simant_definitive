#pragma once

#include "simant/game.hpp"

namespace simant {

i16 valid_surface(i16 x, i16 y);
i16 valid_nest(i16 x, i16 y);
i16 valid_location(i16 plane, i16 x, i16 y);
i16 get_map(const Game& g, i16 plane, i16 x, i16 y);
i16 get_life(const Game& g, i16 plane, i16 x, i16 y);
void set_map(Game& g, i16 plane, i16 x, i16 y, i16 value);
i16 is_yellow_ant(i16 value);
i16 is_clear_tile(const Game& g, i16 plane, i16 x, i16 y);
i16 is_clear_3x3(const Game& g, i16 plane, i16 x, i16 y);
i16 is_dirt(i16 value);
i16 is_this_grass(i16 category, i16 tile);
i16 is_diggable(const Game& g, i16 plane, i16 x, i16 y);
void set_life(Game& g, i16 plane, i16 x, i16 y, i16 value);
void set_queen_tail(Game& g, i16 plane, i16 x, i16 y, i16 dir, i16 value);
void set_player_life(Game& g, i16 plane, i16 x, i16 y, i16 type, i16 dir, i16 life);
void set_player_health(Game& g, i16 health);
void reset_yellow_vars(Game& g, i16 plane, i16 x, i16 y);
}  // namespace simant
