#pragma once
#include <simant/resources.hpp>

namespace simant::resources {
// Stable decoded representation shared with tools/resource_manifest.py.
// See canonical.cpp for the field order and framing of each kind.
Bytes canonical_bytes(const Value&);
Bytes canonical_bytes(const Config&);
std::uint64_t fnv1a64(View);

} // namespace simant::resources
