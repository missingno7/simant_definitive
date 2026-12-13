#include <array>

#include "check.hpp"
#include "simant/presentation.hpp"
#include "simant/binding.hpp"
#include "simant/strategy.hpp"
#include "simant/yard.hpp"
#include "simant/creatures.hpp"

using namespace simant;

// ant-model/fields.json: caste and mode summary buckets, packed T and
// recruit S. A forced load drop changes terrain without updating Life or FoodA.
static void assignments() {
    Game g;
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
    Game g;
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
static void patches() {
    Game g;
    auto& y = g.yard;
    y.black[5][4] = 8;
    y.red[4][4] = y.red[5][3] = 5;            // west and north are excluded
    CHECK(get_nearby_patches(g, 5, 4) == 6);  // self counted twice
    y.red[5][5] = y.red[6][4] = 2;
    CHECK(!get_nearby_patches(g, 5, 4));
    y.black[0][0] = 19;
    y.black[1][0] = 249;
    start_migrate(g, 172, 66);
    end_migrate(g, 200, 66);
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

// presentation-effects and yard-model: the logical view gates the bark
// deadline, and the two reads can straddle a software tick.
static void logical_inputs() {
    Game g;
    const std::array<i32, 2> times{100, 101};
    ActionInput action{u8{0}, {false, times}};
    YardInput input{action};
    g.sim = SimRng(321);
    auto draws = g.sim;
    g.view.mode = 0;
    g.view.yard_mode = 2;
    make_bark(g, input, 1, 5);
    CHECK(action.edit.ticks.size() == 2 && g.sim == draws);
    g.view.yard_mode = 1;
    make_bark(g, input, 1, 5);
    CHECK(action.edit.ticks.empty());
    CHECK(g.yard.dog_bark_delay == times[1] * 3 + draws.below(30) + 60);
    CHECK(g.sim == draws);
    CHECK_FAULT(send_boy_msg(g, input, 1));
    CHECK_FAULT(draw_sim_payoff(g, nullptr));

    const i32 payoff_ticks[] = {100, 101, 102, 103};
    const bool dismiss[] = {true, true};
    action.edit.ticks = payoff_ticks;
    action.dialog_abort = dismiss;
    send_boy_msg(g, input, 0);
    g.view.map_message = 1;
    g.view.map_deadline = times[0];
    g.yard.rain = 1;
    g.view.plane = g.view.yard_mode = 0;
    const YardViewInput view{true, false, false, action};
    draw_sim_payoff(g, &view);
    CHECK(action.edit.ticks.empty() && !g.view.map_message);
    for (i16 i = 0; i < 14; ++i) {
        draws.below(400);
        draws.below(150);
    }
    CHECK(g.sim == draws);
    CHECK(g.yard.swarm_center_x == 0xb2 && g.yard.swarm_center_y == 0x2e);

    // A window-open content hook adds a second set of rain draws.
    const std::array<i16, 1> hooks{2};
    action.edit.ticks = times;
    const YardViewInput closed{false, false, false, action, hooks};
    draw_sim_payoff(g, &closed);
    CHECK(action.edit.ticks.empty() && action.dialog_abort.empty());
    for (i16 i = 0; i < 28; ++i) {
        draws.below(400);
        draws.below(150);
    }
    CHECK(g.sim == draws);
}

// Reads inside known storage are modelled explicitly. Unresolved
// addresses beyond that storage still fault.
static void bounds() {
    ActionInput action{};
    Game g;
    start_migrate(g, 90, 106); // column -1 reads the preceding caste table
    CHECK(g.yard.migrate_x == -1 && g.yard.migrate_y == 4);
    CHECK_FAULT(start_migrate(g, 0, 0));
    CHECK(g.yard.migrate_x == -1);
    // FootFall reads LifeA[0][64] as LifeA[1][0]. A player marker
    // triggers YellowDeath, while an ordinary ant needs an exact list match.
    g.type = game_type::quick;
    g.player.plane = 1;
    g.player.mode = 2;
    g.surface.life[1][0] = 0xff;
    const i16 draws[] = {0, 0}; // death dialog and UpdateEverything
    action.modal_edit_draws = draws;
    foot_fall(g, 0, 63, action);
    CHECK(g.over && g.black.killed == 1);
    // FootFall.high-row. The last column continues into LifeB. A normal
    // worker at the translated location must survive the unshifted lookup.
    g.surface.ants.end = 1;
    g.surface.ants.type[0] = 19;
    g.black.nest.life[0][0] = 19;
    g.sim.seed(1);
    foot_fall(g, 127, 63, action);
    CHECK(g.surface.ants.type[0] == 19 && g.sim.state() == 1);
    g.surface.ants.type[0] = 0; // no replacement for the second death
    g.black.nest.life[0][0] = 254;
    action.modal_edit_draws = draws;
    foot_fall(g, 127, 63, action);
    CHECK(g.black.killed == 2 && g.sim.state() == 2);

    // DoAntLions.border. A waiting pit probes (87,64) after its centre.
    auto& pit = g.creatures.lions;
    pit.end = 1;
    pit.x[0] = 86;
    pit.y[0] = 63;
    g.sim.seed(55371);
    do_ant_lions(g, action);
    CHECK(!pit.mode[0] && g.sim.state() == 19763);
    g.surface.life[88][0] = 147;
    g.sim.seed(55371);
    do_ant_lions(g, action);
    CHECK(pit.mode[0] == 1 && g.red.eaten == 1 && g.surface.life[88][0] == 147);
    pit.x[0] = pit.y[0] = 0;
    pit.mode[0] = 0;
    g.red.nest.exits[62][63] = 19;
    g.sim.seed(32769);
    do_ant_lions(g, action);
    CHECK(pit.mode[0] == 1 && g.black.eaten == 1);
    CHECK_FAULT(binding("src/simulation/yard.c::nodeLen").get(g, 22));
}

int main() {
    assignments();
    surface();
    patches();
    logical_inputs();
    bounds();
    return simant_test::result();
}
