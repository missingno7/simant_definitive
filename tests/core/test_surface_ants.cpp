#include "check.hpp"
#include "simant/presentation.hpp"
#include "simant/ant_lists.hpp"
#include "simant/binding.hpp"
#include "simant/red_initiator.hpp"
#include "simant/life_tiles.hpp"
#include "simant/pheromones.hpp"
#include "simant/persistence.hpp"
#include "simant/world_generation.hpp"
#include "simant/cheat_commands.hpp"
#include "simant/surface_ants.hpp"

using namespace simant;

// world-model/fields.json: yard and house tile families have different ranges.
static void terrain() {
    Game g;
    for (i16 kind = 0; kind <= 1; ++kind) {
        g.surface.terrain_set = kind;
        for (i16 tile = 0; tile < 256; ++tile) {
            g.surface.terrain[127][63] = tile;
            const bool hole = kind ? tile >= 128 && tile <= 143 : tile == 80;
            const bool food = kind ? tile >= 24 && tile <= 39 : tile >= 72 && tile <= 75;
            CHECK(bool(is_surface_hole(g, 127, 63)) == hole);
            CHECK(bool(is_surface_food(g, tile)) == food);
        }
        CHECK(!is_surface_hole(g, 128, 63));
        CHECK(!is_surface_hole(g, 0, -1));
    }
}

// ant-model/fields.json: the latch aliases the high word of NextFeed.
// Conversion selects the last red slot and leaves the Life marker alone.
static void initiator() {
    Game g;
    const auto& feed = binding("NextFeed");
    const auto& latch = binding("RedInitOn");
    feed.set(g, 2, 0x34);
    feed.set(g, 3, 0x12);
    CHECK(latch.get(g, 0) == 0x1234);
    latch.set(g, 0, -2);
    CHECK(feed.get(g, 2) == 254 && feed.get(g, 3) == 255);
    CHECK(g.surface.next_feed == 40);
    add_surface_ant(g, 87, 2, 0x91, 6, 32);
    add_surface_ant(g, 88, 2, 0xe8, 9, 55);
    add_surface_ant(g, 89, 2, 0x10, 2, 8);
    auto& a = g.surface.ants;
    g.black.adults = 29;
    make_red_initiator(g);
    CHECK(!g.initiator.active && a.type[1] == 0xe8);
    g.black.adults = 30;
    g.initiator.task = 2;
    make_red_initiator(g);
    CHECK(g.initiator.active == 1 && g.initiator.task == 0);
    CHECK(a.type[0] == 0x91 && a.type[1] == 0xb0 && a.type[2] == 0x10);
    CHECK(a.mode[1] == 19 && a.status[1] == 0);
    CHECK(g.surface.life[88][2] == 0xe8 && g.surface.next_feed == 40);
}

// ant-model/fields.json: invincibility bypasses R and ordinary loss counts.
// The defender's scratch byte preserves the winner through the fight.
static void combat() {
    Game g;
    g.controls.invincible = 1;
    const auto before = g.runtime;
    add_surface_ant(g, 12, 12, 0x12, 2, 0);
    add_surface_ant(g, 13, 12, 0xb6, 7, 0);
    start_fight_a(g, 0, 12, 12, 13, 12);
    const auto& a = g.surface.ants;
    CHECK(a.end == 2 && !a.type[0] && !g.surface.life[12][12]);
    CHECK(a.type[1] == 0x70 && a.mode[1] == 10 && a.status[1] == 0x12);
    CHECK(g.surface.life[13][12] == 0x70 && g.surface.alarm[6][6] == 40);
    CHECK(g.red.killed == 1 && !g.red.lost && !g.black.lost && g.runtime == before);
}

// The corpse ring advances before eviction. Surface deaths of either colour
// increment the black expiration count. Mortality precedes the mode tally.
static void mortality() {
    ActionInput action{};
    Game g;
    g.surface.dead_index = 99;
    g.surface.dead_x[0] = 4;
    g.surface.dead_y[0] = 7;
    g.surface.terrain[4][7] = 0x14;
    g.sim = SimRng(0x4000); // S(256) = 0, S(32) > 0
    add_surface_ant(g, 9, 11, 0x91, 2, 0);
    do_ant_sim_a(g, action);
    CHECK(!g.surface.ants.type[0] && !g.surface.life[9][11]);
    CHECK(g.black.expired == 1 && !g.red.expired && !g.red.mode_counts[2]);
    CHECK(g.surface.dead_index == 0 && g.surface.terrain[4][7] < 16);
    CHECK(g.surface.dead_x[0] == 9 && g.surface.dead_y[0] == 11);
    CHECK((g.surface.terrain[9][11] & 0xfc) == 0x14);
}

