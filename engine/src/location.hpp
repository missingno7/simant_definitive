#pragma once

#include "simant/individual.hpp"

namespace simant {
inline int plane_width(Plane plane) {
    if (plane == Plane::surface) return 128;
    if (plane == Plane::black_nest || plane == Plane::red_nest) return 64;
    return 0;
}

inline bool local(Location at) {
    return at.x >= 0 && at.x < plane_width(at.plane) && at.y >= 0 && at.y < 64;
}
}  // namespace simant
