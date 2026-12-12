#pragma once

#include "simant/session.hpp"
#include "simant/presentation.hpp"

namespace simant {

void cheat_command(Game& g, const Command& command, ActionInput& action,
                   const YardViewInput* payoff = nullptr);

}  // namespace simant
