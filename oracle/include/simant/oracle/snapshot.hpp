#pragma once

#include <cstdint>
#include <string>

namespace simant {
struct Game;

namespace oracle {
// Complete simant-snapshot-v1 observation at the DoAntSim return boundary.
std::string snapshot(const Game& game, std::uint32_t step);
}  // namespace oracle
}  // namespace simant
