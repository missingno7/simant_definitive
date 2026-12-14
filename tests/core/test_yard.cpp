#include "simant/step.hpp"
#include <array>

#include "check.hpp"
#include "simant/strategy.hpp"
#include "simant/yard.hpp"
#include "simant/creatures.hpp"

using namespace simant;

// ant-model/fields.json: caste and mode summary buckets, packed T and
// recruit S. A forced load drop changes terrain without updating Life or FoodA.
static void assignments() {
    Simulation g;
    g.black.castes[1] = 100;
    g.controls.ideal_caste.fill(0);
    g.controls.ideal_caste[1] = 50;
    g.controls.ideal_caste[2] = 50;
    set_caste_prod(g);
    CHECK(g.next_black_caste == 6);  // first of two equal deficits
    g.controls.activity.levels[2] = 65535;
    g.black.activity_counts[0] = 50;
    g.black.activity_counts[5] = 400;
    set_mode_prod(g);
    CHECK(g.controls.make_mode == 1);  // nest work
    g.controls.activity.automatic = 0;
    g.sim = SimRng(1234);
    CHECK(get_new_mode(g, 6, 48) == g.controls.make_mode);
    CHECK(g.sim.state() == 1234);

    auto& a = g.surface.ants;
    a.end = 4;
    a.type[0] = 16;
    a.type[1] = 48;
    a.type[2] = 0x90;
    a.type[3] = 0;
    a.status[1] = 51;
    recruit(g, 1);
    CHECK(a.mode[1] == 6 && a.status[1] == 0);
    CHECK(!a.mode[0] && !a.mode[2] && !a.mode[3]);
    a.x[0] = 8;
    a.y[0] = 9;
    g.player.plane = 1;
    g.player.x = 127;
    g.player.y = 63;
    g.surface.life[8][9] = a.type[0] = 0x1b;
    force_mode_a(g, 0, 3, 6);
    CHECK(a.type[0] == 0x13 && a.status[0] == 0xff);
    CHECK(g.surface.terrain[8][9] == 0x48 && g.surface.food == 0);
    CHECK(g.surface.life[8][9] == 0x1b);
}

// world-model/fields.json: [x][y] surface, half-resolution scents.
// yard-model/fields.json: segment ring along the movement axis, six food
// cells only on eligible underlay, no change to the aggregate food count.
static void surface() {
    Simulation g;
    g.surface.alarm[63][31] = 10;
    CHECK(get_alarm_dir(g, 1, 1, 7) == 7);
    g.creatures.pillar_direction = 1;
    g.creatures.pillar_x = 25;
    g.creatures.pillar_y = 9;
    for (i16 x = 20; x <= 25; ++x) {
        g.surface.terrain[x][9] = x;
        store_pillar_map(g, x, 9);
        place_pill_tile(g, x, 9, 0x69);
    }
    make_pill_food(g);
    constexpr i16 food = 0x4b;
    for (i16 x = 20; x <= 25; ++x)
        CHECK(g.surface.terrain[x][9] == (x < 24 ? food : x));
    CHECK(!g.surface.food);
    CHECK(!pill_get_life(g, 128, 9));

    auto& lions = g.creatures.lions;
    lions.end = 2;
    lions.x[0] = 20;
    lions.y[0] = 9;
    lions.x[1] = 30;
    lions.y[1] = 18;
    lions.frame[1] = 4;
    lions.mode[1] = 1;
    lions.hold[1] = 12;
    kill_ant_lion(g, 0);
    CHECK(lions.end == 1 && lions.x[0] == 30 && lions.y[0] == 18);
    CHECK(lions.frame[0] == 4 && lions.mode[0] == 1 && lions.hold[0] == 12);
    CHECK(lions.x[1] == 30 && lions.hold[1] == 12);
    CHECK(g.surface.terrain[20][9] == 0x3f);
}

// yard-model/state-machines.json: unsigned offsets, sequential growth,
// counters and saturation, migration, mowing and the bird's ceiling eighths.
// Historical gesture demonstration only. Neither edition dispatches it.
// recon: StartMigrate (src/simulation/yard.c)
void start_migrate(Simulation& g, Point& source, i16 x, i16 y) {
    auto& yard = g.yard;
    source[1] = (y - 0x42) / 10;
    source[0] = (x + y - 0xee) / 28;
    if (source[0] < 0 || source[1] < 0 || source[0] > 11 || source[1] > 15)
        source[0] = -1;
    // DOS still reads column -1. For a valid row this is UnCarryCaste
    // (tables.c, offsets 0x94 and 0xa4 in the same segment).
    if (source[1] < 0 || source[1] > 15)
        // stop: excluded StartMigrate.invalid
        throw Fault("StartMigrate.invalid: source row outside the column preceding YMapPopB");
    u8 population;
    if (source[0] == -1) population = u8(g.tables.uncarry[source[1]]);
    else population = yard.black[source[0]][source[1]];
    if (population == 0) source[0] = -1;
}

