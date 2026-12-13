#pragma once

#include "simant/digging.hpp"

namespace simant::scene {

enum class MapSource { ground, life, black_home, black_trail, red_home, red_trail, alarm };

// Independent of the selected art bank and renderer. Facing uses clockwise
// compass headings from north for ants and spiders. Phase is local to the
// species. Activity uses the MagnifyMenu mode when available.
enum class Species { ant, spider, cat, dog, human, bird, mower, foot, sale_sign, swarm, antlion, sowbug, caterpillar };
enum class Caste { none, brood, worker, soldier, male, new_queen, queen, replete, fight, unknown };
enum class Load { none, egg, food, dirt, pebble };
enum class Activity { random, nesting, foraging, returning_food, digging_in, digging_out,
                      recruited, attacking, egg, queen, fighting, alarm, defending, resting,
                      preparing_flight, leaving, flying, drowning, unnamed, red_initiator };
enum class Segment { whole, head, body, tail };
struct Actor {
    Species species;
    i16 facing{-1}, phase{};
    std::optional<Side> colony{};
    Caste caste{Caste::none};
    Load load{Load::none};
    std::optional<Activity> activity{};
    bool player{}, tail{};
    i16 state{}; // species-specific behaviour, e.g. spider mode
    Segment segment{Segment::whole};
};
Actor ant(const Simulation&, i16 life, std::optional<i16> mode);

// Underlying cell before scent or actor art is selected. Features use
// simulation predicates, including the house-specific hole and food tests.
struct Ground {
    bool house, entrance, food, pebble, dirt, grass, water, wall;
    MapSource overlay{MapSource::ground};
    u8 intensity{};
};
Ground ground_at(const Simulation&, i16 plane, i16 x, i16 y);
std::optional<Actor> creature_at(const Simulation&, i16 plane, i16 x, i16 y);

}  // namespace simant::scene
