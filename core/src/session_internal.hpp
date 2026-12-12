#pragma once

#include "simant/session.hpp"

namespace simant {
// Unchecked simulation primitive. Used by command implementations, isolated
// function comparisons and replay adapters that already validated admission.
void apply_command(Game&, Command);
}  // namespace simant
