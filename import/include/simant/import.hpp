#pragma once

#include "simant/engine.hpp"

namespace simant {
std::variant<Engine, LoadError> import_dos(std::span<const std::byte>, const SineTable&);
}  // namespace simant
