#include "hash.hpp"
#include "simant/step.hpp"
#include <cstdint>

#include "check.hpp"
#include "simant/ant_lists.hpp"
#include "simant/creatures.hpp"
#include "simant/life_tiles.hpp"
#include "simant/digging.hpp"
#include "simant/map_patches.hpp"
#include "simant/world_generation.hpp"

using namespace simant;

// Controlled lookup inputs for tests of state transitions. No original resource
// is distributed. The DOS comparisons below use Experimental (no food drop).
static void supply_samples(Simulation& g) {
    for (i16 i = 0; i < 64; ++i)
        g.sine[i] = i * 512;
}

static void check_equal(const Simulation& a, const Simulation& b) {
    CHECK(detail::continuation_hash(a) ==
          detail::continuation_hash(b));
}

static void fresh_game(i16 type) {
    Simulation g;
    supply_samples(g);
    CHECK(g.clocks.speed == 1 && g.player.warn_health == 30 && g.warn_black_health == 30);
    g.runtime = RuntimeRng(424242);
    g.sim = SimRng(0xbeef);
    g.dirty = 1;
    g.lesson = 6;
    g.lesson_given = 1;
    g.controls.tool = 10;
    g.controls.saved_pause = 1;
    g.black.stored_queens = 7;
    g.clocks.game_time = 77;
    g.clocks.cycle = 42;
    g.history.score = 123;
    Simulation replay = g;
    replay.sim = SimRng(0);
    generate_game(g, type);
    generate_game(replay, type);
    check_equal(g, replay);

    CHECK(g.yard.patch[0] == 11 && g.yard.patch[1] == 8);
    CHECK(g.yard.selected == g.yard.patch);
    RuntimeRng expected(424242);
    for (const auto& row : g.yard.seeds) {
        for (i16 seed : row) {
            CHECK(seed == ((expected.below(32767) - u16{0xc000}) & 0x7fff));
        }
    }
    CHECK(g.runtime == expected);
    // Re-enter directly with the selected word, independent of RandYard.
    Simulation patch;
    supply_samples(patch);
    patch.type = type;
    patch.player.nest_started = type == game_type::full ? i16{0} : i16{1};
    patch.just_transferred = 1;
    rand_world(patch, g.yard.seeds[8][11], patch.player.nest_started, 1, 11, 8);
    CHECK(patch.sim == g.sim);
    CHECK(patch.surface.terrain == g.surface.terrain);
    CHECK(patch.black.nest.terrain == g.black.nest.terrain);
    CHECK(patch.red.nest.terrain == g.red.nest.terrain);
    CHECK(patch.runtime == RuntimeRng{});

    CHECK(g.type == type && !g.dirty && !g.just_transferred && !g.over);
    CHECK(g.clocks.paused == 1 && g.controls.tool == -1);
    CHECK(g.clocks.game_time == 0 && g.clocks.cycle == 0 && g.clocks.yard_cycle == -1);
    CHECK(g.history.score == 0 && g.history.start == 63 && g.history.count == 0);
    CHECK(g.black.colonies_started == 1 && g.red.colonies_started == 1);
    CHECK(g.controls.activity.levels[0] == 0x9999);
    CHECK(g.controls.caste.levels[2] == 0x6666);
    CHECK(g.controls.ideal_caste[0] == 60 && g.controls.ideal_caste[1] == 40);
    CHECK(g.water_table == 64 && g.black.health == 100 && g.red.health == 100);
    CHECK(g.black.stored_queens == 0);
    CHECK(g.red.queens == 1 && g.red.nest.ants.end == 2);
    CHECK(g.red.nest.ants.type[0] == 0xe2 && g.red.nest.ants.type[1] == 0xea);
    CHECK(g.red.castes[5] == 1 && g.red.adults >= 1);
    CHECK(g.surface.ants.end <= (type == game_type::full ? i16{1} : i16{2}));

    const Player& p = g.player;
    CHECK(p.health == 100 && p.egg_carried == 0xfd && p.color == 0);
    CHECK(p.plane == p.goal_plane && p.x == p.goal_x && p.y == p.goal_y);
    CHECK(p.crazy_count == -2 && p.command == 0);
    if (type == game_type::tutorial) {
        CHECK(g.lesson == 1 && g.lesson_given == 0);
        CHECK(!g.creatures.spider.enabled);
    } else {
        CHECK(g.creatures.spider.enabled == 1);
    }
    if (type == game_type::full) {
        CHECK(!p.nest_started && g.black.queens == 0 && g.black.nest.ants.end == 0);
        CHECK(p.type == 0x40 && p.plane == 1);
        CHECK(g.black.last_egg[0] == -1 && g.black.last_egg[1] == -1);
        CHECK(g.black.castes[4] == 1 && g.black.adults == 1);
    } else {
        CHECK(p.nest_started == 1 && g.black.queens == 1 && g.black.nest.ants.end == 2);
        CHECK(g.black.nest.ants.type[0] == 0x62 && g.black.nest.ants.type[1] == 0x6a);
        CHECK(p.type == 0x10 && g.black.castes[5] == 1);
        if (type == game_type::experimental) {
            CHECK(p.mode == 2 && p.plane == 1 && p.x == 64 && p.y == 32);
            CHECK(g.surface.food == 0 && !is_yellow_ant(get_life(g, 1, 64, 32)));
        } else {
            CHECK(p.plane == 2 && p.x == p.reborn_x && p.y == p.reborn_y);
            CHECK(p.x == g.black.last_egg[0] && p.y == g.black.last_egg[1]);
        }
    }
    if (type != game_type::experimental) {
        CHECK(p.mode == 0 && p.direction == 2);
        CHECK(get_life(g, p.plane, p.x, p.y) == 0xff);
        CHECK(g.surface.last_food_drop[0] == 64);
        CHECK(g.surface.last_food_drop[1] >= 8 && g.surface.last_food_drop[1] <= 55);
    }
}

