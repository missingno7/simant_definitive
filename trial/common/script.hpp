#pragma once

#include "scenario.hpp"
#include "strings.hpp"

namespace trial {
struct Display {
    int width, height, scale; // physical pixels and percent
    bool operator==(const Display&) const = default;
};
inline constexpr Display shots[]{{1280,720,100}, {1920,1080,100}, {1920,1080,150}, {3840,2160,200}};

enum class Region { window, worker, statistics_toggle, black_food, attack, inspector_edge };
enum class Pointer { move, press, release };
struct Mouse {
    Pointer event;
    Region region;
    double x = .5, y = .5; // fractions of current region
};
enum class Key { tab, shift_tab, enter, space };
struct RunTo { std::uint32_t step; };
using Action = std::variant<RunTo, Mouse, Key>;
struct Script {
    Display display;
    Strings strings;
    std::vector<Action> actions;
};
Script script(Moment, Display);
inline constexpr double shot_fraction = .5;

} // namespace trial
