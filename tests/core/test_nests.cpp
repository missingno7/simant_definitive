#include "check.hpp"
#include "simant/ant_lists.hpp"
#include "simant/black_nest.hpp"
#include "simant/red_nest.hpp"
#include "simant/strategy.hpp"
#include "simant/surface_ants.hpp"
#include "simant/yellow_ant.hpp"
#include "simant/yellow_commands.hpp"

using namespace simant;

// Link guards until the neighbouring simulation units land. None of the
// registry invariants below needs a decision from another subsystem.
namespace simant {
i16 get_winner(Game&, i16, i16) { throw Fault("unexpected GetWinner"); }
i16 rand_turn(Game&, i16) { throw Fault("unexpected RandTurn"); }
i16 get_new_mode(Game&, i16, i16) { throw Fault("unexpected GetNewMode"); }
i16 get_new_mode_b(Game&, i16) { throw Fault("unexpected GetNewModeB"); }
i16 get_new_mode_r(Game&, i16) { throw Fault("unexpected GetNewModeR"); }
void yellow_fight(Game&, i16, i16) { throw Fault("unexpected YellowFight"); }
void do_troph(Game&, i16, i16, i16) { throw Fault("unexpected DoTroph"); }
}  // namespace simant

// ant-model/fields.json: Tindex runs backwards. A red raider removes
// the older black egg before its turn. The tally follows the colony bit.
static void traversal() {
    Game g;
    auto& nest = g.black.nest;
    add_nest_ant(nest, 12, 8, 5, 8, 0);
    add_nest_ant(nest, 12, 8, 0x92, 7, 0);
    nest.life[12][8] = 5;
    do_ant_sim_b(g);
    CHECK(g.red.mode_counts[7] == 1 && g.black.mode_counts[7] == 0);
    CHECK(g.black.mode_counts[8] == 0 && g.ant_index == 0);
    CHECK(nest.ants.end == 2 && nest.ants.type[0] == 0);
    CHECK(nest.ants.type[1] == 0x9a && nest.ants.mode[1] == 3);
    CHECK(g.history.eggs_died == 1);

    // Tally precedes starvation. S advances to 0x8000, then to feedback.
    g.sim = SimRng(0x4000);
    g.red.health = 0;
    add_nest_ant(g.red.nest, 5, 4, 0x90, 4, 0);
    do_ant_sim_r(g);
    CHECK(g.red.mode_counts[4] == 1 && g.red.expired == 1);
    CHECK(g.red.nest.life[5][4] == 0 && g.red.nest.ants.type[0] == 0);
    CHECK(g.sim.state() == SimRng::feedback);
}

// ant-model/fields.json: black workers pack age and placement phase in
// separate parts of S. Red pickup leaves S alone.
static void nurses() {
    for (i16 age = 1; age <= 7; ++age) {
        Game g;
        auto& b = g.black.nest;
        auto& r = g.red.nest;
        add_nest_ant(b, 5, 9, 18, 1, 0);
        add_nest_ant(b, 5, 9, age, 8, 0);
        do_nesting_b(g, 5, 9, 18, 2);
        CHECK(b.ants.type[1] == 0 && b.ants.type[0] == 10 && b.ants.status[0] == age);
        do_nesting_b(g, 5, 9, 10, 1);
        CHECK(b.ants.status[0] == (age | 8));
        add_nest_ant(r, 5, 9, 0x92, 1, 0);
        add_nest_ant(r, 5, 9, 0x80 + age, 8, 0);
        do_nesting_r(g, 5, 9, 0x92, 2);
        CHECK(r.ants.type[1] == 0 && r.ants.type[0] == 0x8a && r.ants.status[0] == 0);
    }
}