// Experimental RandWorld, captured independently with simant_recon tools/behavior.py
// Machine on SIMANT.EXE SHA-256 aa0596c6766322a8229ee3c36e57048c92adc82d50fbe2ef37afb8b85fcf4f11.
// Clean grids, yard terrain, transfer and nest-started flags set. Suppress only
// cache invalidation and replace the terrain loader with its set assignment.
// FNV-1a over the original bytes in the order below, plus final S.
static void original_patch(u16 seed, i16 black, i16 red, i16 x, i16 y, u16 final_s,
                           std::uint32_t expected_hash) {
    Simulation g;
    g.type = game_type::experimental;
    g.just_transferred = 1;
    g.player.nest_started = 1;
    rand_world(g, seed, black, red, x, y);
    std::uint32_t hash = 2166136261u;
    auto mix = [&](const auto& grid) {
        for (const auto& column : grid)
            for (u8 value : column) {
                hash ^= value.raw();
                hash *= 16777619u;
            }
    };
    mix(g.surface.terrain);
    mix(g.black.nest.terrain);
    mix(g.red.nest.terrain);
    mix(g.surface.life);
    mix(g.black.nest.life);
    mix(g.red.nest.life);
    mix(g.black.nest.exits);
    mix(g.red.nest.exits);
    CHECK(hash == expected_hash);
    CHECK(g.sim.state() == final_s);
}

static void patch_transfer() {
    Simulation g;
    generate_game(g, game_type::experimental);
    g.clocks.game_time = 400;
    g.clocks.yard_cycle = 15;
    g.clocks.cycle = 7;
    g.history.score = 333;
    g.history.count = 8;
    g.black.home_scent[0][31] = 9;
    g.creatures.sow_x[0] = 21;
    const auto runtime = g.runtime;
    rand_world(g, 23, 3, 5, 2, 5);
    CHECK(g.surface.terrain_set == 1 && g.surface.barrier == 0x90 && g.surface.tileset_id == 1001);
    CHECK(g.creatures.lions.initial == 0 && g.black.home_scent[0][31] == 0);
    rand_world(g, 33, 2, 4, 2, 6);
    CHECK(g.surface.terrain_set == 0 && g.surface.barrier == 0x50 && g.surface.tileset_id == 1000);
    CHECK(g.creatures.lions.initial >= 1 && g.creatures.lions.initial <= 4);
    CHECK(g.creatures.sow_x[0] == 21);
    CHECK(g.runtime == runtime);
    CHECK(g.clocks.game_time == 400 && g.clocks.yard_cycle == 15 && g.clocks.cycle == 0);
    CHECK(g.history.score == 333 && g.history.count == 0);
}