// ant-model/state-machines.json: x chooses the nest, colony bit survives.
// A full destination leaves both the surface slot and occupancy intact.
static void transfer() {
    Game g;
    auto& dest = g.red.nest.ants;
    dest.type.fill(0x90);
    dest.end = ant_ids::nest_limit;
    add_surface_ant(g, 64, 13, 0x1a, 3, 197);
    go_in_nest(g, 64, 13, 0);
    CHECK(g.surface.ants.type[0] == 0x1a && g.surface.life[64][13] == 0x1a);
    dest.type[3] = 0;
    go_in_nest(g, 64, 13, 0);
    CHECK(!g.surface.ants.type[0] && !g.surface.life[64][13]);
    CHECK(dest.end == 500 && dest.x[499] == 13 && dest.y[499] == 1);
    CHECK(dest.type[499] == 0x1c && dest.mode[499] == 3 && dest.status[499] == 197);
}

// ant-model/fields.json: the six activity buckets aggregate raw modes.
// The surface tally precedes dispatch, even if a forager rests this step.
static void activities() {
    ActionInput action{};
    Game g;
    add_surface_ant(g, 9, 8, 0x92, 2, 0);
    do_ant_sim_a(g, action); // zero seed admits rest
    CHECK(g.red.mode_counts[2] == 1 && g.surface.ants.mode[0] == 13);
    g.red.mode_counts[3] = 4;
    g.red.mode_counts[4] = 5;
    g.red.mode_counts[5] = 3;
    g.red.mode_counts[1] = 6;
    g.red.mode_counts[7] = 7;
    g.red.mode_counts[12] = 2;
    g.red.mode_counts[6] = 9;
    tally_mode_pop(g);
    const auto& counts = g.red.activity_counts;
    CHECK(counts[0] == 5 && counts[1] == 8 && counts[2] == 6);
    CHECK(counts[3] == 7 && counts[4] == 2 && counts[5] == 9);
}

// world-model/fields.json and DoReturnFoodAnt: trail intensity is a maximum
// at half resolution, using the remaining strength after the move.
static void return_trail() {
    Game g;
    add_surface_ant(g, 10, 11, 0x9a, 3, 200);
    g.surface.life[11][11] = 0x10;
    g.red.trail_scent[6][5] = 210;
    // The strongest neighbouring home scent is east of both starting tiles.
    g.red.home_scent[5][5] = 1;
    g.red.home_scent[6][5] = 2;
    do_return_food_ant(g, 0);
    CHECK(g.surface.life[11][11] == 0x9a && !g.surface.life[10][11]);
    CHECK(g.red.trail_scent[5][5] == 199 && !g.black.trail_scent[5][5]);
    do_return_food_ant(g, 0);
    CHECK(g.surface.ants.status[0] == 198 && g.red.trail_scent[6][5] == 210);
}

// DoAntSimA.high-mode. Reach both stamps via the actual QEEN command.
static void high_modes() {
    for (int column : {93, 94}) {
        for (int kind : {19, 147}) {
            const i16 x = i16::wrap(column), type = i16::wrap(kind);
            Game g;
            ActionInput input{};
            g.player.plane = 1;
            g.player.x = x;
            g.player.y = 18;
            g.sim.seed(1);
            add_surface_ant(g, 10, 10, type, 2, 120);
            Command command{Command::Kind::cheat};
            command.cheat = Cheat::create_red_queen;
            cheat_command(g, command, input, nullptr);
            const auto& ants = g.surface.ants;
            CHECK(ants.mode[0] == (x == 93 ? i16{226} : i16{234}));
            CHECK(g.sim.state() == 1);
            const auto mode = ants.mode[0];
            g.black.swarm_x[0] = 255;
            do_ant_sim_a(g, input);
            CHECK(ants.mode[0] == mode && ants.type[0] == type && ants.status[0] == 120);
            CHECK(g.sim.state() == 2 && g.ant_index == 0);
            CHECK(g.creatures.sow_y[2] == (x == 93 && type == 19 ? i16{1} : i16{0}));
            CHECK(g.view.scroll_max_x == (x == 93 && type == 147 ? i16{1} : i16{0}));
            CHECK(g.black_mode_residue == (x == 94 && type == 19 ? i16{1} : i16{0}));
            if (x == 94 && type == 147)
                CHECK(!g.black.swarm_x[0] && g.black.swarm_x[1] == 1);
        }
    }
}

