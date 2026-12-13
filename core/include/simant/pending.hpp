#pragma once

#include "simant/events.hpp"
#include "simant/num.hpp"

namespace simant {

struct LessonInput {
    LessonGoal action{};
    i16 navigation{};
};

// Only the operands that survive a wait in the middle of an admitted step.
struct Pending {
    Decision decision;
    enum class Resume {
        yard, water, lion, spider, surface, black, red, health, movement, complete
    } resume = Resume::complete;
    LessonInput lesson{};
    i16 slot{}, role{}; // interrupted dispatch, before a handler changes its mode
    i16 x{}, y{};       // spider feeding tile or next footprint cell
    struct Footprint {
        i16 left{}, top{}, right{}, bottom{};
        bool inside{}, scan{};
    } foot{};
};

}  // namespace simant
