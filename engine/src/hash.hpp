#pragma once

#include "simant/simulation.hpp"

namespace simant::detail {
std::uint64_t continuation_hash(const Simulation&, std::uint64_t remainder = 0);
}  // namespace simant::detail