static void list_bounds() {
    Simulation g;
    auto& a = g.surface.ants;
    for (auto& column : g.surface.life)
        column.fill(0x10);
    g.surface.life[0][0] = 0xff;
    g.surface.life[0][1] = 0xfe;
    build_surface_list(g);
    CHECK(a.end == 997 && a.x[0] == 0 && a.y[0] == 2);
    CHECK(a.x[62] == 1 && a.y[62] == 0);
    CHECK(a.x[997] == 127 && a.y[997] == 63 && a.type[998] == 0);
    a.type[3] = 0;
    g.player.mode = 2;
    count_ants(g);
    CHECK(g.black.adults == 996);
    auto& nest = g.black.nest;
    nest.ants.end = 499;
    add_nest_ant(g, nest, 5, 6, 0x32, 7, 9);
    add_nest_ant(g, nest, 6, 6, 0x12, 7, 9);
    CHECK(nest.ants.end == 500 && nest.life[5][6] == 0x32 && nest.life[6][6] == 0);
    a.type[1000] = 99;
    nest.ants.status[500] = 101;
    clear_arrays(g);
    CHECK(a.end == 997 && a.type[997] == 0 && a.type[1000] == 99);
    CHECK(a.x[997] == 127 && nest.ants.x[499] == 5);
    CHECK(nest.ants.status[499] == 0 && nest.ants.status[500] == 101);
}

// evaluation_order in evidence/semantic/execution-model/rng.json.
static void placement_order() {
    Simulation g;
    g.type = game_type::full;
    g.sim = SimRng(0x87b2);
    auto expected = g.sim;
    const i16 sub_x = expected.rand16();
    const i16 x = 32 + expected.rand16() - sub_x;
    const i16 sub_y = expected.rand8();
    const i16 y = 32 + expected.rand8() - sub_y;
    init_yellow_ant(g);
    CHECK(g.sim == expected && g.player.x == x && g.player.y == y);

    // On completely blocked terrain the founding reproductive still gets
    // a body at the default location after all 100 attempts.
    for (auto& column : g.surface.terrain)
        column.fill(0x51);
    for (int attempt = 0; attempt < 100; ++attempt) {
        expected.rand16();
        expected.rand16();
        expected.rand8();
        expected.rand8();
    }
    init_yellow_ant(g);
    CHECK(g.sim == expected && g.player.x == 64 && g.player.y == 32);
    CHECK(g.surface.life[64][32] == 0xff);

    clear_arrays(g);
    g.sim = SimRng(12345);
    expected = g.sim;
    const i16 first_x = expected.below(65);
    const i16 lion_x = first_x + expected.below(64);
    const i16 first_y = expected.below(33);
    const i16 lion_y = first_y + expected.below(32);
    add_rand_ant_lion(g);
    CHECK(g.sim == expected && g.creatures.lions.end == 1);
    CHECK(g.creatures.lions.x[0] == lion_x && g.creatures.lions.y[0] == lion_y);
}

static void census_transfer_guard() {
    Simulation g;
    g.sim = SimRng(678);
    g.type = game_type::full;
    g.yard.red_colonies = 1;
    g.yard.patch[0] = 11;
    g.yard.patch[1] = 8;
    g.red.castes[5] = 1;
    g.just_transferred = 1;
    auto expected = g.sim;
    count_ants(g);
    CHECK(!g.just_transferred && g.sim == expected);
    CHECK(g.red.castes[5] == 0);
    g.red.castes[5] = 1;
    count_ants(g);
    const i16 column = 2 + expected.below(6);
    CHECK(g.yard.red[column][0] == 0x14 && g.sim == expected);
}

static void food_attempts() {
    Simulation g;
    supply_samples(g);
    g.sim = SimRng(917);
    auto expected = g.sim;
    const i16 row = 8 + expected.below(48);
    const i16 radius = 5 + expected.rand8();
    for (int i = 0; i < 200; ++i) {
        expected.rand256();
        expected.below(radius);
    }
    add_food(g, -1);
    CHECK(g.sim == expected);
    CHECK(g.surface.last_food_drop[0] == 64 && g.surface.last_food_drop[1] == row);
    i16 units = 0;
    for (const auto& column : g.surface.terrain) {
        for (u8 tile : column) {
            if (tile >= 0x48 && tile <= 0x4b) units += tile - 0x47;
        }
    }
    CHECK(units > 0 && units <= 200 && g.surface.food == units);

    // Zero S keeps all positive-count attempts at the origin. A house
    // floor carries its variant through the first placement and caps at four.
    Simulation house;
    house.sine[0] = i16{0};
    house.surface.terrain_set = 1;
    house.surface.terrain[0][0] = 2;
    house.surface.life[0][0] = 0xff;
    add_food(house, 1);
    CHECK(house.surface.food == 0);
    house.surface.life[0][0] = 0;
    add_food(house, 5);
    CHECK(house.surface.food == 4 && house.surface.terrain[0][0] == 0x23);
}

