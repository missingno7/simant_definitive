#pragma once

#include "simant/session.hpp"
#include "simant/world_generation.hpp"

namespace simant {

namespace option {
inline constexpr i16 autotrack = 0, music = 1, sound_effects = 2, events = 3, messages = 4, silly = 5;
}

void toggle_option(Game& g, i16 option);
void control_event(Game& g, const Command& command, Window window);

}  // namespace simant