// recon: EndMigrate (src/simulation/yard.c)
void end_migrate(Simulation& g, Point& source, i16 x, i16 y) {
    auto& yard = g.yard;
    i16 sum, half;
    i16 nx;
    i16 ny;

    if (source[0] < 0) return;
    ny = (y - 0x42) / 10;
    nx = (x + y - 0xee) / 28;
    if (nx < 0 || ny < 0 || nx > 11 || ny > 15) return;
    half = yard.black[source[0]][source[1]] >> 1;
    yard.black[source[0]][source[1]] -= half;
    sum = yard.black[nx][ny] + half;
    if (sum < 0xfb)
        yard.black[nx][ny] = sum;
    else
        yard.black[nx][ny] = 0xfa;
}

static void patches() {
    Simulation g;
    auto& y = g.yard;
    y.black[5][4] = 8;
    y.red[4][4] = y.red[5][3] = 5;            // west and north are excluded
    CHECK(get_nearby_patches(g, 5, 4) == 6);  // self counted twice
    y.red[5][5] = y.red[6][4] = 2;
    CHECK(!get_nearby_patches(g, 5, 4));
    y.black[0][0] = 19;
    y.black[1][0] = 249;
    Point from;
    start_migrate(g, from, 172, 66);
    end_migrate(g, from, 200, 66);
    CHECK(y.black[0][0] == 10 && y.black[1][0] == 250);
    init_grass_map(g);
    CHECK(!not_mowed(g, 2, 15));
    CHECK(not_mowed(g, 3, 15) && !not_mowed(g, 3, 15));
    g.clocks.yard_cycle = 31;
    g.black.adults = 999;
    y.colony_update = 0;
    sim_colonies(g);
    CHECK(!y.colony_update && y.black[0][0] == 10);
    g.clocks.yard_cycle = 32;
    sim_colonies(g);
    CHECK(y.colony_update && y.black[0][0] == 250);
    y.bird_on = 1;
    y.bird_goal_x = 16;
    g.black.swarm_count = 9;
    g.red.stored_queens = 1;
    sim_bird(g);
    CHECK(y.bird_on == 2 && g.black.swarm_count == 7 && !g.red.stored_queens);
}

static void logical_inputs() {
    Simulation g;
    StepInput input{};
    input.mac = 300;
    g.sim = SimRng(321);
    auto draws = g.sim;
    make_bark(g, input, 1);
    CHECK(g.yard.dog_bark_delay == 300 + draws.below(30) + 60);
    send_boy_msg(g, input, 1);
    CHECK(g.yard.boy_message_count == 600 && g.yard.boy_message_offset == 1);
    CHECK(g.sim == draws);
}

// Reads inside known storage are modelled explicitly. Unresolved
// addresses beyond that storage still fault.
static void bounds() {
    Simulation g;
    Point from;
    start_migrate(g, from, 90, 106); // column -1 reads the preceding caste table
    CHECK(from[0] == -1 && from[1] == 4);
    CHECK_FAULT(start_migrate(g, from, 0, 0));
    CHECK(from[0] == -1);
    // FootFall clips at the surface edge, including the last column.
    g.type = game_type::quick;
    g.player.plane = 1;
    g.player.mode = 2;
    g.surface.life[1][0] = 0xff;
    foot_fall(g, 0, 63);
    CHECK(!g.over && !g.black.killed);
    g.surface.ants.end = 1;
    g.surface.ants.type[0] = 19;
    g.black.nest.life[0][0] = 19;
    g.sim.seed(1);
    foot_fall(g, 127, 63);
    CHECK(g.surface.ants.type[0] == 19 && g.sim.state() == 1);
    g.surface.ants.type[0] = 0;
    g.black.nest.life[0][0] = 254;
    foot_fall(g, 127, 63);
    CHECK(!g.black.killed && g.sim.state() == 1);

    // DoAntLions.border. A waiting pit probes (87,64) after its centre.
    auto& pit = g.creatures.lions;
    pit.end = 1;
    pit.x[0] = 86;
    pit.y[0] = 63;
    g.sim.seed(55371);
    do_ant_lions(g);
    CHECK(!pit.mode[0] && g.sim.state() == 19763);
    g.surface.life[88][0] = 147;
    g.sim.seed(55371);
    do_ant_lions(g);
    CHECK(!pit.mode[0] && !g.red.eaten && g.surface.life[88][0] == 147 && g.sim.state() == 19763);
    pit.x[0] = pit.y[0] = 0;
    pit.mode[0] = 0;
    g.red.nest.exits[62][63] = 19;
    g.sim.seed(32769);
    do_ant_lions(g);
    CHECK(!pit.mode[0] && !g.black.eaten && g.red.nest.exits[62][63] == 19);
    CHECK_FAULT(g.tables.node_len[22]);
}

int main() {
    assignments();
    surface();
    patches();
    logical_inputs();
    bounds();
    return simant_test::result();
}
