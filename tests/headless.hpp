#pragma once

#include <filesystem>
#include <functional>
#include "simant/session.hpp"

namespace headless {
using Boundary = std::pair<std::uint32_t, std::uint32_t>;
using Input = std::pair<Boundary, simant::Command>;
using Check = std::function<void(const simant::Game&, std::uint32_t)>;

// The harness translates recordings and compares results. The driver receives
// only initial seeds, timed commands and a resource directory.
void play(const std::filesystem::path&, simant::SessionSeeds, simant::i16 mode,
          std::span<const Input>, std::uint32_t steps, bool observe,
          const Check& after_step, const Check& after_pass);
}  // namespace headless
