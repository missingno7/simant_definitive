#pragma once

#include "simant/step.hpp"

namespace simant::experiment {

void enter(Simulation&);
void leave(Simulation&, i16 plane);
void set_subtype(Simulation&, i16 tool, i16 subtype);
void set_tool(Simulation&, i16 tool);
struct Inspection {
    i16 life; // -1 for an empty tile
    std::optional<i16> activity; // ModeStr index, unavailable on the Yard plane
};
Inspection inspect(const Simulation&, i16 x, i16 y, i16 plane);
void process(Simulation& g, i16 plane, i16 x, i16 y, std::span<const Point> held, bool reverse, StepInput input);
void do_tool(Simulation& g, i16 plane, i16 x, i16 y, bool reverse, StepInput input);
void wall(Simulation& g, i16 x, i16 y, i16 tx, i16 ty, bool remove);
void dig(Simulation& g, i16 plane, i16 x, i16 y, i16 tx, i16 ty, bool reverse, StepTime time);
void add_ant(Simulation& g, i16 plane, i16 x, i16 y);
void add_food(Simulation& g, i16 plane, i16 x, i16 y, bool remove);
void scent(Simulation& g, i16 plane, i16 x, i16 y, bool decrease);
void kill(Simulation& g, i16 plane, i16 x, i16 y);
i16 change_food(Simulation& g, i16 plane, i16 x, i16 y, bool remove);
void connect_all(Simulation& g, i16 x, i16 y);
void connect_wall(Simulation& g, i16 x, i16 y);
void clear_life(Simulation& game, Nest& nest, i16 x, i16 y);
void fill_dirt(Simulation& g, Nest& nest, i16 x, i16 y);
void smooth_many(Simulation& g, i16 x, i16 y);
void smooth_cell(Simulation& g, i16 x, i16 y);
i16 get_sm(Simulation& g, i16 x, i16 y);
void set_sm(Simulation& g, i16 x, i16 y, i16 value);

}  // namespace simant::experiment
