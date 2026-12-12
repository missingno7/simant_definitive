#pragma once

#include "simant/digging.hpp"
#include "simant/game.hpp"
#include "simant/presentation.hpp"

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

// Flat LifeA probes by DoAntLions and FootFall only. Keep the original
// coordinates for list lookups and all subsequent actions.
u8 probe_surface_life(const Game& g, i16 x, i16 y);

i16 valid_surface(i16 x, i16 y);
i16 valid_nest(i16 x, i16 y);
i16 valid_location(i16 plane, i16 x, i16 y);
i16 get_map(const Game& g, i16 plane, i16 x, i16 y);
i16 get_life(const Game& g, i16 plane, i16 x, i16 y);
void set_map(Game& g, i16 plane, i16 x, i16 y, i16 value);
i16 is_yellow_ant(i16 value);
i16 is_clear_tile(const Game& g, i16 plane, i16 x, i16 y);
i16 is_clear_3x3(const Game& g, i16 plane, i16 x, i16 y);
i16 is_dirt(i16 value);
i16 is_this_grass(i16 category, i16 tile);
i16 is_diggable(const Game& g, i16 plane, i16 x, i16 y);
void set_life(Game& g, i16 plane, i16 x, i16 y, i16 value);
void set_queen_tail(Game& g, i16 plane, i16 x, i16 y, i16 dir, i16 value);
void set_player_life(Game& g, i16 plane, i16 x, i16 y, i16 type, i16 dir, i16 life);
void set_player_health(Game& g, i16 health);
void reset_yellow_vars(Game& g, i16 plane, i16 x, i16 y);

// The five original parameters stand for x, y, type, mode and status, in that order.
i16 get_ant_index(const Game& g, i16 list, i16 index, i16& life, i16& column, i16& attribute,
                  i16& state, i16& direction);
void set_ant_index(Game& g, i16 list, i16 index, i16 life, i16 column, i16 attribute, i16 state,
                   i16 direction);
i16 find_life_index(const Game& g, i16 list, i16 match_life, i16 match_column, i16 low, i16 high,
                    i16 mask);
i16 find_ant_index(const Game& g, i16 list, i16 match_life, i16 match_column, i16 attribute);
i16 add_ant_to_list(Game& g, i16 plane, i16 x, i16 y, i16 type, i16 a, i16 b);
i16 is_this_egg(u8 value);
i16 is_this_food(const Game& g, i16 category, i16 tile);
i16 is_this_pebble(i16 plane, i16 tile);
i16 is_nest_food(i16 value);
i16 is_food_at(const Game& g, i16 plane, i16 x, i16 y);
void clear_life(Game& g, i16 plane, i16 x, i16 y, i16 value);
void clear_player_life(Game& g, i16 plane, i16 x, i16 y, i16 type, i16 dir);
void move_player_life(Game& g, i16 plane, i16 x, i16 y, i16 type, i16 dir);
void edit_and_map_update_draw(Game& g, EditInput& input);
void target_ant(Game& g);
void end_target_mode(Game& g);
void start_life_transfer(Game& g);
void end_life_transfer_mode(Game& g);
void exchange_lives(Game& g, i16 a, i16 b, i16 c, ActionInput& input);
i16 do_life_exchange(Game& g, i16 plane, i16 x, i16 y, std::optional<u8> modifiers);
i16 drop_player_food(Game& g, i16 plane, i16 x, i16 y, i16 tx, i16 ty, std::optional<u8> modifiers);
void drop_pebble(Game& g, i16 plane, i16 x, i16 y);
i16 drop_player_rock(Game& g, i16 plane, i16 x, i16 y, i16 tx, i16 ty, std::optional<u8> modifiers);
i16 drop_player_egg(Game& g, i16 plane, i16 x, i16 y, i16 tx, i16 ty, std::optional<u8> modifiers);
i16 pickup_player_rock(Game& g, i16 plane, i16 x, i16 y);
i16 find_egg_at(const Game& g, i16& index, i16 plane, i16 x, i16 y);
i16 find_life_at(const Game& g, i16& index, i16 plane, i16 x, i16 y);
void eat_player_food(Game& g, i16 kind, ActionInput& input);
i16 pickup_player_egg(Game& g, i16 plane, i16 x, i16 y);
i16 pickup_player_food(Game& g, i16 plane, i16 x, i16 y);
i16 drop_player_object(Game& g, i16 first, i16 second, i16 third, i16 fourth, i16 fifth,
                       std::optional<u8> modifiers);
i16 pickup_player_object(Game& g, i16 plane, i16 x, i16 y);
i16 tile_can_be_moved_on(const Game& g, i16 plane, i16 x, i16 y, i16 from_plane, i16 from_x,
                         i16 from_y, i16 digging);
i16 is_not_barrier(const Game& g, i16 x);
i16 is_not_obstacle(const Game& g, i16 plane, i16 x, i16 y);
i16 is_player_at(const Game& g, i16 plane, i16 x, i16 y);
i16 is_less_than_hole(const Game& g, i16 x);
i16 is_same_plane(const Game& g, i16 plane);
i16 is_liftable(const Game& g, i16 plane, i16 x, i16 y);
i16 try_player_drop_or_lift(Game& g, i16 plane, i16 x, i16 y, ActionInput& input);
i16 is_hole_at(const Game& g, i16 plane, i16 x, i16 y);

}  // namespace simant
