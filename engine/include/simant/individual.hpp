#pragma once

#include <cstdint>
#include <optional>

namespace simant {

enum class Side { black, red };

// Values 6..9 are reserved in native saves. Only individual actors have a species.
enum class Species { ant, spider, cat, dog, human, bird, antlion = 10, sowbug, caterpillar };
enum class Caste { none, brood, worker, soldier, male, new_queen, queen, replete, fight, unknown };
enum class Load { none, egg, food, dirt, pebble };
enum class Activity { random, nesting, foraging, returning_food, digging_in, digging_out,
                      recruited, attacking, egg, queen, fighting, alarm, defending, resting,
                      preparing_flight, leaving, flying, drowning, unnamed, red_initiator,
                      idle, walking, interacting, digging, requesting_food, pursuing, feeding,
                      dying, waiting, emerging, retracting, sitting, fleeing, mowing, dormant };

// Zero denotes no subject. IDs are local to one game timeline.
enum class IndividualId : std::uint64_t {};
enum class Plane { yard, surface, black_nest, red_nest };
enum class Heading { north, north_east, east, south_east, south, south_west, west, north_west };
enum class Form { body, player, carried, fight, tile };
struct Location {
    Plane plane{};
    int x{}, y{};
    friend bool operator==(Location, Location) = default;
};

struct Individual {
    IndividualId id{};
    Species kind{};
    std::optional<Side> colony;
    Caste caste{};
    Location cell;
    std::optional<Heading> direction;
    Load load{};
    std::optional<Activity> activity;
    Form form{};
    IndividualId carrier{};
    bool controlled{};
    // 1..2 egg, 3..5 larva, 6..7 pupa when the phase is known.
    std::optional<int> brood_phase{};
    friend bool operator==(const Individual&, const Individual&) = default;
};

enum class Change {
    created, removed, moved, relocated, changed_plane, changed_form, turned, changed_activity,
    took_control, released_control, regenerated
};
enum class Cause {
    none, generation, load, placement, birth, development, death, combat, predation, starvation,
    drowning, flight, aggregation, capacity, overwrite, custody, exchange, replacement, conversion,
    edit, departure, impact, arrival, stale_record
};
struct Transition {
    std::uint32_t step;
    Change change;
    Cause cause;
    IndividualId subject;
    Location from, to;
    std::optional<Heading> direction;
    std::optional<Activity> activity;
    Form form;
    IndividualId carrier;
    Species kind;
    std::optional<Side> colony;
    Caste caste;
    Load load;
    std::optional<int> brood_phase{};
    friend bool operator==(const Transition&, const Transition&) = default;
};

}  // namespace simant
