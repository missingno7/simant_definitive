#pragma once

#include "simant/step.hpp"

namespace simant {

void set_music(Simulation&, i16 enabled);
void set_automatic(Simulation&, AllocationKind, i16 value);
void set_preset(Simulation&, AllocationKind, i16 value);
void set_weights(Simulation&, AllocationKind, Array<u16, 3> shares);

// Returns true for presentation-only specials, including a mystery riddle.
bool special_command(Simulation&, SpecialAction, i16 side, StepInput);

}  // namespace simant
