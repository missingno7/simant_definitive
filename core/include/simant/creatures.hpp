#pragma once

#include "simant/game.hpp"

namespace simant {

void init_spider(Game& g);
void init_ant_lions(Game& g, i16 count);
void add_rand_ant_lion(Game& g);
void add_ant_lion(Game& g, i16 x, i16 y);
void init_pillar(Game& g);
void init_sow(Game& g);

}  // namespace simant
