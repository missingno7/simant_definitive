#include "simant/life_tiles.hpp"
#include "simant/digging.hpp"

namespace simant {

// recon: IsValidA (src/simulation/life_tiles.c)
i16 valid_surface(i16 x, i16 y) {
    if (x >= 0 && x <= 127 && y >= 0 && y <= 63) return 1;
    return 0;
}

// recon: IsValidB (src/simulation/life_tiles.c)
i16 valid_nest(i16 x, i16 y) {
    if (x >= 0 && x <= 63 && y >= 0 && y <= 63) return 1;
    return 0;
}

// recon: IsValidLocation (src/simulation/life_tiles.c)
i16 valid_location(i16 plane, i16 x, i16 y) {
    if (plane <= 1)
        return valid_surface(x, y);
    else
        return valid_nest(x, y);
}

// recon: GetMap (src/simulation/life_tiles.c)
i16 get_map(const Game& g, i16 plane, i16 x, i16 y) {
    i16 result;

    result = -1;
    if (valid_location(plane, x, y) == 1) {
        switch (plane.raw()) {
        case 0:
        case 1:
            result = g.surface.terrain[x][y];
            break;
        case 2:
            result = g.black.nest.terrain[x][y];
            break;
        case 3:
            result = g.red.nest.terrain[x][y];
            break;
        }
    }
    return result;
}

// recon: GetLife (src/simulation/life_tiles.c)
i16 get_life(const Game& g, i16 plane, i16 x, i16 y) {
    i16 result;

    result = -1;
    if (valid_location(plane, x, y) == 1) {
        switch (plane.raw()) {
        case 0:
        case 1:
            result = g.surface.life[x][y];
            break;
        case 2:
            result = g.black.nest.life[x][y];
            break;
        case 3:
            result = g.red.nest.life[x][y];
            break;
        }
        if (result == 0) result = -1;
    }
    return result;
}

// recon: SetMap (src/simulation/life_tiles.c)
void set_map(Game& g, i16 plane, i16 x, i16 y, i16 value) {
    if (valid_location(plane, x, y) == 1) {
        switch (plane.raw()) {
        case 0:
        case 1:
            g.surface.terrain[x][y] = value;
            break;
        case 2:
            g.black.nest.terrain[x][y] = value;
            break;
        case 3:
            g.red.nest.terrain[x][y] = value;
            break;
        }
    }
}

// recon: IsYellowAnt (src/simulation/life_tiles.c)
i16 is_yellow_ant(i16 value) {
    if (value != 0xff && value != 0xfe) return 0;
    return 1;
}

// recon: IsClearTile (src/simulation/life_tiles.c)
i16 is_clear_tile(const Game& g, i16 plane, i16 x, i16 y) {
    i16 result;
    i16 tile;
    i16 life;

    result = 0;
    tile = get_map(g, plane, x, y);
    if (tile >= 0) {
        life = get_life(g, plane, x, y);
        if (life < 0 || is_yellow_ant(life) == 1) {
            if (plane <= 1) {
                if (tile < 16) result = 1;
            } else {
                if (tile < 8) result = 1;
            }
        }
    }
    return result;
}

// recon: IsClear3x3 (src/simulation/life_tiles.c)
i16 is_clear_3x3(const Game& g, i16 plane, i16 x, i16 y) {
    i16 index;

    if (is_clear_tile(g, plane, x, y) == 1) {
        for (index = 0; index < 8; ++index) {
            if (!is_clear_tile(g, plane, x + g.tables.dx[index], y + g.tables.dy[index])) return 0;
        }
        return 1;
    }
    return 0;
}

// recon: IsItDirt (src/simulation/food_water_counts.c)
i16 is_dirt(i16 value) {
    if (value >= tile_ids::dirt_first && value <= tile_ids::dirt_last) return 1;
    return 0;
}

// recon: IsThisGrass (src/simulation/life_tiles.c)
i16 is_this_grass(i16 category, i16 tile) {
    if (category < 2) return 0;
    if (tile < tile_ids::grass_first || tile > tile_ids::grass_last) return 0;
    return 1;
}

// recon: IsItDigable (src/simulation/life_tiles.c)
i16 is_diggable(const Game& g, i16 plane, i16 x, i16 y) {
    i16 tile;

    if (plane >= 2 && valid_nest(x, y)) {
        tile = get_map(g, plane, x, y);
        if (is_dirt(tile)) return 1;
        if (is_this_grass(plane, tile)) return 1;
    }
    return 0;
}

// recon: SetLife (src/simulation/life_tiles.c)
void set_life(Game& g, i16 plane, i16 x, i16 y, i16 value) {
    if (valid_location(plane, x, y) == 1) {
        switch (plane.raw()) {
        case 0:
        case 1:
            g.surface.life[x][y] = value;
            break;
        case 2:
            g.black.nest.life[x][y] = value;
            if (value > 0 && is_diggable(g, plane, x, y) == 1) {
                dig_my_tile(g, plane, x, y);
            }
            break;
        case 3:
            g.red.nest.life[x][y] = value;
            if (value > 0 && is_diggable(g, plane, x, y) == 1) {
                dig_my_tile(g, plane, x, y);
            }
            break;
        }
    }
}

// recon: SetQueenTail (src/simulation/life_tiles.c)
void set_queen_tail(Game& g, i16 plane, i16 x, i16 y, i16 dir, i16 value) {
    set_life(g, plane, x + g.tables.dx[dir ^ 4], y + g.tables.dy[dir ^ 4],
             (value == 0xff) ? i16{0xfe} : value);
}

// recon: SetMyLife (src/simulation/life_tiles.c)
void set_player_life(Game& g, i16 plane, i16 x, i16 y, i16 type, i16 dir, i16 life) {
    if (valid_location(plane, x, y) == 1) {
        set_life(g, plane, x, y, life);
        if (type == 0x60) set_queen_tail(g, plane, x, y, dir, life);
        if (life != 0) {
            g.player.x = x;
            g.player.y = y;
            g.player.direction = dir;
            g.player.type = type;
            g.player.plane = plane;
        }
    }
}

// recon: SetMyHealth (src/simulation/life_tiles.c)
void set_player_health(Game& g, i16 health) {
    if (!g.controls.never_hungry)
        g.player.health = health;
    else
        g.player.health = 100;
    if (g.player.health > 0) g.player.health_countdown = 0;
    if (g.player.health > 100)
        g.player.health = 100;
    else if (g.player.health < 0)
        g.player.health = 0;
    if (g.player.health > g.player.warn_health && g.player.health >= 10)
        g.player.wants_food = 0;
    else
        g.player.wants_food = 1;
}

// recon: ResetYellowVars (src/ui/yellow_commands.c)
void reset_yellow_vars(Game& g, i16 plane, i16 x, i16 y) {
    g.player.plane = plane;
    g.player.goal_plane = plane;
    g.player.x = x;
    g.player.last_x = x;
    g.player.goal_x = x;
    g.player.y = y;
    g.player.last_y = y;
    g.player.goal_y = y;
    g.player.command = 0;
    g.player.move = 0;
    g.player.distance = 0;
    g.player.previous_distance = 0;
    g.player.steps = 0;
    g.player.crazy_count = -2;
}

}  // namespace simant
