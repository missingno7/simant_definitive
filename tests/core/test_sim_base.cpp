#include "simant/world_generation.hpp"
#include "simant/step.hpp"
#include "check.hpp"
#include "simant/ant_lists.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/pheromones.hpp"

using namespace simant;

// ant-model/fields.json: end includes tombstones. Compaction is stable,
// copies all five bytes, and never clears the inactive tail or rebuilds Life.
static void lists() {
    Simulation g;
    auto& a = g.surface.ants;
    add_surface_ant(g, 9, 8, 16, 2, 67);
    add_surface_ant(g, 9, 8, 145, 7, 42);
    add_surface_ant(g, 3, 5, 68, 14, 11);
    CHECK(find_surface_ant(g, 9, 8) == 1);
    a.type[1] = 0;
    CHECK(a.end == 3 && find_surface_ant(g, 9, 8) == 0);
    CHECK(find_ant_index(g, 1, 9, 8, 0) == 1);
    compact_surface_list(g);
    CHECK(a.end == 2 && a.type[0] == 16);
    for (i16 i = 1; i <= 2; ++i) {
        CHECK(a.x[i] == 3 && a.y[i] == 5 && a.type[i] == 68);
        CHECK(a.mode[i] == 14 && a.status[i] == 11);
    }
    CHECK(g.surface.life[9][8] == 145);
    remove_surface_ant(g, 1);
    CHECK(g.surface.life[3][5] == 0 && a.end == 1);
    CHECK(get_from_surface_list(g, 0) == 0 && a.end == 1);
    CHECK_FAULT(remove_surface_ant(g, a.end));

    // ExitHole writes the extra unsaved slot before checking capacity.
    a.end = ant_ids::surface_limit;
    a.type.fill(16);
    CHECK(exit_from_nest(g, 10, 10, 144, 6, 33, -1) == 1);
    CHECK(a.end == 1000 && a.type[1000] == 144 && a.status[1000] == 33);
    CHECK(a.x[1000] == 10 && a.y[1000] == 9 && g.surface.life[10][9] == 0);
    add_surface_ant(g, 3, 4, 17, 2, 23);
    CHECK(a.type[1000] == 144 && g.surface.life[3][4] == 0);
}

// ant-model/fields.json: low bits are egg age, bit seven is colony.
// Life can disagree with the list, especially under the player marker.
static void eggs() {
    Simulation g;
    for (i16 t = 0; t <= 255; ++t) {
        const i16 age = t & 0x7f;
        CHECK(bool(is_this_egg(t)) == (age >= 1 && age <= 7));
    }
    i16 index;
    g.black.nest.life[4][5] = 0x83;
    CHECK(find_egg_at(g, index, 2, 4, 5) == 0x83 && index == -1);
    add_nest_ant(g, g.black.nest, 4, 5, 0x85, 8, 0);
    set_player_life(g, 2, 4, 5, 16, 3, 255);
    CHECK(find_egg_at(g, index, 2, 4, 5) == 0x85 && index == 0);
    g.player.health = 10;
    CHECK(pickup_player_egg(g, 2, 4, 5) == 1);
    CHECK(g.player.egg_carried == 0x85 && g.player.type == 8);
    CHECK(g.black.nest.ants.type[0] == 0 && g.black.nest.ants.end == 1);
    CHECK(g.black.nest.life[4][5] == 255);
}

// world-model/state-machines.json: water row changes and the distinct
// FloodNestB bulk mapping. Drown changes only mode for castes 1..11.
static void water() {
    Simulation g;
    auto& b = g.black.nest;
    auto& r = g.red.nest;
    for (i16 caste = 0; caste < 16; ++caste) {
        add_nest_ant(g, b, caste, 3, (caste << 3) | 1, 2, 41);
        add_nest_ant(g, r, caste, 3, (caste << 3) | 0x81, 2, 41);
        r.terrain[caste][3] = 0x2e;
    }
    add_water(g, 3);
    for (i16 i = 0; i < 16; ++i) {
        const i16 mode = i > 0 && i < 12 ? i16{17} : i16{2};
        CHECK(b.ants.mode[i] == mode && r.ants.mode[i] == mode);
        CHECK(b.ants.status[i] == 41 && r.ants.status[i] == 41);
        CHECK(b.life[i][3] == b.ants.type[i] && r.life[i][3] == r.ants.type[i]);
        CHECK(b.terrain[i][3] == 0x4e && r.terrain[i][3] == 0x2e + 0x2f);
    }
    g.sim = SimRng(0xabcd);
    auto draws = g.sim;
    drop_water(g, 3);
    for (i16 i = 0; i < 64; ++i) {
        CHECK(b.terrain[i][3] == draws.below(8));
        if (i < 16)
            CHECK(r.terrain[i][3] == 0x2e);
        else
            CHECK(r.terrain[i][3] == draws.below(8));
    }
    CHECK(g.sim == draws);
    b.terrain[3][4] = 0x2d;
    b.terrain[3][5] = 0x2e;
    flood_black_nest(g);
    CHECK(b.terrain[3][2] == 0 && b.terrain[3][3] == 0x50);
    CHECK(b.terrain[3][4] == 0x2d + 0x31 && b.terrain[3][5] == 0x2e);
    CHECK(r.terrain[3][3] == 0x2e && g.sim == draws);

    auto runtime = g.runtime;
    for (i16 i = 0; i < 200; ++i) runtime.rand();
    init_water(g);
    CHECK(g.runtime == runtime && g.sim == draws);
}

