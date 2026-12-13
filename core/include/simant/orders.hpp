#pragma once

#include "simant/step.hpp"

namespace simant {

// The contextual goal before processEdit mutates the selected ant.
struct TileAction {
    i16 command, life{-1}, target{-1};
};
TileAction tile_action(const Simulation&, i16 plane, i16 x, i16 y);

// A true result requests centering on the player. A contextual action
// resolves pickup/drop, dig, attack or feeding against the current cell.
bool order_player(Simulation&, i16 plane, i16 x, i16 y, bool action, StepInput = {});
bool stop_player(Simulation&);
void set_health_warning(Simulation&, bool colony, i16 percent);
void process_spider(Simulation&, i16 x, i16 y, i16 mode);
void toggle_spider(Simulation&, bool hunt);
void order_recruit(Simulation&, i16 count);
void order_release(Simulation&, i16 all);
void queen_drop_or_lift(Simulation&, StepInput);
void queen_become_worker(Simulation&, StepInput);

}  // namespace simant
