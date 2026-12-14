#pragma once

#include "simant/controls.hpp"
#include "simant/lessons.hpp"
#include "simant/world.hpp"

namespace simant {

struct Score {
    // Percentages in CalcScore order. Mean black health, black food share,
    // brood survival, black share of losses, black share of new colonies,
    // black starts / (starts + kills), yard occupancy and house occupancy.
    Array<i16, 8> components;
    i32 total;
    i16 rating;
};
Score score_dialog(const Simulation&);

i16 live_followers(const Simulation&);

struct ColonyStatus {
    Side side;
    i16 adults, workers, soldiers, males, young_queens, queens;
    i16 food, health, stored_queens, flight_remaining;
    // The census counts all brood together. The age breakdown is live.
    i16 census_brood, eggs{}, larvae{}, pupae{};
    std::optional<i16> warning{}; // Feedback warns below this for the black colony only
};
ColonyStatus colony_status(const Simulation&, Side);

struct AllocationDetails {
    Array<i16, 3> counts; // last black census, in share order
    Array<Array<u16, 3>, 3> presets; // values the three preset commands will select
};
AllocationDetails allocation_details(const Simulation&, AllocationKind);

enum class PatchFeature { yard, kitchen, sink, tiles, carpet, floor };
struct PatchStatus {
    i16 x, y;
    u8 black, red; // independent strengths, both can occupy a patch
    bool current, selected, house, counts_for_eviction;
    PatchFeature feature;
    bool penny, clip, human, dog;
};
using Overview = Array<Array<PatchStatus, 16>, 12>;
Overview overview(const Simulation&);

struct Passage {
    Side nest;
    i16 column; // nest column and surface row
    std::optional<i16> surface_exit_x; // absent when ExitNest would make a hole
};
struct Cell {
    i16 plane, x, y;
    scene::Ground ground;
    bool diggable, liftable;
    u8 alarm{}, black_home{}, black_trail{}, red_home{}, red_trail{};
    std::optional<scene::Actor> creature{}, occupant{};
    bool tutorial_food_target{}; // broader than edible food
    std::optional<Passage> passage{}; // on surface entrances and nest exits
};
Cell cell_state(const Simulation&, i16 plane, i16 x, i16 y);

enum class CellVerb { pick_up, drop, eat, dig, attack, request_food };
std::optional<CellVerb> interaction_at(const Simulation&, i16 plane, i16 x, i16 y);

}  // namespace simant
