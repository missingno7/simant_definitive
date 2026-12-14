#pragma once

#include "simant/engine.hpp"
#include "simant/simulation.hpp"

namespace simant {
// Private construction boundary shared by native loading and format conversion.
struct SaveAccess {
    static std::optional<LoadError> validate_world(const Simulation&);
    static std::variant<Engine, LoadError> finish(std::unique_ptr<Simulation>, std::uint64_t credit = 0);
};
}  // namespace simant
