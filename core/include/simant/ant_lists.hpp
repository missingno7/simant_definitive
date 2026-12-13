#pragma once

#include "simant/simulation.hpp"

namespace simant {

void build_surface_list(Simulation& g);
void count_ants(Simulation& g);
void clear_nest_list(Simulation& game, Nest& nest);
// The queen cheats can stamp a neighbouring table instead of nest.life.
void append_nest_slot(Simulation& game, Nest& nest, i16 x, i16 y, i16 type, i16 mode, i16 status, u8* spill);
void add_nest_ant(Simulation& game, Nest& nest, i16 x, i16 y, i16 type, i16 mode, i16 status);

void compact_surface_list(Simulation& g);
void compact_nest_list(Simulation& game, Nest& nest);
void remove_surface_ant(Simulation& g, i16 index);
i16 find_surface_ant(const Simulation& g, i16 x, i16 y);
i16 find_nest_ant(const Nest& nest, i16 x, i16 y, i16 type);
void drown_nest_list(Simulation& game, Nest& nest, i16 y);
i16 exit_hole(Simulation& g, i16 x, i16 y, i16 type, i16 mode, i16 status);
i16 exit_from_nest(Simulation& g, i16 x, i16 y, i16 type, i16 mode, i16 status, i16 origin);
void add_surface_ant(Simulation& g, i16 x, i16 y, i16 type, i16 mode, i16 status);
i16 get_from_surface_list(Simulation& g, i16 colony);

}  // namespace simant