// world-model/fields.json: deposits use tile coordinates, GetSmellT
// uses scent coordinates. AlarmHere alone caps at 200.
static void scents() {
    Simulation g;
    jam_scent(g, Scent::red_trail, 7, 5, 9);
    jam_scent(g, Scent::red_trail, 6, 4, 7);
    CHECK(get_smell_t(g, 2, 2, 2, 1) == 9);
    CHECK(get_smell_t(g, 2, 2, 2, 0) == 0);
    CHECK(get_smell_t(g, 0, 0, 7, 1) == 0);
    decay_red_trail(g);
    CHECK(g.red.trail_scent[3][2] == 5);
    decay_red_trail(g);
    CHECK(g.red.trail_scent[3][2] == 0);
    alarm_here(g, 1, 0, 249);
    CHECK(g.surface.alarm[0][0] == 200);
    alarm_here2(g, 0, 1, 240);
    CHECK(g.surface.alarm[0][0] == 240);
    g.surface.alarm[30][15] = 16;
    smooth_alarm(g);
    // Off-grid neighbours contribute zero. Only cardinal neighbours
    // see a contribution, and a computed value of exactly 8 is lost.
    CHECK(g.surface.alarm_snapshot[0][0] == 240);
    CHECK(g.surface.alarm[0][0] == 120);
    CHECK(g.surface.alarm[0][1] == 30 && g.surface.alarm[1][0] == 30);
    CHECK(g.surface.alarm[1][1] == 0 && g.surface.alarm[30][15] == 0);
    g.black.nest.holes[9] = 17;
    fill_holes(g, g.black);
    CHECK(g.black.home_scent[8][4] == 255);
    g.surface.terrain[17][9] = 0x51;
    fill_holes(g, g.black);
    CHECK(g.black.home_scent[8][4] == 0 && g.black.nest.holes[9] == 17);
}

static void entrances_and_food() {
    Simulation g;
    g.surface.terrain_set = 1;
    CHECK(dig_my_new_hole(g, 127, 6) == 1);
    CHECK(g.surface.terrain[127][6] == 0 && g.red.nest.holes[6] == 0);
    CHECK(dig_my_new_hole(g, 64, 6) == 1);
    CHECK(g.surface.terrain[64][6] == 0x59 && g.red.nest.holes[6] == 64);
    CHECK(g.red.nest.last_exit[0] == 6 && g.red.nest.last_exit[1] == 0);
    g.surface.terrain[4][6] = 0x28;
    g.surface.drop_direction = 3; // unsigned 0xff steps out of range
    CHECK(drop_surface_food(g, 4, 6) == 1 && g.surface.food == 0);
    CHECK(g.surface.terrain[3][6] == 0);
    g.surface.drop_direction = 1;
    CHECK(drop_surface_food(g, 4, 6) == 1 && g.surface.food == 1);
    CHECK(g.surface.terrain[5][6] == 0x18);
    pickup_surface_food(g, 5, 6);
    CHECK(g.surface.terrain[5][6] == 0 && g.surface.food == 0);
}

static void logical_inputs() {
    Simulation g;
    seed_sim(g, 0x12343751);
    CHECK(g.sim.state() == 0);
    seed_runtime(g, 0x3751, 0x1234abcd);
    CHECK(g.runtime.state() == 0xabcd);
    g.controls.tool = game_tool::normal;
    target_ant(g);
    CHECK(g.clocks.paused == 1);
    target_ant(g);
    CHECK(g.clocks.paused == 0);
}

int main() {
    lists();
    eggs();
    water();
    scents();
    entrances_and_food();
    logical_inputs();
    return simant_test::result();
}
