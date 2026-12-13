#pragma once

#include "simant/step.hpp"

namespace simant {

namespace option {
inline constexpr i16 autotrack = 0, music = 1, sound_effects = 2, events = 3, messages = 4, silly = 5;
}

void toggle_option(Simulation& g, i16 option);
void set_speed(Simulation&, i16 speed);
void set_automatic(Simulation&, AllocationKind, i16 value);
void set_preset(Simulation&, AllocationKind, i16 value);
void set_weights(Simulation&, AllocationKind, Array<u16, 3> shares);

// Returns true for presentation-only specials, including a mystery riddle.
bool special_command(Simulation&, Cheat, i16 side, StepInput);

}  // namespace simant
