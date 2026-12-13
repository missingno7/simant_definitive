#pragma once

#include "simant/individual.hpp"
#include "simant/num.hpp"

namespace simant {

enum class LessonGoal;
struct LessonInput {
    LessonGoal action{};
    i16 navigation{};
};

struct Event {
    enum class Kind {
        prompt, attack, alarm, meal, death, predator, player_notice, picture,
        birth_song, birth_frame, birth, fight, lesson, advice, human_message,
        rest, egg, queen, laser, inspect, dig_refused, patch_lost, transfer, payoff, result
    };
    Kind kind;
    IndividualId subject{};
    Location place{};
    // Card and message IDs identify content. Death and predator use the cause,
    // alarm its setting, birth its stage, and speech the speaker's current cell.
    i16 number{}, detail{}, mode{};
    i32 step{};
    friend bool operator==(const Event&, const Event&) = default;
};

struct Decision {
    enum class Kind { relocation, payoff, result };
    Kind kind;
    std::uint64_t id;
    IndividualId subject;
    Location place;
    i16 cause;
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
