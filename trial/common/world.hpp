#pragma once

#include "scenario.hpp"
#include <algorithm>

namespace trial {

// Physical pixels. (left, top) is the buffer origin relative to the plane origin.
// One cell measures zoom by zoom pixels. The exterior is letterboxed.
struct View {
    simant::Plane plane;
    int left, top, width, height, zoom;
};
struct Pixel { int x, y; };
struct Hit {
    std::optional<simant::Location> cell;
    std::optional<simant::IndividualId> individual;
};

inline int zoom_by(int zoom, int steps) { return std::clamp(zoom + steps*16, 16, 128); }
View centered(simant::Location, int width, int height, int zoom);
View camera(const Session&, int width, int height, int scale_percent);
Pixel project(View, simant::Location); // cell centre
void render(const Session&, View, double fraction, std::span<std::uint8_t> rgba);
Hit pick(const Session&, View, double fraction, Pixel);

} // namespace trial
