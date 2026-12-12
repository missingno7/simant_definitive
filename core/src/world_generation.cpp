#include "simant/world_generation.hpp"
#include "simant/ant_lists.hpp"
#include "simant/creatures.hpp"
#include "simant/digging.hpp"
#include "simant/life_tiles.hpp"
#include "simant/map_patches.hpp"

namespace simant {

// recon: MakeBlkQueen (src/simulation/world_generation.c)
// recon: MakeRedQueen (src/simulation/world_generation.c)
void make_queen(Game& g, Side side, i16 x, i16 y, i16 dir) {
    auto& colony = side == Side::black ? g.black : g.red;
    const i16 d = dir ^ 4;
    dig_tile(g, side, x, y);
    dig_tile(g, side, x + g.tables.dx[d], y + g.tables.dy[d]);
    dig_tile(g, side, x + 2 * g.tables.dx[d], y + 2 * g.tables.dy[d]);
    const i16 head = side == Side::black ? i16{0x60} : i16{0xe0};
    add_nest_ant(colony.nest, x, y, dir + head, ant_ids::queen_mode, 0);
    add_nest_ant(colony.nest, x + g.tables.dx[d], y + g.tables.dy[d], dir + head + 8,
                 ant_ids::queen_mode, 0);
    ++colony.queens;  // Even if a full list refused either append.
}

// recon: PlaceBlackQueen (src/simulation/world_generation.c)
void place_black_queen(Game& g) {
    i16 x, y, count, wobble;

    count = g.sim.rand4() + 7;
    wobble = 0;
    x = 0x20;
    for (y = 1; y < count; y++) {
        dig_tile(g, Side::black, x, y);
        if (g.sim.rand2() == 0) wobble = g.sim.below(3) - 1;
        if (wobble + x >= 8 && wobble + x <= 0x38) x += wobble;
    }
    for (count = 0; count < 2; count++) {
        dig_tile(g, Side::black, x, y);
        x++;
        y++;
    }
    dig_tile(g, Side::black, x, y);
    g.black.last_egg[0] = x;
    g.black.last_egg[1] = y;
    g.player.reborn_x = x;
    g.player.reborn_y = y;
    make_queen(g, Side::black, x + 2, y, 2);
}

// recon: PlaceRedQueen (src/simulation/world_generation.c)
void place_red_queen(Game& g) {
    i16 x, y, count, wobble;

    count = g.sim.rand4() + 7;
    x = 0x20;
    for (y = 1; y < count; y++) {
        dig_tile(g, Side::red, x, y);
        wobble = g.sim.below(3) - 1;
        if (wobble + x >= 8 && wobble + x <= 0x38) x += wobble;
    }
    for (count = 0; count < 2; count++) {
        dig_tile(g, Side::red, x, y);
        x++;
        y++;
    }
    dig_tile(g, Side::red, x, y);
    g.red.last_egg[0] = x;
    g.red.last_egg[1] = y;
    make_queen(g, Side::red, x + 2, y, 2);
}

// recon: InitYelloAnt (src/simulation/world_generation.c)
void init_yellow_ant(Game& g) {
    g.player.sprite_base = 0;
    g.player.egg_carried = 0xfd;
    if (g.player.drop_alarm != 0) {
        g.player.drop_alarm = 0;
        g.view.scent_layer = -1;
    }
    set_player_health(g, 100);

    if (g.type != game_type::experimental) {
        g.player.color = 0;
        g.player.mode = 0;
        if (g.type != game_type::full || g.player.nest_started != 0) {
            set_player_life(g, 2, g.player.reborn_x, g.player.reborn_y, 0x10, 2, 0xff);
        } else {
            i16 x, y;

            x = 0x40;
            y = 0x20;
            {
                i16 col, count, tries;

                for (tries = 0; tries < 100; tries++) {
                    // Each subtraction evaluates the right-hand draw first.
                    const i16 first_x = g.sim.rand16();
                    count = g.sim.rand16() - first_x + 0x20;
                    const i16 first_y = g.sim.rand8();
                    col = g.sim.rand8() - first_y + 0x20;
                    if (g.surface.terrain[count][col] < 0x10) {
                        x = count;
                        y = col;
                        break;
                    }
                }
            }
            set_player_life(g, 1, x, y, 0x40, 2, 0xff);
        }
    } else {
        g.player.plane = 1;
        g.player.color = 0;
        g.player.mode = 2;
        g.player.x = 0x40;
        g.player.y = 0x20;
        g.player.type = 0x10;
    }
    reset_yellow_vars(g, g.player.plane, g.player.x, g.player.y);
}

// recon: fracSIN (src/simulation/world_generation.c)
i16 frac_sin(const Game& g, i16 angle) {
    i16 index;
    i16 value;

    index = angle & 0x7f;
    if (index > 0x3f) index = 0x80 - index;

    if (index == 0x40)
        value = 0x7fff;
    else {
        index &= 0x3f;
        if (!g.sine[index]) throw Fault("fracSIN: missing sine_quadrant_resource (1000/kind 9)");
        value = *g.sine[index];
    }
    if ((angle & 0xff) > 0x7f) value = -value;

    return value;
}

// recon: fracCOS (src/simulation/world_generation.c)
i16 frac_cos(const Game& g, i16 angle) { return frac_sin(g, angle + 0x40); }

// recon: AddFood (src/simulation/world_generation.c)
void add_food(Game& g, i16 count, i16 sound) {
    i16 x, y, angle, r, i, radius, cx, cy;

    if (sound == 1) effect(g, "myBeginSound", {32, 0, 0x7e});
    if (count < 0) {
        cx = 0x40;
        cy = g.sim.below(0x30) + 8;
        count = 200;
    } else {
        cx = g.sim.rand128();
        cy = g.sim.rand64();
    }
    g.surface.last_food_drop[0] = cx;
    g.surface.last_food_drop[1] = cy;
    radius = g.sim.rand8() + 5;
    for (i = 0; i < count; i++) {
        angle = g.sim.rand256();
        r = g.sim.below(radius);
        x = i32(r) * frac_cos(g, angle) / i32{0x7fff} + cx;
        y = i32(r) * frac_sin(g, angle) / i32{0x7fff} + cy;
        if (x >= 0 && x <= 0x7f && y >= 0 && y <= 0x3f && g.surface.life[x][y] == 0) {
            angle = g.surface.terrain[x][y];
            if (g.surface.terrain_set != 0) {
                if (angle < 0x18) {
                    if (angle < 4)
                        g.surface.terrain[x][y] = (angle + 6) << 2;
                    else
                        g.surface.terrain[x][y] = ((angle - 8) & 0xfc) + 0x18;
                    g.surface.food++;
                } else if (angle < 0x28 && angle % 4 < 3) {
                    g.surface.terrain[x][y]++;
                    g.surface.food++;
                }
            } else {
                if (angle < 0x18) {
                    g.surface.terrain[x][y] = 0x48;
                    g.surface.food++;
                } else if (angle >= 0x48 && angle < 0x4b) {
                    g.surface.terrain[x][y]++;
                    g.surface.food++;
                }
            }
        }
    }
}

// recon: RandWorld (src/simulation/world_generation.c)
void rand_world(Game& g, u16 seed, i16 black_size, i16 red_size, i16 patch_x, i16 patch_y) {
    i16 count, roll, tries, lim1, lim2, x, n;

    g.sim.seed(seed);
    init_spider(g);
    // Ant lion placement still sees the previous Life grid here.
    make_map(g, patch_x, patch_y);

    black_size += black_size >> 2;
    red_size += red_size >> 2;

    roll = 0;
    for (count = 0; count < 64; count++) {
        for (x = 0; x < 64; x++) {
            g.black.nest.terrain[count][x] = tile_ids::dirt_last;
            g.red.nest.terrain[count][x] = tile_ids::dirt_last;
            g.black.nest.exits[count][x] = roll;
            g.red.nest.exits[count][x] = roll;
            g.black.nest.life[count][x] = roll;
            g.red.nest.life[count][x] = roll;
            g.surface.life[count][x] = roll;
            g.surface.life[count + 64][x] = roll;
        }
    }

    for (count = 0; count < 64; count++) {
        if (g.surface.terrain_set == 0) {
            g.black.nest.terrain[count][0] = g.sim.rand4() + 0x1c;
            g.red.nest.terrain[count][0] = g.sim.rand4() + 0x1c;
        } else {
            if (patch_y > 3)
                g.black.nest.terrain[count][0] = g.sim.below(2) + 0x1c;
            else
                g.black.nest.terrain[count][0] = 0x1e;
            if (patch_y > 3)
                g.red.nest.terrain[count][0] = g.sim.below(2) + 0x1c;
            else
                g.red.nest.terrain[count][0] = 0x1e;
        }
        g.black.nest.exits[count][0] = 0xff;
        g.red.nest.exits[count][0] = 0xff;
    }

    for (count = 0; count < 64; count++) {
        for (x = 0; x < 32; x++) {
            g.surface.reserved_scent[count][x] = 0;
            g.surface.alarm[count][x] = 0;
            g.black.home_scent[count][x] = 0;
            g.black.trail_scent[count][x] = 0;
            g.red.home_scent[count][x] = 0;
            g.red.trail_scent[count][x] = 0;
        }
    }

    tries = 0;
    lim1 = g.sim.below(6) + 7;
    lim2 = 15 - g.sim.rand2();
    n = black_size;
    while (n > 0) {
        n--;
        count = g.sim.min_of_two(0x80);
        x = g.sim.rand64();
        if (g.surface.terrain[count][x] < 0x50) {
            if (g.surface.life[count][x] != 0) {
                tries++;
                if (tries < 50) n++;
            } else {
                roll = g.sim.rand16();
                if (roll < lim1)
                    g.surface.life[count][x] = g.sim.rand8() + 0x10;
                else if (roll < lim2)
                    g.surface.life[count][x] = g.sim.rand8() + 0x30;
                else if (g.sim.rand2())
                    g.surface.life[count][x] = g.sim.rand8() + 0x20;
                else
                    g.surface.life[count][x] = g.sim.rand8() + 0x40;
            }
        }
    }

    tries = 0;
    lim1 = g.sim.below(6) + 7;
    lim2 = 15 - g.sim.rand2();
    n = red_size;
    while (n > 0) {
        n--;
        count = 0x7f - g.sim.min_of_two(0x80);
        x = g.sim.rand64();
        if (g.surface.terrain[count][x] < 0x50) {
            if (g.surface.life[count][x] != 0) {
                tries++;
                if (tries < 50) n++;
            } else {
                roll = g.sim.rand16();
                if (roll < lim1)
                    g.surface.life[count][x] = g.sim.rand8() - 0x70;
                else if (roll < lim2)
                    g.surface.life[count][x] = g.sim.rand8() - 0x50;
                else if (g.sim.rand2())
                    g.surface.life[count][x] = g.sim.rand8() - 0x60;
                else
                    g.surface.life[count][x] = g.sim.rand8() - 0x40;
            }
        }
    }

    for (x = 0; x < 64; x++) {
        g.black.nest.holes[x] = 0;
        g.red.nest.holes[x] = 0;
    }

    if (g.type != game_type::full || black_size >= 1) make_new_hole(g, Side::black, 0x20);
    if (red_size >= 1) make_new_hole(g, Side::red, 0x20);

    g.red.nest.total_y = 0;
    g.red.nest.total_x = 0;
    g.black.nest.total_y = 0;
    g.black.nest.total_x = 0;
    // The entrance digs precede the counted nest expansion.
    g.black.nest.dug = 0;
    g.red.nest.dug = 0;
    g.red.nest.center_y = 0;
    g.red.nest.center_x = 0;
    g.black.nest.center_y = 0;
    g.black.nest.center_x = 0;
    g.water_table = 0x40;

    if (black_size > 1) dig_out_nest(g, Side::black, black_size << 4);
    if (red_size > 1) dig_out_nest(g, Side::red, red_size << 4);

    build_surface_list(g);
    clear_nest_list(g.black.nest);
    clear_nest_list(g.red.nest);

    g.black.queens = 0;
    g.red.queens = 0;
    g.black.last_egg[0] = -1;
    g.black.last_egg[1] = -1;
    g.red.last_egg[0] = -1;
    g.red.last_egg[1] = -1;

    if (red_size > 0) place_red_queen(g);
    if (black_size > 0) place_black_queen(g);
    init_yellow_ant(g);

    g.black.food = 0;
    g.red.food = 0;
    g.surface.food = 0;
    if (g.type != game_type::experimental) add_food(g, -1);

    g.black.health = 100;
    g.red.health = 100;

    g.view.message_delay = 0;
    g.black.lost = 0;
    g.red.lost = 0;
    g.clocks.cycle = 0;

    clear_history(g, 0);
    count_ants(g);

    effect(g, "InvalEuMap", {0, 0, g.view.edit_columns, g.view.edit_rows});
    g.view.origin[0] = 0x40;
    g.view.surface[0] = 0x40;
    g.view.origin[1] = 0x20;
    g.view.surface[1] = 0x20;
    g.view.black[0] = 0x20;
    g.view.red[0] = 0x20;
    g.view.black[1] = 1;
    g.view.red[1] = 1;
}

}  // namespace simant
