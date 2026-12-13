#pragma once

#include "simant/digging.hpp"
#include "simant/simulation.hpp"
#include "simant/step.hpp"

namespace simant {

// recon: AddAntToBList (src/simulation/ant_lists.c)
// recon: AddAntToRList (src/simulation/ant_lists.c)
// CheatKeys.queen-right-edge: LifeB, LifeR, then the five surface lists
// in DOS order, each including the extra inactive entry.
// processEdit.cross-plane-walk uses the same bytes, unlike bounds-checked GetLife.
template<class State>
auto& nest_life_byte(State& g, Side side, i16 x, i16 y) {
    if (x < 64) return (side == Side::black ? g.black : g.red).nest.life[x][y];
    // stop: invalid
    if (x > 129 || y < 0 || y >= 64) throw Fault("Nest life beyond the documented queen and walk ranges");
    x -= 64;
    if (side == Side::black) {
        if (x < 64) return g.red.nest.life[x][y];
        x -= 64;
    }
    auto& ants = g.surface.ants;
    const i16 k = 64 * x + y;
    constexpr i16 size = ant_ids::surface_limit + 1;
    if (k < size) return ants.x[k];
    if (k < 2 * size) return ants.y[k - size];
    if (k < 3 * size) return ants.mode[k - 2 * size];
    if (k < 4 * size) return ants.type[k - 3 * size];
    return ants.status[k - 4 * size];
}

// recon: DoAntSimA (src/simulation/surface_ants.c)
// DoAntSimA.queen-live-slot. Both subscripts are still ints here, even
// on a move through 255. The destination can be a different named object.
template<class State>
auto& surface_life_byte(State& g, i16 x, i16 y) {
    if (x < 128 && y < 64) return g.surface.life[x][y];
    // stop: invalid
    if (x < 0 || x > 256 || y < 0 || y > 256) throw Fault("DoAntSimA.queen-live-slot: LifeA coordinates");
    const i16 d = 64 * x + y;
    if (d < 8192) return g.surface.life[d >> 6][d & 63];
    if (d < 12288) return g.black.nest.life[(d - 8192) >> 6][d & 63];
    if (d < 16384) return g.red.nest.life[(d - 12288) >> 6][d & 63];
    return g.surface.ants.x[d - 16384];
}

// recon: DoAntSimA (src/simulation/surface_ants.c)
inline u8& surface_map_byte(Simulation& g, i16 x, i16 y) {
    if (x < 128 && y < 64) return g.surface.terrain[x][y];
    // stop: invalid
    if (x < 0 || x > 256 || y < 0 || y > 256) throw Fault("DoAntSimA.queen-live-slot: MapA coordinates");
    const i16 d = 64 * x + y;
    if (d < 8192) return g.surface.terrain[d >> 6][d & 63];
    if (d < 12288) return g.black.nest.terrain[(d - 8192) >> 6][d & 63];
    if (d < 16384) return g.red.nest.terrain[(d - 12288) >> 6][d & 63];
    return g.black.nest.exits[(d - 16384) >> 6][d & 63];
}

// recon: SimQueenR (src/simulation/red_nest.c)
// A fresh exception requires a live red queen stamp on this exact axis.
inline void track_queen_stamp(Surface& s, i16 x, i16 y, u8 type) {
    const i16 k = 64 * (x - 64) + y;
    constexpr i16 size = ant_ids::surface_limit + 1;
    if (k < 0 || k >= 2 * size) return;
    const i16 i = k % size;
    auto& byte = k < size ? s.displaced[i].x : s.displaced[i].y;
    byte = 0;
    if (i < s.ants.end && s.ants.type[i] &&
        (type == 226 || type == 234 || (x == 64 && type >= 237 && type <= 239)))
        byte = type;
}

// recon: DoAntSimA (src/simulation/surface_ants.c)
inline void move_surface_slot(Surface& s, i16 i, i16 x, i16 y) {
    auto& mark = s.displaced[i];
    if (mark.x >= 128 && mark.x == s.ants.x[i] && u8(x) >= 128) mark.x = x;
    else mark.x = 0;
    if (mark.y >= 64 && mark.y == s.ants.y[i] && u8(y) >= 64) mark.y = y;
    else mark.y = 0;
    s.ants.x[i] = x;
    s.ants.y[i] = y;
}

// recon: DoAntSimA (src/simulation/surface_ants.c)
inline void clear_surface_slot(Surface& s, i16 i) {
    s.ants.type[i] = 0;
    s.displaced[i] = {};
}

// recon: SetLife (src/simulation/life_tiles.c), DoDigInR (src/simulation/red_nest.c)
// Only writes terminate tile-only custody. Reads and list owners are unaffected.
inline u8& life_destination(Simulation& g, u8& destination) {
    if (!g.identities.tiles.empty()) identity::overwrite(g, destination);
    return destination;
}

// recon: DoAntSimA (src/simulation/surface_ants.c)
inline u8& surface_destination(Simulation& g, i16 x, i16 y) {
    return life_destination(g, surface_life_byte(g, x, y));
}

// Flat LifeA probes by DoAntLions and FootFall only. Keep the original
// coordinates for list lookups and all subsequent actions.
u8 probe_surface_life(const Simulation& g, i16 x, i16 y);

i16 valid_surface(i16 x, i16 y);
i16 valid_nest(i16 x, i16 y);
i16 valid_location(i16 plane, i16 x, i16 y);
i16 get_map(const Simulation& g, i16 plane, i16 x, i16 y);
i16 get_life(const Simulation& g, i16 plane, i16 x, i16 y);
void set_map(Simulation& g, i16 plane, i16 x, i16 y, i16 value);
i16 is_yellow_ant(i16 value);
i16 is_clear_tile(const Simulation& g, i16 plane, i16 x, i16 y);
i16 is_clear_3x3(const Simulation& g, i16 plane, i16 x, i16 y);
i16 is_dirt(i16 value);
i16 is_this_grass(i16 category, i16 tile);
i16 is_diggable(const Simulation& g, i16 plane, i16 x, i16 y);
void set_life(Simulation& g, i16 plane, i16 x, i16 y, i16 value);
void set_queen_tail(Simulation& g, i16 plane, i16 x, i16 y, i16 dir, i16 value);
void set_player_life(Simulation& g, i16 plane, i16 x, i16 y, i16 type, i16 dir, i16 life);
void set_player_health(Simulation& g, i16 health);
void reset_yellow_vars(Simulation& g, i16 plane, i16 x, i16 y);

// The five original parameters stand for x, y, type, mode and status, in that order.
i16 get_ant_index(const Simulation& g, i16 list, i16 index, i16& life, i16& column, i16& attribute,
                  i16& state, i16& direction);
void set_ant_index(Simulation& g, i16 list, i16 index, i16 life, i16 column, i16 attribute, i16 state,
                   i16 direction);
i16 find_life_index(const Simulation& g, i16 list, i16 match_life, i16 match_column, i16 low, i16 high,
                    i16 mask);
i16 find_ant_index(const Simulation& g, i16 list, i16 match_life, i16 match_column, i16 attribute);
i16 add_ant_to_list(Simulation& g, i16 plane, i16 x, i16 y, i16 type, i16 a, i16 b);
i16 is_this_egg(u8 value);
i16 is_this_food(const Simulation& g, i16 category, i16 tile);
i16 is_this_pebble(i16 plane, i16 tile);
i16 is_nest_food(i16 value);
i16 is_food_at(const Simulation& g, i16 plane, i16 x, i16 y);
void clear_life(Simulation& g, i16 plane, i16 x, i16 y, i16 value);
void clear_player_life(Simulation& g, i16 plane, i16 x, i16 y, i16 type, i16 dir);
void move_player_life(Simulation& g, i16 plane, i16 x, i16 y, i16 type, i16 dir);
void edit_and_map_update_draw(Simulation& g, StepTime input);
void target_ant(Simulation& g);
void end_target_mode(Simulation& g);
void start_life_transfer(Simulation& g);
void end_life_transfer_mode(Simulation& g);
void exchange_lives(Simulation& g, i16 a, i16 b, i16 c, StepInput input);
i16 do_life_exchange(Simulation& g, i16 plane, i16 x, i16 y, std::optional<u8> modifiers);
i16 drop_player_food(Simulation& g, i16 plane, i16 x, i16 y, i16 tx, i16 ty, std::optional<u8> modifiers);
void drop_pebble(Simulation& g, i16 plane, i16 x, i16 y);
i16 drop_player_rock(Simulation& g, i16 plane, i16 x, i16 y, i16 tx, i16 ty, std::optional<u8> modifiers);
i16 drop_player_egg(Simulation& g, i16 plane, i16 x, i16 y, i16 tx, i16 ty, std::optional<u8> modifiers);
i16 pickup_player_rock(Simulation& g, i16 plane, i16 x, i16 y);
i16 find_egg_at(const Simulation& g, i16& index, i16 plane, i16 x, i16 y);
i16 find_life_at(const Simulation& g, i16& index, i16 plane, i16 x, i16 y);
void eat_player_food(Simulation& g, i16 kind, StepInput input);
i16 pickup_player_egg(Simulation& g, i16 plane, i16 x, i16 y);
i16 pickup_player_food(Simulation& g, i16 plane, i16 x, i16 y);
i16 drop_player_object(Simulation& g, i16 first, i16 second, i16 third, i16 fourth, i16 fifth,
                       std::optional<u8> modifiers);
i16 pickup_player_object(Simulation& g, i16 plane, i16 x, i16 y);
i16 tile_can_be_moved_on(const Simulation& g, i16 plane, i16 x, i16 y, i16 from_plane, i16 from_x,
                         i16 from_y, i16 digging);
i16 is_not_barrier(const Simulation& g, i16 x);
i16 is_not_obstacle(const Simulation& g, i16 plane, i16 x, i16 y);
i16 is_player_at(const Simulation& g, i16 plane, i16 x, i16 y);
i16 is_less_than_hole(const Simulation& g, i16 x);
i16 is_same_plane(const Simulation& g, i16 plane);
i16 is_liftable(const Simulation& g, i16 plane, i16 x, i16 y);
i16 try_player_drop_or_lift(Simulation& g, i16 plane, i16 x, i16 y, StepInput input);
i16 is_hole_at(const Simulation& g, i16 plane, i16 x, i16 y);

}  // namespace simant
