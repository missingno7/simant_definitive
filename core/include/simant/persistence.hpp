#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace simant {

struct Game;
using SaveBytes = std::vector<std::uint8_t>;

// DOS SaveGame stream. The session command also clears the dirty flag.
SaveBytes save(const Game& g);

// As for startup, supply decoded resources and Edit geometry first. LoadGame
// consumes the recipient's RNGs and can leave partial state on a short read.
void load(Game& g, std::span<const std::uint8_t> bytes);

}  // namespace simant
