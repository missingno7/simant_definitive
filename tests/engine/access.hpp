#pragma once

#include "simant/engine.hpp"
#include "simant/step.hpp"

namespace simant {
struct EngineTestAccess {
    static Simulation& state(Engine& engine) { return *engine.game_; }
};
}  // namespace simant
