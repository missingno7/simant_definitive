#pragma once

#include "simant/engine.hpp"

namespace simant {
// Optional DOS converter. Link simant_import when calling this entry point.
std::variant<Engine, LoadError> import_dos(std::span<const std::byte>, const SineTable&);
}  // namespace simant
