#pragma once

#include "simant/game.hpp"

namespace simant {

void build_surface_list(Game& g);
void count_ants(Game& g);
void clear_nest_list(Nest& nest);
void add_nest_ant(Nest& nest, i16 x, i16 y, i16 type, i16 mode, i16 status);

}  // namespace simant
