#include "check.hpp"
#include "simant/black_nest.hpp"
#include "simant/controls.hpp"
#include "simant/creatures.hpp"
#include "simant/experiment.hpp"
#include "simant/life_tiles.hpp"
#include "simant/lessons.hpp"
#include "simant/orders.hpp"
#include "simant/world_generation.hpp"
#include "simant/digging.hpp"
#include "simant/red_nest.hpp"
#include "simant/spider.hpp"
#include "simant/strategy.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/surface_ants.hpp"
#include "simant/yard.hpp"
#include "simant/yellow_ant.hpp"

using namespace simant;

namespace {
Simulation world() {
    Simulation g;
    g.type = game_type::quick;
    g.controls.tool = game_tool::normal;
    g.sim.seed(1);
    set_player_life(g, 2, 20, 10, 0x10, 2, 255);
    return g;
}

void meow() {
    auto g = world();
    g.yard.cat_on = 1;
    g.yard.cat_direction = 2;
    g.yard.cat_x = 300;
    g.yard.cat_cycle = 60;
    g.yard.dog_x = 304;
    g.sim.seed(16); // S16 turns the cat. S64 interrupts the chase.
    StepInput input{};
    sim_cat(g, input);
    CHECK(g.yard.cat_on == 1);
    CHECK(g.sim.state() == 64);
    CHECK(g.audio.size() == 1);
    if (!g.audio.empty()) CHECK(g.audio.back().cue == AudioCue::meow);
}

void bark() {
    Simulation g;
    g.sim.seed(1);
    StepInput input{};
    input.mac = 30;
    make_bark(g, input, 1);
    CHECK(g.audio.size() == 1);
    CHECK(g.sim.state() == 2);
    CHECK(g.yard.dog_bark_delay == 92);
    make_bark(g, input, 1);
    CHECK(g.audio.size() == 1 && g.yard.dog_bark_delay == 92 && g.sim.state() == 2);
    g.yard.dog_bark_delay = 93;
    input.mac = 93;
    make_bark(g, input, 2);
    CHECK(g.audio.size() == 1 && g.yard.dog_bark_delay == 93 && g.sim.state() == 2);
    input.mac = 96;
    make_bark(g, input, 2);
    CHECK(g.audio.size() == 2 && g.yard.dog_bark_delay == 160 && g.sim.state() == 4);
    g.controls.effects = 0;
    input.mac = 161;
    make_bark(g, input, 1);
    CHECK(g.audio.size() == 2 && g.yard.dog_bark_delay == 229 && g.sim.state() == 8);
}

void crossing() {
    for (bool enter : {false, true}) {
        Simulation g;
        g.controls.tool = game_tool::normal;
        const auto destination = enter ? i16{2} : i16{1};
        g.black.nest.holes[20] = 30;
        g.black.nest.terrain[20][0] = 0x18;
        g.surface.terrain[30][20] = 0x50;
        if (enter) {
            set_player_life(g, 1, 29, 20, 0x10, 2, 255);
            order_player(g, 1, 30, 20, false);
        } else {
            set_player_life(g, 2, 20, 1, 0x10, 0, 255);
            order_player(g, 2, 20, 0, false);
        }
        do_ant_move_y(g);
        CHECK(g.player.plane == destination);
        CHECK(g.player.move == 0);
    }
}

void fight() {
    Simulation g;
    g.type = game_type::quick;
    g.sim.seed(1);
    auto& nest = g.black.nest;
    set_player_life(g, 2, 20, 10, 0x10, 2, 255);
    nest.terrain[20][10] = 0x2e;
    nest.ants.end = 1;
    nest.ants.x[0] = 21;
    nest.ants.y[0] = 10;
    nest.life[21][10] = nest.ants.type[0] = 0x90;
    g.controls.invincible = 1;
    yellow_fight(g, 2, 0);
    CHECK(g.red.killed == 1 && !nest.ants.type[0] && !nest.life[21][10]);
    CHECK(nest.life[20][10] == 255);
    // The winner's marker digs once, consuming the only S draw.
    CHECK(nest.dug == 1);
    CHECK(g.sim.state() == 2);
}

void predator_frames() {
    // Predator death spends the song draw and preserves the entrance.
    Simulation g;
    g.type = game_type::quick;
    g.sim.seed(1);
    g.controls.picture_dialogs = g.controls.music = 0;
    set_player_life(g, 1, 20, 20, 0x10, 2, 255);
    g.surface.terrain[20][20] = 0x50;
    yellow_death(g, 2);
    CHECK(g.over && g.black.eaten == 1 && !g.surface.life[20][20]);
    CHECK(g.surface.terrain[20][20] == 0x50);
    CHECK(g.sim.state() == 2);
}

void insanity() {
    Simulation g;
    g.type = game_type::quick;
    g.sim.seed(1);
    g.controls.picture_dialogs = 0;
    auto& nest = g.black.nest;
    set_player_life(g, 2, 20, 10, 0x10, 2, 255);
    nest.terrain[20][10] = 0x2e;
    yellow_death(g, 8);
    CHECK(g.over && g.black.expired == 1 && !nest.life[20][10]);
    CHECK(nest.terrain[20][10] == 0x2e);
    CHECK(g.runtime.state() == 1);
    CHECK(g.sim.state() == 2); // death song only
}

void bystander() {
    // presentation/animation_probe.py, insanity_occupied_neighbor
    Simulation g;
    g.controls.picture_dialogs = 0;
    g.type = game_type::quick;
    g.sim.seed(0x1234);
    auto& nest = g.black.nest;
    for (auto& column : nest.terrain) column.fill(0x20);
    nest.terrain[20][20] = nest.terrain[21][20] = 0;
    nest.life[21][20] = 0x12;
    set_player_life(g, 2, 20, 20, 0x10, 2, 255);
    yellow_death(g, 8);
    CHECK(g.over && !nest.dug);
    CHECK(nest.life[21][20] == 0x12);
}

void tool_sounds() {
    auto g = world();
    g.controls.experiment_subtypes[1] = 1;
    experiment::wall(g, 10, 10, 10, 10, false);
    CHECK(g.surface.terrain[10][10] == 0x53);
    CHECK(g.sim.state() == 2);
    g.sim.seed(1);
    experiment::kill(g, 1, 30, 20);
    SimRng sequence(1);
    for (int i = 0; i < 16; ++i) sequence.rand8();
    CHECK(g.sim == sequence);
    CHECK(g.audio.size() == 9);
    // ExpKillAnts can encounter the terrain code without a live pit.
    g.controls.experiment_subtypes[6] = 1;
    g.surface.terrain[30][20] = 0x38;
    experiment::kill(g, 1, 30, 20);
    CHECK(g.surface.terrain[30][20] == 0x38 && !g.creatures.lions.end);
    CHECK(g.sim == sequence);
}

void chatter() {
    auto g = world();
    init_spider(g);
    g.controls.silly = 1;
    auto& s = g.creatures.spider;
    s.mode = 3;
    s.burp_count = 1;
    g.surface.terrain_set = 1;
    move_spider(g);
    CHECK(s.burp_count == 10 && !s.mode);
    CHECK(!g.events.empty() && std::holds_alternative<SpiderMealCycle>(g.events.back().data));
    // DeadAntHere still rolls S(2) for the house tile.
    CHECK(g.sim.state() == 2);
}

void queens() {
    auto g = world();
    g.runtime.seed(321);
    generate_game(g, game_type::experimental);
    CHECK(g.controls.lay_down_queen == 1);
    set_queen_mode(g, 0);
    sim_colonies(g);
    CHECK(!g.controls.lay_down_queen);
    generate_game(g, game_type::experimental);
    CHECK(g.controls.lay_down_queen == 1);
}

void dying_scan() {
    auto g = world();
    init_spider(g);
    auto& s = g.creatures.spider;
    s.mode = 5;
    for (auto& sample : g.sine) sample = i16{0};
    auto& a = g.surface.ants;
    a.end = 1;
    a.x[0] = 64;
    a.y[0] = 32;
    g.surface.life[64][32] = a.type[0] = 0x10;
    g.sim.seed(0x4000); // second draw shifts out the high bit, S4 nonzero
    CHECK(spider_scan(g) == -1);
    CHECK(a.type[0] != 0);
    CHECK(g.sim.state() == 0x4000);
}

void finished() {
    auto g = world();
    g.over = 1;
    order_recruit(g, 5);
    order_release(g, 1);
    toggle_spider(g, true);
    start_life_transfer(g);
    CHECK(g.audio.empty());
    CHECK(g.controls.tool == game_tool::normal);
    CHECK(g.creatures.spider.command == 0);
}

void death_tools() {
    for (bool transfer : {false, true}) {
        auto g = world();
        if (transfer) start_life_transfer(g);
        else target_ant(g);
        CHECK(g.clocks.paused);
        yellow_death(g, 3);
        CHECK(g.over && g.black.killed == 1);
        CHECK(g.controls.tool == game_tool::normal);
        CHECK(g.clocks.paused == 0);
    }
}

void experiment_entry() {
    auto g = world();
    g.player.health = 42;
    g.player.move = 1;
    g.player.drop_alarm = 1;
    g.player.egg_carried = 3;
    experiment::enter(g);
    const auto& p = g.player;
    CHECK(p.mode == 2 && !g.black.nest.life[20][10]);
    CHECK(p.health == 100 && !p.move && !p.drop_alarm && p.egg_carried == 253 &&
          p.plane == 1 && p.x == 64 && p.y == 32);
}

void reselect() {
    auto g = world();
    init_spider(g);
    CHECK(do_life_exchange(g, 1, 64, 32));
    g.creatures.spider.command = 7;
    CHECK(do_life_exchange(g, 1, 64, 32));
    CHECK(g.creatures.spider.command == 7);
    CHECK(g.surface.ants.end == 0);
}

void exchange_guards() {
    for (bool spider : {false, true}) {
        for (int raw : {0x90, 0x50, 0x58, 0x10}) {
            const i16 life = i16::wrap(raw);
            auto g = world();
            g.controls.special_actions = 1;
            if (spider) {
                init_spider(g);
                CHECK(do_life_exchange(g, 1, 64, 32));
            }
            auto& a = g.surface.ants;
            a.end = 1;
            a.x[0] = 12;
            a.y[0] = 11;
            g.surface.life[12][11] = a.type[0] = life;
            const auto prior = g.player;
            const bool accepted = life == 0x10;
            CHECK((do_life_exchange(g, 1, 12, 11) == 1) == accepted);
            if (accepted) {
                CHECK(!g.player.mode && g.player.plane == 1 && g.player.x == 12 && g.player.y == 11);
            } else {
                CHECK(g.player.mode == prior.mode && g.player.plane == prior.plane);
                CHECK(g.player.x == prior.x && g.player.y == prior.y && a.type[0] == life);
            }
        }
    }
}

void drop() {
    for (int raw : {8, 0x18, 0x28, 0x48}) {
        const i16 type = i16::wrap(raw);
        auto g = world();
        g.player.type = type;
        g.player.egg_carried = 3;
        CHECK(drop_player_object(g, 2, 20, 10, 21, 10) == 1);
        CHECK(g.player.type == (type == 0x48 ? i16{0x30} : i16{0x10}));
        if (type == 8) {
            CHECK(g.black.nest.ants.end == 1);
            CHECK(g.player.egg_carried == 253);
        } else if (type == 0x18) CHECK(g.black.food == 1);
        else CHECK(is_this_pebble(2, g.black.nest.terrain[21][10]));
    }
}

void zero_seed() {
    auto g = world();
    g.runtime.seed(30069); // Verified zero at [8][11], test_world_generation
    generate_game(g, game_type::experimental);
    CHECK(g.yard.seeds[8][11] == 0);
    auto one = world();
    one.type = game_type::experimental;
    rand_world(one, 1, 1, 1, 11, 8);
    CHECK(g.sim == one.sim && g.surface.terrain == one.surface.terrain);
    g.type = game_type::experimental;
    rand_world(g, 0, 1, 1, 0, 8);
    CHECK(!g.sim.state() && g.surface.terrain_set == 1);
}

void retry() {
    auto g = world();
    g.sim.seed(0);
    g.black.nest.exits[5][0] = g.red.nest.exits[5][0] = 4;
    CHECK(!get_out_b(g, 5));
    CHECK(!get_out_r(g, 5));
    CHECK(g.black.nest.exits[5][0] == 3 && g.red.nest.exits[5][0] == 3);
}

void queen_edge() {
    for (auto action : {SpecialAction::create_black_queen, SpecialAction::create_red_queen}) {
        auto g = world();
        auto& colony = action == SpecialAction::create_black_queen ? g.black : g.red;
        g.player.x = 62;
        colony.nest.terrain[62][10] = 0x2e;
        special_command(g, action, 0, {});
        CHECK(colony.queens == 0);
        CHECK(colony.nest.ants.end == 0);
        CHECK(colony.nest.terrain[62][10] == 0x2e);
        CHECK(g.sim.state() == 1);
        g.player.x = 61;
        special_command(g, action, 0, {});
        CHECK(colony.queens == 1);
    }
}

void negative_row() {
    auto g = world();
    for (auto* nest : {&g.black.nest, &g.red.nest}) {
        for (auto& col : nest->terrain) col.fill(32);
        nest->terrain[20][0] = tile_ids::nest_hole;
        smooth_edges(g, *nest, 20, -1);
        CHECK(nest->terrain[19][63] == 32);
    }
}

void footprint() {
    auto g = world();
    g.black.nest.life[0][0] = 255; // LifeA[127][64]
    g.creatures.spider.user_x = 127;
    g.creatures.spider.user_y = 64;
    foot_fall(g, 127, 63);
    CHECK(!g.over && !g.black.killed && g.sim.state() == 1);
    CHECK(g.creatures.spider.mode == 5);
}

void lion() {
    auto g = world();
    auto& lions = g.creatures.lions;
    add_ant_lion(g, 10, 0);
    g.sim.seed(4); // first S(8) selects north
    g.surface.life[9][63] = 16;
    do_ant_lions(g);
    CHECK(!g.black.eaten && !lions.mode[0] && g.sim.state() == 16);
    lions.mode[0] = 1;
    for (i16 x = 9; x <= 11; ++x) {
        g.surface.life[x][63] = 16;
        g.surface.life[x][0] = 16;
        g.surface.life[x][1] = 16;
    }
    do_ant_lions(g);
    CHECK(lions.end == 1);
}

void cross_plane() {
    auto g = world();
    for (int raw : {2, 3}) {
        const i16 plane = i16::wrap(raw);
        g.player.plane = plane;
        g.red.nest.life[0][1] = 255;
        g.surface.ants.x[1] = 254;
        g.player.move = 0;
        CHECK(!order_player(g, 1, 64, 1, false));
        CHECK(g.player.move == 1);
    }
}

void empty_experiment() {
    auto g = world();
    g.type = game_type::experimental;
    yellow_death(g, 3);
    CHECK(!g.over && g.black.killed == 1);
    CHECK(g.player.mode == 2 && !g.black.nest.life[0][0] && !g.player.move);
}

void common() {
    auto g = world();
    g.surface.life[10][10] = 0x18;
    const auto info = experiment::inspect(g, 10, 10, 0);
    CHECK(info.life == 0x18 && !info.activity);
    g.surface.terrain[10][10] = 0x48;
    g.red.food = 1;
    CHECK(experiment::change_food(g, 1, 10, 10, true));
    CHECK(g.red.food == 1 && g.surface.food == 0);
}

// All three gates run before GetStrategy. With S=1 the first shifts do
// not wrap, so the exact stream position follows from the approved draws.
void yard_sequence() {
    Simulation g;
    g.sim.seed(1);
    g.yard.cat_on = 1;
    g.yard.cat_x = 300;
    g.yard.cat_direction = 2;
    g.controls.lay_down_queen = 1;
    StepInput in{};
    in.mac = 90;
    sim_cat(g, in);
    CHECK(g.sim.state() == 8); // move, meow and sit
    make_bark(g, in, 1);
    CHECK(g.sim.state() == 16 && g.yard.dog_bark_delay == 166);
    make_bark(g, in, 1);
    CHECK(g.sim.state() == 16);
    g.clocks.yard_cycle = 0;
    sim_colonies(g);
    CHECK(g.black.swarm_delay == 1 && g.red.swarm_delay == 1 && g.sim.state() == 64);
    g.red.health = 60;
    g.red.adults = 21;
    g.red.nest.dug = 42;
    // Both attack masks pass, then S(100) sets the forced duration.
    CHECK(gstr_r(g) == 0 && g.sim.state() == 512 && g.forced_attacks == 42);
    CHECK(g.runtime.state() == 1);
}

// GstrR and StartAttack, strategy.c:229-267.
void strategy() {
    Simulation g;
    std::vector<std::string_view> calls;
    const DrawTrace trace = [&](Draw d) {
        calls.push_back(d.primitive);
        if (d.primitive == "SRand1") CHECK(d.parameter == 100);
    };
    g.sim.trace(&trace);
    g.sim.seed(32);
    g.red.adults = 21;
    g.black.adults = 21;
    g.red.castes[3] = 21;
    g.red.health = 29;
    CHECK(gstr_r(g) == 5 && g.red.fly_away == 200);
    g.red.health = 49;
    CHECK(gstr_r(g) == 4);
    g.red.health = 50;
    CHECK(gstr_r(g) == 3);
    g.red.nest.dug = 41;
    CHECK(gstr_r(g) == 2 && g.sim.state() == 32);
    g.red.nest.dug = 42;
    CHECK(gstr_r(g) == 1 && g.sim.state() == 64); // tied adults, no S128
    g.black.adults = 1;
    g.sim.seed(16);
    CHECK(gstr_r(g) == 1 && g.sim.state() == 64); // S128 is 64
    g.sim.seed(32);
    CHECK(gstr_r(g) == 0 && g.forced_attacks == 86 && g.sim.state() == 256);
    const std::vector<std::string_view> expected{
        "SRand32", "SRand32", "SRand128", "SRand32", "SRand128", "SRand1"};
    CHECK(calls == expected);
    CHECK(gstr_r(g) == 0 && g.forced_attacks == 85 && g.sim.state() == 256);
    g.forced_attacks = 0;
    g.black.queens = 1;
    g.red.health = 9;
    CHECK(gstr_r(g) == 0 && g.forced_attacks == 42 && g.sim.state() == 512);
    g.forced_attacks = 0;
    g.red.health = 50;
    g.red.adults = 101;
    g.red.nest.dug = 202;
    CHECK(gstr_r(g) == 0 && g.forced_attacks == 54);
    CHECK(calls.size() == 8); // two immediate starts, no draw on continuation
    g.sim.trace(nullptr);
    CHECK(g.sim.state() == 1024 && g.runtime.state() == 1);
    // Equal castes and R=1 give raw rand 41 and R(10)=1.
    CHECK(choose_winner(g, 0x10, 0x90, nullptr) == 0x10 && g.runtime.state() == 2745024);
    g.surface.food = 2;
    g.surface.terrain[5][6] = 0x49;
    pickup_surface_food(g, 5, 6);
    CHECK(g.surface.terrain[5][6] == 0x48 && g.sim.state() == 1024);
    pickup_surface_food(g, 5, 6);
    CHECK(!g.surface.terrain[5][6] && !g.surface.food && g.sim.state() == 2048);
    CHECK(g.red.lost == 1 && !g.black.lost);
}

void death_and_control() {
    auto g = world();
    g.type = game_type::experimental;
    start_life_transfer(g);
    yellow_death(g, 3);
    CHECK(g.player.mode == 2 && g.controls.tool == game_tool::normal);
    CHECK(!g.clocks.paused);
    g.audio.clear();
    order_release(g, 1);
    CHECK(g.audio.empty());
}

}  // namespace

int main() {
    {
        auto g = world();
        g.player.plane = 1;
        g.player.x = -1;
        CHECK(!lesson_done(g, 13, {}));
    }
    meow();
    bark();
    crossing();
    fight();
    predator_frames();
    insanity();
    bystander();
    tool_sounds();
    chatter();
    queens();
    dying_scan();
    finished();
    death_tools();
    experiment_entry();
    reselect();
    exchange_guards();
    drop();
    zero_seed();
    retry();
    queen_edge();
    negative_row();
    footprint();
    lion();
    cross_plane();
    empty_experiment();
    common();
    yard_sequence();
    strategy();
    death_and_control();
    return simant_test::result();
}
