#include "simant/life_tiles.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/ant_lists.hpp"
#include "simant/presentation.hpp"
#include "simant/tutorial.hpp"

namespace simant {

// recon: DoWater (src/simulation/food_water_counts.c)
void do_water(Game& g) {
    i16 i;
    i16 x;
    i16 y;
    i16 v;

    if (g.yard.rain && !g.surface.terrain_set) {
        // effect: artifact in-step-sound-rng
        if (g.sim.below(50) == 0) effect(g, "myBeginSound", {41, 0, 0x40});
        g.surface.clear_rain = 1;
        if (g.sim.below(10) == 0 && g.water_table > 4) {
            --g.water_table;
            add_water(g, g.water_table);
        }
        for (i = 0; i < 100; i++) {
            x = g.surface.rain_x[i];
            y = g.surface.rain_y[i];
            v = g.surface.terrain[x][y];
            if (v >= 0x74 && v < 0x77)
                g.surface.terrain[x][y]++;
            else {
                if (v == 0x77) g.surface.terrain[x][y] = g.sim.below(14);
                place_drop(g, i);
            }
        }
    } else if (!g.surface.terrain_set) {
        if (g.surface.clear_rain == 1) {
            g.surface.clear_rain = 0;
            for (i = 0; i < 100; i++) {
                x = g.surface.rain_x[i];
                y = g.surface.rain_y[i];
                v = g.surface.terrain[x][y];
                if (v >= 0x74 && v <= 0x77) g.surface.terrain[x][y] = g.sim.below(14);
            }
        }
        if (g.water_table < 0x40 && g.sim.below(10) == 0) {
            drop_water(g, g.water_table);
            g.water_table++;
        }
    }
}

// recon: PlaceDrop (src/simulation/food_water_counts.c)
void place_drop(Game& g, i16 i) {
    i16 x;
    i16 y;

    x = g.runtime.below(128);
    y = g.runtime.below(64);
    g.surface.rain_x[i] = x;
    g.surface.rain_y[i] = y;
    if (g.surface.terrain[x][y] < 0xe) {
        g.surface.terrain[x][y] = 0x74;
        x >>= 1;
        y >>= 1;
        g.surface.reserved_scent[x][y] = g.surface.alarm[x][y] = 0;
        if (g.black.home_scent[x][y] >= 0x14)
            g.black.home_scent[x][y] -= 0x14;
        else
            g.black.home_scent[x][y] = 0;
        g.black.trail_scent[x][y] = 0;
        if (g.red.home_scent[x][y] >= 0x14)
            g.red.home_scent[x][y] -= 0x14;
        else
            g.red.home_scent[x][y] = 0;
        g.red.trail_scent[x][y] = 0;
    }
}

// recon: InitWater (src/simulation/food_water_counts.c)
void init_water(Game& g) {
    i16 i;

    for (i = 0; i < 100; ++i) place_drop(g, i);
}

// recon: AddWater (src/simulation/food_water_counts.c)
void add_water(Game& g, i16 y) {
    i16 x;
    i16 v;
    i16 t;

    drown_nest_list(g.black.nest, y);
    drown_nest_list(g.red.nest, y);
    for (x = 0; x < 64; x++) {
        v = g.black.nest.terrain[x][y];
        if (v < 0x20)
            t = 0x4e;
        else
            t = v + 0x2f;
        g.black.nest.terrain[x][y] = t;
        v = g.red.nest.terrain[x][y];
        if (v < 0x20)
            t = 0x4e;
        else
            t = v + 0x2f;
        g.red.nest.terrain[x][y] = t;
        effect(g, "ZapEuMapAt", {2, x, y});
        effect(g, "ZapEuMapAt", {3, x, y});
    }
}

// recon: DropWater (src/simulation/food_water_counts.c)
void drop_water(Game& g, i16 y) {
    i16 x;
    i16 v;
    i16 t;

    for (x = 0; x < 64; x++) {
        v = g.black.nest.terrain[x][y];
        if (v == 0x4e)
            t = g.sim.below(8);
        else
            t = v - 0x2f;
        g.black.nest.terrain[x][y] = t;
        v = g.red.nest.terrain[x][y];
        if (v == 0x4e)
            t = g.sim.below(8);
        else
            t = v - 0x2f;
        g.red.nest.terrain[x][y] = t;
        effect(g, "ZapEuMapAt", {2, x, y});
        effect(g, "ZapEuMapAt", {3, x, y});
    }
}

// recon: PickupFoodA (src/simulation/food_water_counts.c)
void pickup_surface_food(Game& g, i16 x, i16 y) {
    i16 v;

    v = surface_map_byte(g, x, y);
    if (!g.surface.terrain_set) {
        if (v == 0x48)
            surface_map_byte(g, x, y) = g.sim.rand16();
        else
            surface_map_byte(g, x, y)--;
    } else {
        if (v % 4 == 0)
            surface_map_byte(g, x, y) = (v - 0x18) >> 2;
        else
            surface_map_byte(g, x, y)--;
    }
    if (g.surface.food > 0) g.surface.food--;
}

// recon: DropFoodA (src/simulation/food_water_counts.c)
i16 drop_surface_food(Game& g, i16 x, i16 y) {
    i16 v;

    v = g.surface.terrain[x][y];
    if (g.surface.terrain_set == 1) {
        if (v < 4) {
            g.surface.terrain[x][y] = (v + 6) << 2;
            g.surface.food++;
            return 1;
        }
        if (v >= 8 && v < 0x18) {
            v = (v - 8) >> 2;
            g.surface.terrain[x][y] = (v + 6) << 2;
            g.surface.food++;
            return 1;
        }
        if (v >= 0x18 && v < 0x27) {
            g.surface.terrain[x][y]++;
            g.surface.food++;
            return 1;
        }
        if (v < 0x40) {
            food_fall(g, x, y);
            return 1;
        }
    } else {
        if (v < 0x4b) {
            if (v >= 0x48) {
                g.surface.terrain[x][y]++;
                g.surface.food++;
                return 1;
            }
            g.surface.terrain[x][y] = 0x48;
            g.surface.food++;
            return 1;
        }
    }
    return 0;
}

// recon: FoodFall (src/simulation/food_water_counts.c)
void food_fall(Game& g, i16 a, i16 b) {
    i16 v;
    i16 go;
    i16 x;
    i16 y;

    go = 1;
    x = a;
    y = b;
    while (go) {
        v = g.surface.terrain[x][y];
        if (v < 4) {
            g.surface.terrain[x][y] = (v + 6) << 2;
            g.surface.food++;
            go = 0;
        }
        x += g.tables.food_dx[g.surface.drop_direction];
        y += g.tables.food_dy[g.surface.drop_direction];
        if (x < 0 || x > 0x7f) go = 0;
        if (y < 0 || y > 0x3f) go = 0;
    }
}

// recon: PickupFoodB (src/simulation/food_water_counts.c)
// recon: PickupFoodR (src/simulation/food_water_counts.c)
void pickup_nest_food(Game& g, Colony& colony, i16 x, i16 y) {
    i16 v;
    i16 flag;

    flag = 0;
    v = colony.nest.terrain[x][y];
    if (v == 0x10) {
        colony.nest.terrain[x][y] = g.sim.rand8();
        flag = 1;
    } else if (v >= 0x11 && v <= 0x13) {
        colony.nest.terrain[x][y]--;
        flag = 1;
    }
    if (flag == 1 && colony.food > 0) colony.food--;
}

// recon: PlaceEggB (src/simulation/food_water_counts.c)
// recon: PlaceEggR (src/simulation/food_water_counts.c)
void place_egg(Game& g, Side side, i16 x, i16 y, i16 life) {
    Nest& nest = side == Side::black ? g.black.nest : g.red.nest;
    if (nest.ants.end < ant_ids::nest_limit && in_nest_bounds(x, y)) {
        dig_tile(g, side, x, y);
        add_nest_ant(nest, x, y, life, 8, 0);
        nest.life[x][y] = life;
    }
}

// recon: GetDir (src/simulation/food_water_counts.c)
i16 get_dir(i16 x1, i16 y1, i16 x2, i16 y2) {
    i16 dx;
    i16 dy;

    dy = y2 - y1;
    dx = x2 - x1;
    if (dx == 0) {
        if (dy == 0) return 0;
        if (dy < 0) return 1;
        return 5;
    }
    if (dx > 0) {
        if (dy < 0) return 2;
        if (dy == 0) return 3;
        return 4;
    }
    if (dy > 0) return 6;
    if (dy == 0) return 7;
    return 8;
}

// recon: GetDis (src/simulation/food_water_counts.c)
i32 get_dis(i16 x1, i16 y1, i16 x2, i16 y2) {
    return i32(y2 - y1) * (y2 - y1) + i32(x2 - x1) * (x2 - x1);
}

// recon: InNestBounds (src/simulation/food_water_counts.c)
i16 in_nest_bounds(i16 x, i16 y) {
    if (x >= 0 && x <= 0x3f && y >= 1 && y <= 0x3f) return 1;
    return 0;
}

// recon: GetExitDirB (src/simulation/food_water_counts.c)
// recon: GetExitDirR (src/simulation/food_water_counts.c)
i16 get_exit_dir(Game& g, const Nest& nest, i16 x, i16 y, i16 dir) {
    i16 back;
    i16 best;
    i16 bestValue;
    i16 i;
    i16 nx;
    i16 ny;
    i16 value;

    if (y == 1) {
        if (nest.terrain[x][0] == 0x18) return 1;
        return g.sim.rand2() * 4 + 3;
    }
    back = dir ^ 4;
    best = 0;
    bestValue = 0;
    for (i = 0; i < 8; i++) {
        ny = g.tables.dy[i] + y;
        nx = g.tables.dx[i] + x;
        if (nx < 0 || nx > 63 || ny < 0 || ny > 63) continue;
        value = nest.exits[nx][ny];
        if (value > bestValue && back != i) {
            bestValue = value;
            best = i + 1;
        }
    }
    return best;
}

// recon: GetEnterDirB (src/simulation/food_water_counts.c)
// recon: GetEnterDirR (src/simulation/food_water_counts.c)
i16 get_enter_dir(Game& g, const Nest& nest, i16 x, i16 y, i16 dir) {
    i16 back;
    i16 best;
    i16 bestValue;
    i16 i;
    i16 nx;
    i16 ny;
    i16 value;

    back = dir ^ 4;
    best = -1;
    bestValue = nest.exits[x][y];
    for (i = 0; i < 8; i++) {
        if (back == i) continue;
        ny = g.tables.dy[i] + y;
        nx = g.tables.dx[i] + x;
        if (nx < 0 || nx > 63 || ny < 0 || ny > 63) continue;
        value = nest.exits[nx][ny];
        if (value == 0) continue;
        if (bestValue < value) continue;
        if (bestValue > value) {
            bestValue = value;
            best = i;
        } else if (g.sim.rand2()) {
            bestValue = value;
            best = i;
        }
    }
    return best;
}

// recon: FullCount (src/simulation/food_water_counts.c)
void full_count(Game& g, ActionInput& input) {
    count_ants(g);
    count_update(g, input);
}

// recon: CountUpdate (src/simulation/food_water_counts.c)
void count_update(Game& g, ActionInput& input) {
    feedback(g, input);
}

// recon: TryAntTheme (src/simulation/food_water_counts.c)
void try_ant_theme(Game& g, EditInput& input) {
    effect(g, "TryAntTheme");
    // sink: native
    if (g.effects) return;
    const i32 now = next_tick(input);
    // effect: rule music-service-and-irq
    if (now >= g.view.last_theme_time + 0x1c20) {
        g.view.last_theme_time = next_tick(input);
        if (++g.view.last_theme > 2) g.view.last_theme = 0;
        // effect: artifact music-service-and-irq
        effect(g, "myBeginSong", {g.view.last_theme + 10003, 0x7e});
    }
}

}  // namespace simant
