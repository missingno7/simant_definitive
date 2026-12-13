#pragma once

#include "simant/simulation.hpp"

namespace simant {

void fill_holes(const Simulation& g, Colony& colony);
void decay_home_scent(Colony& colony);
void decay_black_trail(Simulation& g);
void decay_red_trail(Simulation& g);
void smooth_alarm(Simulation& g);
void alarm_here(Simulation& g, i16 x, i16 y, i16 level);
void alarm_here2(Simulation& g, i16 x, i16 y, i16 level);
enum class Scent { alarm, black_home, black_trail, red_home, red_trail };
u8 scent_at(Simulation& g, Scent field, i16 x, i16 y);
void jam_scent(Simulation& g, Scent field, i16 x, i16 y, i16 scent);
void dec_trail(Simulation& g, i16 x, i16 y, i16 red);
i16 get_smell_t(const Simulation& g, i16 x, i16 y, i16 dir, i16 red);

}  // namespace simant