static void edge_cases() {
    Simulation g;
    // FillMapLegs-002 crosses the MapA / YMapSeeds boundary by one byte.
    g.yard.seeds[15][11] = 0x1234;
    fill_map_legs(g, 30, 3, 35, 2, 4);
    CHECK(u16(g.yard.seeds[15][11]) == 0xc034);
    CHECK(g.surface.terrain[29][63] == 0xc0);
    // DigTileThemB-002 and DigTileThemR-002 smooth (20,-1).
    for (Nest* nest : {&g.black.nest, &g.red.nest}) {
        for (auto& column : nest->terrain) column.fill(32);
        nest->terrain[20][0] = tile_ids::nest_hole;
        smooth_edges(g, *nest, 20, -1);
        CHECK(nest->terrain[19][63] == 32);
    }
    // Smoothing above an entrance must leave adjacent grids intact.
    g.sim.seed(1);
    g.surface.terrain[127][63] = 79;
    g.black.nest.terrain[0][0] = 24;
    smooth_edges(g, g.black.nest, 0, -1);
    CHECK(g.surface.terrain[127][63] == 79);
    g.black.nest.terrain[63][63] = 46;
    g.red.nest.terrain[0][0] = 24;
    smooth_edges(g, g.red.nest, 0, -1);
    CHECK(g.black.nest.terrain[63][63] == 46);
    smooth_edges(g, g.red.nest, 1, -1);
    CHECK(g.red.nest.terrain[0][63] == 32 && g.sim.state() == 1);
    CHECK_FAULT(generate_game(g, 4));
    CHECK_FAULT(frac_sin(g, 0));
    CHECK(frac_sin(g, 64) == 32767 && frac_cos(g, 128) == -32767);
    CHECK_FAULT(generate_game(g, game_type::quick));
    supply_samples(g);
    CHECK(frac_sin(g, 63) == frac_sin(g, 65));
    CHECK(frac_sin(g, 257) == -frac_sin(g, 129));
    // Verified on SIMANT.EXE. R=30069 gives a zero seed at [8][11].
    // Generation uses a nonzero stream without modifying the stored seed.
    Simulation yard;
    yard.runtime.seed(30069);
    generate_game(yard, game_type::experimental);
    CHECK(yard.yard.seeds[8][11] == 0 && yard.sim.state() != 0);
    Simulation patch;
    patch.type = game_type::experimental;
    rand_world(patch, 1, 1, 1, 11, 8);
    CHECK(yard.surface.terrain == patch.surface.terrain && yard.sim == patch.sim);
}

// GenerateTutorial builds the teaching scenario from a populated Quick
// patch, then applies the authored yard populations in Full mode.
static void tutorial_yard() {
    Simulation g;
    supply_samples(g);
    g.runtime = RuntimeRng(424242);
    generate_tutorial(g, {});
    CHECK(g.type == game_type::full);
    CHECK(g.yard.black[0][0] == 64 && !g.yard.red[0][0]);
    CHECK(g.yard.black[7][0] == 224 && !g.yard.red[7][0]);
    CHECK(g.surface.ants.end >= 64);
}

int main() {
    tutorial_yard();
    for (i16 type = 0; type < 4; ++type)
        fresh_game(type);
    original_patch(12345, 1, 1, 11, 8, 0x9a2d, 0x0512f559u);
    original_patch(65535, 160, 169, 4, 10, 0x7ceb, 0xdc0d2f66u);
    original_patch(23, 1, 1, 0, 8, 0x2d1c, 0xf3cf4981u);
    original_patch(7142, 30, 40, 0, 0, 0xd5e3, 0x1c398bd1u);
    patch_transfer();
    list_bounds();
    placement_order();
    census_transfer_guard();
    food_attempts();
    edge_cases();
    return simant_test::result();
}