// ant-model/fields.json: a queen is a head and a tail one step behind.
// Life may be obscured. Appends during a pass wait until the next pass.
static void queens() {
    Game g;
    auto& nest = g.black.nest;
    g.black.queens = 1;
    g.black.health = 100;
    add_nest_ant(nest, 6, 8, 0x62, 9, 0);
    make_new_tail_b(g, 0);
    CHECK(nest.ants.type[1] == 0x6a && nest.life[5][8] == 0x6a);
    nest.life[5][8] = 255;
    CHECK(lost_tail_b(g, 6, 8, 0x62) == 0);
    nest.center_x = 6;
    nest.center_y = 8;
    do_ant_sim_b(g);
    CHECK(nest.ants.end == 3 && nest.ants.type[2] == 1 && nest.ants.mode[2] == 8);
    CHECK(g.black.mode_counts[9] == 2 && g.black.mode_counts[8] == 0);
    CHECK(nest.life[4][8] == 1 && g.history.eggs_laid == 1);
    CHECK(g.black.health == 99);
    kill_tail_b(g, 1);
    CHECK(lost_tail_b(g, 6, 8, 0x62) == 1);
}

// world-model/fields.json: nest food IDs 0x10..0x13 are one to four units.
// ant-model/fields.json: feeding raises health strictly above the threshold.
static void food() {
    Game g;
    g.red.nest.terrain[3][7] = 0x13;
    g.red.food = 4;
    g.red.adults = 70;
    g.red.castes[2] = 10;
    g.red.health = 99;
    g.sim = SimRng(3);
    try_eat_food_r(g, 3, 7);
    CHECK(g.red.food == 3 && g.red.nest.terrain[3][7] == 0x12);
    CHECK(g.red.eat_count == 5 && g.red.health == 99);
    eat_food_r(g, 3, 7);
    CHECK(g.red.eat_count == 0 && g.red.health == 100);
    steal_food_r(g, 3, 7);
    CHECK(g.red.nest.terrain[3][7] == 0x10 && g.sim.state() == 3);
    try_eat_food_r(g, 3, 7);
    CHECK(g.red.food == 0 && g.red.nest.terrain[3][7] < 8 && g.sim.state() == 6);
}

// world-model/fields.json: outward movement follows increasing potential.
// DoDigOutB decrements even zero. DoDigOutR guards it.
static void blocked_exit() {
    Game g;
    for (Nest* nest : {&g.black.nest, &g.red.nest}) {
        nest->exits[6][8] = 4;
        nest->terrain[6][8] = 0x30;
    }
    add_nest_ant(g.black.nest, 5, 8, 0x2a, 5, 0);
    add_nest_ant(g.red.nest, 5, 8, 0xaa, 5, 0);
    do_dig_out_b(g, 5, 8, 0x2a);
    do_dig_out_r(g, 5, 8, 0xaa);
    CHECK(g.black.nest.exits[5][8] == 255 && g.red.nest.exits[5][8] == 0);
    CHECK(g.black.nest.ants.type[0] == 0x12 && g.black.nest.ants.mode[0] == 4);
    CHECK(g.red.nest.ants.type[0] == 0x92 && g.red.nest.ants.mode[0] == 4);
}

// A northward retry in a non-hole with absorbing S never returns on DOS.
// The same stream is valid at an actual exit. Nest x becomes surface y.
static void surface_transfer() {
    Game g;
    CHECK_FAULT(get_out_b(g, 7));
    CHECK_FAULT(get_out_r(g, 7));
    for (Nest* nest : {&g.black.nest, &g.red.nest}) {
        nest->terrain[7][0] = tile_ids::nest_hole;
        nest->holes[7] = 45;
    }
    add_nest_ant(g.black.nest, 7, 1, 0x12, 6, 37);
    add_nest_ant(g.red.nest, 7, 1, 0x92, 3, 0);
    CHECK(get_out_b(g, 7) == 1 && get_out_r(g, 7) == 1);
    CHECK(g.black.nest.life[7][1] == 0 && g.red.nest.life[7][1] == 0);
    CHECK(g.black.nest.ants.type[0] == 0 && g.red.nest.ants.type[0] == 0);
    const auto& ants = g.surface.ants;
    CHECK(ants.end == 2 && ants.type[0] == 0x10 && ants.type[1] == 0x90);
    CHECK(ants.x[0] == 45 && ants.y[0] == 6 && ants.status[0] == 37);
}

int main() {
    traversal();
    nurses();
    queens();
    food();
    blocked_exit();
    surface_transfer();
    return simant_test::result();
}
