#pragma once

#include "simant/presentation.hpp"
#include "simant/session.hpp"

namespace simant {

// SpecialXfer owns input until a populated black patch has been selected.
void begin_relocation(Game& g, YardViewInput& view);
void special_transfer(Game& g, ActionInput& action);
void select_relocation(Game& g, i16 x, i16 y, YardViewInput& view);
void place_queen_in_yard(Game& g, i16 x, i16 y, YardViewInput& view,
                         std::span<const Point> repeated = {});
void yard_command(Game& g, const Command& c, ActionInput& input);

}  // namespace simant
