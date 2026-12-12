#include "simant/life_tiles.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/pheromones.hpp"
#include "simant/surface_ants.hpp"
#include "simant/yellow_ant.hpp"

namespace simant {

// recon: IsThisFood (src/simulation/life_tiles.c)
i16 is_this_food(const Game& g, i16 category, i16 tile) {
    if (category <= 1) return is_surface_food(g, tile);
    return is_nest_food(tile);
}

// recon: IsItFoodAt (src/simulation/life_tiles.c)
i16 is_food_at(const Game& g, i16 plane, i16 x, i16 y) {
    i16 tile;

    tile = get_map(g, plane, x, y);
    if (tile < 0) return 0;
    if (plane <= 1) return is_surface_food(g, tile);
    return is_nest_food(tile);
}

// recon: DropMyFood (src/simulation/life_tiles.c)
i16 drop_player_food(Game& g, i16 plane, i16 x, i16 y, i16 tx, i16 ty, std::optional<u8> modifiers) {
    i16 i;
    i16 dir;
    i16 done;
    i16 tile;
    i16 nx;
    i16 ny;
    i16 d;

    if (g.player.type != 0x18 && g.player.type != 0x38) return 0;
    done = 0;
    dir = get_dir(x, y, tx, ty);
    if (dir > 0)
        dir--;
    else
        dir = g.player.direction;
    for (i = 0; !done; i++) {
        if (i >= 8) break;
        d = (g.tables.search_dirs[i] + dir) & 7;
        nx = x + g.tables.dx[d];
        ny = y + g.tables.dy[d];
        if (valid_location(plane, nx, ny)) {
            if (get_life(g, plane, nx, ny) < 0) {
                tile = get_map(g, plane, nx, ny);
                if (is_this_food(g, plane, tile) && (tile & 3) < 3) {
                    tile++;
                    done = 1;
                } else if (is_clear_tile(g, plane, nx, ny) || tile == 0x38) {
                    tile = 0x10;
                    done = 1;
                }
            }
        }
    }
    if (!done) {
        d = dir;
        nx = x;
        ny = y;
        if (valid_location(plane, nx, ny)) {
            tile = get_map(g, plane, nx, ny);
            if (is_this_food(g, plane, tile) && (tile & 3) < 3) {
                tile++;
                done = 1;
            } else if (is_clear_tile(g, plane, nx, ny) || tile == 0x38) {
                tile = 0x10;
                done = 1;
            }
        }
    }
    if (done) {
        g.player.direction = d;
        if (plane <= 1)
            drop_surface_food(g, nx, ny);
        else {
            set_map(g, plane, nx, ny, tile);
            if (plane == 2)
                g.black.food++;
            else
                g.red.food++;
        }
        if (!((keyboard_flags(modifiers) & 3) && (keyboard_flags(modifiers) & 8))) g.player.type &= 0xf7;
        effect(g, "myBeginSound", {29, 0, 0x7e});
    }
    return done;
}

// recon: DropPebble (src/simulation/life_tiles.c)
void drop_pebble(Game& g, i16 plane, i16 x, i16 y) {
    i16 tile;

    if (plane <= 1) {
        if (is_hole_at(g, plane, x, y)) {
            if (x < 0x40 && g.black.nest.holes[y] == x)
                g.black.nest.terrain[y][0] = 0x31;
            else if (g.red.nest.holes[y] == x)
                g.red.nest.terrain[y][0] = 0x31;
        }
        tile = 0x51;
    } else if (is_hole_at(g, plane, x, y)) {
        g.surface.terrain[plane == 2 ? g.black.nest.holes[x] : g.red.nest.holes[x]][x] = 0x51;
        tile = 0x31;
    } else
        tile = 0x30;
    set_map(g, plane, x, y, tile);
}

// recon: DropMyRock (src/simulation/life_tiles.c)
i16 drop_player_rock(Game& g, i16 plane, i16 x, i16 y, i16 tx, i16 ty, std::optional<u8> modifiers) {
    i16 tile;
    i16 i;
    i16 dir;
    i16 done;
    i16 ny;
    i16 nx;
    i16 d;

    if (g.player.type != 0x28 && g.player.type != 0x48) return 0;
    done = 0;
    dir = get_dir(x, y, tx, ty);
    if (dir > 0)
        dir--;
    else
        dir = g.player.direction;
    for (i = 0; !done; i++) {
        if (i >= 8) break;
        d = (g.tables.search_dirs[i] + dir) & 7;
        nx = x + g.tables.dx[d];
        ny = y + g.tables.dy[d];
        if (valid_location(plane, nx, ny)) {
            if (get_life(g, plane, nx, ny) < 0) {
                if (is_clear_tile(g, plane, nx, ny))
                    done = 1;
                else {
                    tile = get_map(g, plane, nx, ny);
                    if (!is_this_food(g, plane, tile) && !is_this_pebble(plane, tile) &&
                        (is_hole_at(g, plane, nx, ny) || tile == 0x38))
                        done = 1;
                }
            }
        }
    }
    if (!done) {
        d = dir;
        nx = x;
        ny = y;
        if (valid_location(plane, nx, ny)) {
            if (is_clear_tile(g, plane, nx, ny))
                done = 1;
            else {
                tile = get_map(g, plane, nx, ny);
                if (!is_this_food(g, plane, tile) && !is_this_pebble(plane, tile) &&
                    (is_hole_at(g, plane, nx, ny) || tile == 0x38))
                    done = 1;
            }
        }
    }
    if (done) {
        g.player.direction = d;
        drop_pebble(g, plane, nx, ny);
        if (!((keyboard_flags(modifiers) & 3) && (keyboard_flags(modifiers) & 8))) {
            if (g.player.type == 0x28 || g.player.type == 0x48) g.player.type -= 0x18;
        }
        effect(g, "myBeginSound", {30, 0, 0x7e});
    }
    return done;
}

// recon: PickupMyFood (src/simulation/life_tiles.c)
i16 pickup_player_food(Game& g, i16 plane, i16 x, i16 y) {
    i16 eat;
    i16 tile;

    if (!is_food_at(g, plane, x, y)) return 0;
    if (g.player.wants_food)
        eat = 1;
    else if (g.player.type == 0x10 || g.player.type == 0x30)
        eat = 0;
    else
        return 0;
    if (plane <= 1) {
        pickup_surface_food(g, x, y);
        if (!eat) {
            g.player.scent = 200;
            g.player.distance =
                u32(get_dis(x, y, g.black.nest.last_hole[0], g.black.nest.last_hole[1]));
            g.player.previous_distance = g.player.distance + 1;
            jam_scent(g.black.trail_scent, x, y, g.player.scent);
        }
    } else {
        tile = get_map(g, plane, x, y);
        if (tile == 0x10)
            tile = g.sim.rand8();
        else
            tile--;
        set_map(g, plane, x, y, tile);
        if (plane == 2) {
            if (g.black.food > 0) g.black.food--;
        } else if (g.red.food > 0)
            g.red.food--;
    }
    if (eat)
        g.player.food_kind = 0;
    else {
        effect(g, "myBeginSound", {29, 0, 0x7e});
        g.player.type += 8;
    }
    return 1;
}

// recon: DropMyObject (src/simulation/life_tiles.c)
i16 drop_player_object(Game& g, i16 first, i16 second, i16 third, i16 fourth, i16 fifth,
                       std::optional<u8> modifiers) {
    switch (g.player.type.raw()) {
    case 8:
        return drop_player_egg(g, first, second, third, fourth, fifth, modifiers);
    case 0x18:
    case 0x38:
        return drop_player_food(g, first, second, third, fourth, fifth, modifiers);
    case 0x28:
    case 0x48:
        return drop_player_rock(g, first, second, third, fourth, fifth, modifiers);
    }
    return 0;
}

// recon: PickupMyObject (src/simulation/life_tiles.c)
i16 pickup_player_object(Game& g, i16 plane, i16 x, i16 y) {
    i16 result;

    if (g.player.type & 8) return 0;
    result = pickup_player_egg(g, plane, x, y);
    if (result == 0) {
        result = pickup_player_rock(g, plane, x, y);
        if (result == 0) result = pickup_player_food(g, plane, x, y);
    }
    return result;
}

// recon: IsLiftable (src/simulation/life_tiles.c)
i16 is_liftable(const Game& g, i16 plane, i16 x, i16 y) {
    i16 tile;
    i16 egg_index;
    i16 egg;

    egg = find_egg_at(g, egg_index, plane, x, y);
    tile = get_map(g, plane, x, y);
    return (is_this_food(g, plane, tile) || is_this_pebble(plane, tile) || is_this_egg(egg))
               ? i16{1}
               : i16{0};
}

// recon: TryMyDropOrLift (src/simulation/life_tiles.c)
i16 try_player_drop_or_lift(Game& g, i16 plane, i16 x, i16 y, ActionInput input) {
    i16 dir;
    i16 result;

    if (g.player.type & 8)
        result = drop_player_object(g, plane, g.player.x, g.player.y, x, y, input.modifiers)
                     ? i16{1}
                     : i16{-1};
    else if (!pickup_player_object(g, plane, x, y)) {
        if ((g.controls.special_actions || (g.player.type == 0x40 && !g.player.nest_started)) &&
            g.player.plane == 1 && g.player.x == x && g.player.y == y) {
            if (dig_my_new_hole(g, x, y)) {
                enter_nest(g);
                goto_my_ant(g, input.edit);
                result = 1;
            } else
                result = -1;
        } else
            result = 0;
    } else {
        dir = get_dir(g.player.x, g.player.y, x, y);
        if (dir > 0)
            move_player_life(g, g.player.plane, g.player.x, g.player.y, g.player.type, dir - 1);
        edit_update_draw(g, input.edit);
        if (g.player.food_kind >= 0) {
            eat_player_food(g, g.player.food_kind, input);
            g.player.food_kind = -1;
        }
        result = 1;
    }
    return result;
}

// recon: IsItAHole (src/simulation/life_tiles.c)
i16 is_hole_at(const Game& g, i16 plane, i16 x, i16 y) {
    if (plane <= 1) return is_surface_hole(g, x, y);
    if (y > 0) return 0;
    if (get_map(g, plane, x, y) == tile_ids::nest_hole) return 1;
    return 0;
}

}  // namespace simant
