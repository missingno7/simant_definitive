#pragma once

#include "simant/individual.hpp"
#include "simant/array.hpp"
#include <vector>

namespace simant {
struct Simulation;
struct Nest;

namespace identity {

// Parallel rows. Inactive tails of the original columns are never owners.
struct Tag {
    Individual body, brood;
    IndividualId parent{}; // non-owning queen part, possibly orphaned
};
struct Tile {
    Tag tag;
    u8 stamp;
};
struct Table {
    std::uint64_t next{1};
    Array<std::vector<Tag>, 12> rows;
    std::vector<Tile> tiles;
    std::vector<Transition> events;
    Tag pending; // bounded by a single synchronous append
    Cause reason{};
    Location patch;
    bool enabled{};
};

inline constexpr i16 player = 0, surface = 1, black = 2, red = 3, pit = 4, spider = 5,
                     pillar = 6, sow = 7, boy = 8, dog = 9, cat = 10, bird = 11;
i16 plane(const Simulation&, const Nest&);
#ifdef SIMANT_TEST_VISITS
void visit(i16 row, i16 index);
#endif
void begin(Simulation&);
void import_world(Simulation&);
void reset(Simulation&, i16 first, i16 last, Cause);
void regenerate(Simulation&, i16 x, i16 y, Cause = Cause::generation);
void seed(Simulation&, i16 x, i16 y, Cause);
void overwrite(Simulation&, i16 row, i16 x, i16 y);
void overwrite(Simulation&, const u8&);
void replacement(Simulation&);
void bind_seed(Simulation&, i16 index, Cause = Cause::placement);
void transfer_tile(Simulation&, i16 x, i16 y, i16 type);
void refresh(Simulation&, i16 row, i16 index = 0, Cause = Cause::none);
void append(Simulation&, i16 row, i16 index, Cause = Cause::placement);
void shift(Simulation&, i16 row, i16 from, i16 to);
void truncate(Simulation&, i16 row, i16 end, Cause = Cause::none);
void remove(Simulation&, i16 row, i16 index, Cause);
void link(Simulation&, i16 row, i16 head, i16 tail);
Tag take(Simulation&, i16 row, i16 index);
void retire(Simulation&, Tag&, Cause);
void prepare(Simulation&, Tag, Cause);
void cancel(Simulation&, Cause);
void fight(Simulation&, i16 row, i16 attacker, i16 target, bool first_won, bool attacker_stays);
void pickup(Simulation&, i16 row, i16 egg, i16 holder, i16 carrier);
void drop(Simulation&, i16 row, i16 carrier);
void discard(Simulation&, i16 row, i16 carrier);
void released_queen(Simulation&);
void outgoing(Simulation&);
void control(Simulation&, Tag, Cause);
void keep_load(Simulation&);
Tag found(Simulation&, i16 plane, i16 x, i16 y);
std::vector<Individual> individuals(const Simulation&);
std::vector<Transition> drain(Simulation&);

// A handler may have several early returns. Sample its actual destination
// once, before the next dispatch, even if the same slot runs again this step.
struct Watch {
    Simulation& game;
    i16 row, index{};
    Cause cause{};
    ~Watch() noexcept(false) { refresh(game, row, index, cause); }
};

}  // namespace identity
}  // namespace simant
