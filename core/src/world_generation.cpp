#include "simant/world_generation.hpp"
#include "simant/step.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/ant_lists.hpp"
#include "simant/creatures.hpp"
#include "simant/spider.hpp"
#include "simant/digging.hpp"
#include "simant/life_tiles.hpp"
#include "simant/map_patches.hpp"

namespace simant {

// recon: MakeBlkQueen (src/simulation/world_generation.c)
// recon: MakeRedQueen (src/simulation/world_generation.c)
void make_queen(Simulation& g, Side side, i16 x, i16 y, i16 dir) {
    auto& colony = side == Side::black ? g.black : g.red;
    const i16 d = dir ^ 4;
    dig_tile(g, side, x, y);
    dig_tile(g, side, x + g.tables.dx[d], y + g.tables.dy[d]);
    dig_tile(g, side, x + 2 * g.tables.dx[d], y + 2 * g.tables.dy[d]);
    const i16 head = side == Side::black ? i16{0x60} : i16{0xe0};
    auto append = [&](i16 column, i16 row, i16 type) {
        u8* spill = nullptr;
        if (column > 63) spill = &nest_life_byte(g, side, column, row);
        if (spill && side == Side::red && colony.nest.ants.end < ant_ids::nest_limit)
            track_queen_stamp(g.surface, column, row, type);
        append_nest_slot(g, colony.nest, column, row, type, ant_ids::queen_mode, 0, spill);
        if (spill && side == Side::red)
            identity::refresh(g, identity::surface, 64 * (column - 64) + row, Cause::stale_record);
    };
    const auto first = colony.nest.ants.end;
    append(x, y, dir + head);
    append(x + g.tables.dx[d], y + g.tables.dy[d], dir + head + 8);
    identity::link(g, identity::plane(g, colony.nest), first, first + 1);
    ++colony.queens;  // Even if a full list refused either append.
}

// recon: PlaceBlackQueen (src/simulation/world_generation.c)
void place_black_queen(Simulation& g) {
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
void place_red_queen(Simulation& g) {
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
void init_yellow_ant(Simulation& g) {
    g.player.sprite_base = 0;
    g.player.egg_carried = 0xfd;
    if (g.player.drop_alarm != 0) {
        g.player.drop_alarm = 0;
        g.clear_scent_layer();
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
    identity::control(g, {}, Cause::generation);
}

// recon: fracSIN (src/simulation/world_generation.c)
i16 frac_sin(const Simulation& g, i16 angle) {
    i16 index;
    i16 value;

    index = angle & 0x7f;
    if (index > 0x3f) index = 0x80 - index;

    if (index == 0x40)
        value = 0x7fff;
    else {
        index &= 0x3f;
        // stop: invalid
        if (!g.sine[index]) throw Fault("fracSIN: missing sine_quadrant_resource (1000/kind 9)");
        value = *g.sine[index];
    }
    if ((angle & 0xff) > 0x7f) value = -value;

    return value;
}

// recon: fracCOS (src/simulation/world_generation.c)
i16 frac_cos(const Simulation& g, i16 angle) { return frac_sin(g, angle + 0x40); }

// recon: AddFood (src/simulation/world_generation.c)
void add_food(Simulation& g, i16 count, i16 sound) {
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
void rand_world(Simulation& g, u16 seed, i16 black_size, i16 red_size, i16 patch_x, i16 patch_y) {
    i16 count, roll, tries, lim1, lim2, x, n;

    if (g.rules().nonzero_yard_seed && !seed && (patch_x << 4) + patch_y > 0x25) seed = 1;
    identity::regenerate(g, patch_x, patch_y);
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
                identity::seed(g, count, x, Cause::generation);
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
                identity::seed(g, count, x, Cause::generation);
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
    clear_nest_list(g, g.black.nest);
    clear_nest_list(g, g.red.nest);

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

    g.clear_message_delay();
    g.black.lost = 0;
    g.red.lost = 0;
    g.clocks.cycle = 0;

    clear_history(g, 0);
    count_ants(g);

    g.reset_patch();
}

// recon: InitSimYard (src/simulation/yard.c)
void init_sim_yard(Simulation& g) {
    g.yard.boy_message_count = 0;
    g.yard.boy_x = 0xb4;
    g.yard.boy_y = 0x49;
    g.yard.boy_turn_count = 0xc;
    g.yard.boy_wait = 0x14;
    g.yard.bird_delay = 0;
    g.yard.cat_delay = 0;
    g.yard.dog_x = 0xfa;
    g.yard.dog_y = 0x96;
    g.yard.boy_direction = 2;
    g.yard.dog_turn_count = 2;
    g.yard.boy_message = 0;
    g.yard.boy_patch_x = 0;
    g.yard.boy_patch_y = 0;
    g.yard.boy_frame = 0;
    g.yard.boy_here = 0;
    g.yard.boy_stand_count = 0;
    g.yard.node_count = 0;
    g.yard.node_number = 0;
    g.yard.bird_on = 0;
    g.yard.cat_cycle = 0;
    g.yard.cat_frame = 0;
    g.yard.cat_on = 0;
    g.yard.dog_frame = 0;
    g.yard.dog_direction = 0;
    g.yard.foot_here = 0;
    g.yard.foot_toggle = 0;
    g.yard.foot_x = 0;
    g.yard.foot_y = 0;
    g.yard.mow_x = 0;
    g.yard.mow_y = 0;
    g.yard.mowing = 0;
    g.yard.rain = 0;
    g.black.swarm_delay = 0;
    g.red.swarm_delay = 0;
    g.yard.bird_frame = 1;
    g.black.previous_colonies = 1;
    g.red.previous_colonies = 1;
    g.yard.boy_message_offset = -1;
    g.clocks.yard_cycle = -1;
    identity::reset(g, identity::boy, identity::bird, Cause::generation);
    identity::refresh(g, identity::boy, 0, Cause::generation);
    identity::refresh(g, identity::dog, 0, Cause::generation);
}

// recon: ClrArrays (src/simulation/world_generation.c)
void clear_arrays(Simulation& g) {
    identity::reset(g, identity::player, identity::bird, Cause::generation);
    g.surface.displaced = {};
    i16 x, y, v;

    v = 0;
    for (x = 0; x < 128; x++) {
        for (y = 0; y < 64; y++) {
            g.surface.terrain[x][y] = v;
            g.surface.life[x][y] = v;
        }
    }
    for (x = 0; x < 64; x++) {
        for (y = 0; y < 64; y++) {
            g.black.nest.terrain[x][y] = v;
            g.red.nest.terrain[x][y] = v;
            g.black.nest.exits[x][y] = v;
            g.red.nest.exits[x][y] = v;
            g.black.nest.life[x][y] = v;
            g.red.nest.life[x][y] = v;
        }
    }
    for (x = 0; x < 64; x++) {
        for (y = 0; y < 32; y++) {
            g.surface.reserved_scent[x][y] = v;
            g.surface.alarm[x][y] = v;
            g.black.home_scent[x][y] = v;
            g.black.trail_scent[x][y] = v;
            g.red.home_scent[x][y] = v;
            g.red.trail_scent[x][y] = v;
        }
    }
    for (y = 0; y < ant_ids::surface_limit; y++) {
        g.surface.ants.type[y] = v;
        g.surface.ants.mode[y] = v;
        g.surface.ants.status[y] = v;
    }
    for (y = 0; y < ant_ids::nest_limit; y++) {
        g.black.nest.ants.type[y] = v;
        g.black.nest.ants.mode[y] = v;
        g.black.nest.ants.status[y] = v;
        g.red.nest.ants.type[y] = v;
        g.red.nest.ants.mode[y] = v;
        g.red.nest.ants.status[y] = v;
    }
    for (x = 0; x < 12; x++) {
        for (y = 0; y < 16; y++) {
            g.yard.black[x][y] = v;
            g.yard.red[x][y] = v;
        }
    }
}

// recon: ClearHistory (src/ui/history_window.c)
void clear_history(Simulation& g, i16 fresh) {
    i16 i;

    for (i = 0; i < 64; i++) {
        g.history.black_population[i] = 0;
        g.history.red_population[i] = 0;
        g.history.black_food[i] = 0;
        g.history.red_food[i] = 0;
        g.history.black_health[i] = 0;
        g.history.red_health[i] = 0;
        g.history.surface_food[i] = 0;
        g.history.expired[i] = 0;
        g.history.eaten[i] = 0;
        g.history.killed[i] = 0;
    }
    if (fresh == 1) {
        // effect: rule score-dialog
        g.history.score = 0;
        g.black.colonies_started = 1;
        g.red.colonies_started = 1;
        g.black.colonies_killed = 0;
        g.red.colonies_killed = 0;
    }
    g.history.start = 0x3f;
    g.history.count = 0;
    g.black.eaten = 0;
    g.black.expired = 0;
    g.black.killed = 0;
    g.red.eaten = 0;
    g.red.expired = 0;
    g.red.killed = 0;
    g.history.eggs_laid = 0;
    g.history.eggs_died = 0;
}

// recon: cvtLevels2IdealCaste (src/ui/colony_controls.c)
void convert_ideal_caste(Controls& controls) {
    const auto& levels = controls.caste.levels;
    auto& ideal = controls.ideal_caste;
    ideal[0] = (u32{100} * levels[1] + 0x3fff) / 0xffff;
    ideal[1] = (u32{100} * levels[2] + 0x3fff) / 0xffff;
    ideal[2] = (u32{50} * levels[0] + 0x3fff) / 0xffff;
    ideal[3] = (u32{50} * levels[0] + 0x3fff) / 0xffff;
}

// recon: initControls (src/ui/colony_controls.c)
void init_controls(Simulation& g) {
    g.init_control_geometry();
    auto& activity = g.controls.activity;
    auto& caste = g.controls.caste;
    activity.automatic = 1;
    caste.automatic = 1;
    activity.show_percent = 1;
    caste.show_percent = 1;
    activity.button = -1;
    caste.button = -1;
    for (i16 i = 0; i < 3; ++i) {
        activity.levels[i] = activity.defaults[i];
        activity.presets[0][i] = activity.defaults[i];
        caste.levels[i] = caste.defaults[i];
        caste.presets[0][i] = caste.defaults[i];
    }
    g.on_controls_ready();
    convert_ideal_caste(g.controls);
}

// recon: RandYard (src/simulation/world_generation.c)
void rand_yard(Simulation& g) {
    i16 i;

    clear_arrays(g);
    clear_history(g, 1);
    init_controls(g);

    g.yard.patch[0] = 11;
    g.yard.patch[1] = 8;

    init_sim_yard(g);

    g.controls.tool = game_tool::normal;
    g.yard.house_colonies = 0;
    g.forced_attacks = 0;
    g.black_won = 0;
    g.over = 0;
    g.yard.for_sale = 0;
    g.controls.always_healthy = 0;
    g.controls.never_hungry = 0;
    g.controls.invincible = 0;
    g.clocks.game_time = 0;

    g.yard.selected = g.yard.patch;
    g.lesson_threshold = 0;
    g.reset_yard();

    for (i = 0; i < 192; i++)
        g.yard.seeds[i / 12][i % 12] = (g.runtime.below(0x7fff) - u16{0xc000}) & 0x7fff;

    g.player.nest_started = g.type == game_type::full ? i16{0} : i16{1};
    const u16 seed = g.yard.seeds[g.yard.patch[1]][g.yard.patch[0]];
    rand_world(g, seed, g.player.nest_started, 1, g.yard.patch[0], g.yard.patch[1]);

    g.locate_player();
}

namespace {

// recon: AddBlackAnts (src/simulation/world_generation.c)
// recon: AddRedAnts (src/simulation/world_generation.c)
void add_ants(Simulation& g, Side side, i16 count) {
    const bool red = side == Side::red;
    const i16 start = red ? i16{127} : i16{0};
    const i16 step = red ? i16{-1} : i16{1};
    for (i16 x = start; red ? x >= 64 : x < 64; x += step) {
        for (i16 y = 16; y < 48; ++y) {
            if (g.surface.terrain[x][y] < 0x50 && !g.surface.life[x][y]) {
                i16 base, kind;
                if (g.sim.below(10) < 4) {
                    base = 0x30;
                    kind = 2;
                } else {
                    base = 0x10;
                    kind = 4;
                }
                const i16 type = g.sim.rand8() + base + (red ? i16{0x80} : i16{0});
                g.surface.life[x][y] = type;
                identity::seed(g, x, y, Cause::placement);
                add_surface_ant(g, x, y, type, kind, 0);
                if (--count <= 0) return;
                if (g.surface.ants.end >= ant_ids::surface_limit) return;
            }
        }
    }
}

}  // namespace

// recon: AddBlackAnts (src/simulation/world_generation.c)
void add_black_ants(Simulation& g, i16 count) { add_ants(g, Side::black, count); }

// recon: AddRedAnts (src/simulation/world_generation.c)
void add_red_ants(Simulation& g, i16 count) { add_ants(g, Side::red, count); }

// recon: GrabMap (src/simulation/world_generation.c)
i16 grab_map(const Simulation& g, i16 x, i16 y) {
    if (x > 127) x = 0;
    else if (x < 0) x = 127;
    if (y > 63) y = 0;
    else if (y < 0) y = 63;
    return g.surface.terrain[x][y];
}

// recon: NewGame (src/startup/game_session.c)
void generate_game(Simulation& g, i16 type) {
    if (type < game_type::tutorial || type > game_type::experimental)
        // stop: invalid
        throw Fault("NewGame: unsupported scenario");

    g.dirty = 0;
    g.type = type;
    if (g.rules().automatic_queens) g.controls.lay_down_queen = 1;
    if (g.controls.tool == game_tool::life_transfer)
        end_life_transfer_mode(g);
    else if (g.controls.tool == game_tool::spider_target)
        end_target_mode(g);
    g.on_default_prompt();
    g.just_transferred = 1;
    g.black.stored_queens = 0;
    rand_yard(g);
    g.on_new_player(true);
    if (g.type == game_type::tutorial) {
        g.lesson = 1;
        g.lesson_given = 0;
    }
}

// recon: GenerateTutorial (src/simulation/world_generation.c)
void generate_tutorial(Simulation& g, StepInput action) {
    g.type = game_type::quick;
    rand_yard(g);
    add_black_ants(g, 32);
    add_red_ants(g, 32);
    full_count(g, action);
    g.type = game_type::full;
    g.on_new_player(false);
    for (i16 i = 0; i < 30; ++i) {
        const i16 x = g.tables.tutorial_x[i], y = g.tables.tutorial_y[i];
        g.yard.black[x][y] = g.tables.tutorial_black[i] << 5;
        g.yard.red[x][y] = g.tables.tutorial_red[i] << 5;
    }
}

// recon: GetRRandSeed (src/simulation/random.c)
u32 get_runtime_seed(u32 sample) { return sample; }

// recon: SetRRandSeed (src/simulation/random.c)
// The original entry returns immediately, without touching either stream.
void set_runtime_seed() {}

// recon: SeedSRand (src/simulation/random.c)
void seed_sim(Simulation& g, u32 tick) {
    g.sim.seed(u16(tick) ^ 0x3751);
}

// recon: SeedRRand (src/simulation/random.c)
void warm_runtime(Simulation& g, std::optional<u32> tick) {
    i16 count = g.sim.rand128();
    if (!tick) tick = u32::wrap(reply(g, "TickCount"));
    g.runtime.seed(u16(*tick));
    for (i16 i = 0; i < count; i++) g.runtime.rand();
}

// recon: SeedRRand (src/simulation/random.c)
void seed_runtime(Simulation& g, u32 sim_tick, u32 runtime_tick) {
    seed_sim(g, sim_tick);
    warm_runtime(g, runtime_tick);
}

}  // namespace simant