// DoAntSimA.queen-live-slot. Follow the record, not its former list index.
static void live_slot() {
    Game g;
    ActionInput action{};
    auto& s = g.surface;
    auto& a = s.ants;
    s.barrier = 80;
    g.black.health = g.red.health = 100;
    add_surface_ant(g, 1, 1, 17, 2, 0);
    add_surface_ant(g, 2, 2, 17, 2, 0);
    add_surface_ant(g, 3, 26, 17, 2, 0);
    make_queen(g, Side::red, 65, 2, 2);
    CHECK(a.x[2] == 234 && s.displaced[2].x == 234 && !s.displaced[2].y);
    CHECK(s.life[3][26] == 17);
    a.type[1] = 0;
    compact_surface_list(g);
    CHECK(a.end == 2 && s.displaced[1].x == 234 && !s.displaced[2].x);
    remove_surface_ant(g, 0);
    CHECK(a.end == 1 && s.displaced[0].x == 234 && !s.displaced[1].x);
    g.sim.seed(12345);
    do_ant_sim_a(g, action);
    CHECK(a.x[0] == 234 && a.y[0] == 25 && a.type[0] == 16);
    CHECK(g.red.nest.life[42][25] == 16 && s.life[3][26] == 17);
    move_surface_slot(s, 0, 235, 25);
    CHECK(s.displaced[0].x == 235);
    move_surface_slot(s, 0, 256, 25);
    CHECK(!a.x[0] && !s.displaced[0].x);
    CHECK(&surface_map_byte(g, 256, 27) == &g.black.nest.exits[0][27]);
    CHECK(&surface_life_byte(g, 256, 256) == &a.x[256]);
    CHECK(&surface_life_byte(g, 22, 226) == &s.life[25][34]);
    CHECK(&surface_map_byte(g, 127, 64) == &g.black.nest.terrain[0][0]);
    make_queen(g, Side::red, 79, 41, 2);
    CHECK(a.y[0] == 226 && s.displaced[0].y == 226 && !s.displaced[0].x);
    set_ant_index(g, 1, 0, 10, 10, 17, 2, 0);
    CHECK(!s.displaced[0].y);
    make_queen(g, Side::red, 64, 0, 2);
    CHECK(s.displaced[0].x == 226);
    start_fight_a(g, 0, 226, 10, 227, 10);
    CHECK(!a.type[0] && !s.displaced[0].x && !g.red.nest.life[34][10]);
}

// world-model/queen_live.py. Access only executed branches. Gaps and
// unavailable machine data must stop before any substitute byte is used.
static void scent_windows() {
    Game g;
    auto excluded = [](auto call) {
        try {
            call();
            CHECK(false);
        } catch (const Fault& e) {
            CHECK(std::string_view(e.what()).starts_with("DoAntSimA.queen-machine-bytes:"));
        }
    };
    alarm_here2(g, 226, 54, 40);
    CHECK(g.surface.reserved_scent[49][27] == 40);
    jam_scent(g, Scent::black_home, 256, 256, 121);
    CHECK(g.red.home_scent[4][0] == 121);
    jam_scent(g, Scent::black_trail, 256, 2, 50);
    CHECK(g.red.trail_scent[0][0] == 50);
    dec_trail(g, 256, 2, 0);
    CHECK(g.red.trail_scent[0][0] == 49);
    g.yard.seeds[0][6] = 0x1234;
    jam_scent(g, Scent::red_home, 246, 29, 0x45);
    CHECK(g.yard.seeds[0][6] == 0x4534);
    CHECK(scent_at(g, Scent::red_home, 246, 26) == 0x34);
    excluded([&] { dec_trail(g, 256, 0, 0); });
    excluded([&] { jam_scent(g, Scent::red_home, 128, 1, 10); });
    excluded([&] { dec_trail(g, 162, 36, 1); });
    excluded([&] { dec_trail(g, 162, 63, 1); });
    excluded([&] { dec_trail(g, 226, 15, 1); });
    auto& data = g.trail_neighbours.emplace();
    jam_scent(g, Scent::red_trail, 128, 0, 33);
    jam_scent(g, Scent::red_trail, 144, 0, 34);
    CHECK(data.header[0] == 33 && data.shortage_format[0] == 34 && !data.changed);
    data.descriptors[999] = 69;
    jam_scent(g, Scent::red_trail, 226, 15, 50);
    CHECK(!data.changed);
    const auto bytes = save(g);
    dec_trail(g, 226, 15, 1);
    CHECK(data.descriptors[999] == 68 && data.changed);
    excluded([&] { save(g); });
    excluded([&] { load(g, bytes); });
}

int main() {
    live_slot();
    scent_windows();
    high_modes();
    terrain();
    initiator();
    combat();
    mortality();
    transfer();
    activities();
    return_trail();
    return simant_test::result();
}
