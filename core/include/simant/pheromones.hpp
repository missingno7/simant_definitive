#pragma once

#include "simant/game.hpp"

namespace simant {

void fill_holes(const Game& g, Colony& colony);
void decay_home_scent(Colony& colony);
void decay_black_trail(Game& g);
void decay_red_trail(Game& g);
void smooth_alarm(Game& g);
void alarm_here(Game& g, i16 x, i16 y, i16 level);
void alarm_here2(Game& g, i16 x, i16 y, i16 level);
enum class Scent { alarm, black_home, black_trail, red_home, red_trail };
u8 scent_at(Game& g, Scent field, i16 x, i16 y);
void jam_scent(Game& g, Scent field, i16 x, i16 y, i16 scent);
void dec_trail(Game& g, i16 x, i16 y, i16 red);
i16 get_smell_t(const Game& g, i16 x, i16 y, i16 dir, i16 red);

}  // namespace simant
