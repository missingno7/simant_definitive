#include "policies.hpp"
#include "check.hpp"
#include "simant/black_nest.hpp"
#include "simant/controls.hpp"
#include "simant/creatures.hpp"
#include "simant/engine.hpp"
#include "simant/experiment.hpp"
#include "simant/life_tiles.hpp"
#include "simant/orders.hpp"
#include "simant/presentation.hpp"
#include "simant/red_nest.hpp"
#include "simant/spider.hpp"
#include "simant/strategy.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/surface_ants.hpp"
#include "simant/yard.hpp"
#include "simant/yellow_ant.hpp"

using namespace simant;
using simant_test::Fixture;

namespace {
struct Rolls : DrawSink {
    unsigned s{}, r{};
    void record(Draw d) override {
        if (d.stream == 'S') ++s;
        else ++r;
    }
};

// Run the same directed inputs with the defaults and with the actual Engine policies.
struct Case {
    Rules rules;
    bool product;
    Rolls* rolls{};

    void configure(Simulation& g) const {
        g.sim.trace(rolls);
        g.runtime.trace(rolls);
    }

    Fixture<Simulation> world() const {
        Fixture<Simulation> g(rules);
        configure(g);
        g.type = game_type::quick;
        g.controls.tool = game_tool::normal;
        g.sim.seed(1);
        set_player_life(g, 2, 20, 10, 0x10, 2, 255);
        return g;
    }

    void meow() const {
        auto g = world();
        g.yard.cat_on = 1;
        g.yard.cat_direction = 2;
        g.yard.cat_x = 300;
        g.yard.cat_cycle = 60;
        g.yard.dog_x = 304;
        g.sim.seed(16); // S16 = 0, S64 = 0 or DOS S16 = 0, too early to sit
        YardInput input{};
        sim_cat(g, input);
        CHECK(g.yard.cat_on == (product ? i16{1} : i16{3}));
        CHECK(g.sim.state() == 64);
        CHECK(g.audio.size() == (product ? 1u : 0u));
        if (product && !g.audio.empty()) CHECK(g.audio.back().id == 13);
    }

    void bark() const {
        Fixture<Game> g(rules);
        configure(g);
        g.sim.seed(1);
        g.view.mode = 1;
        g.schedule.clock.tick = 10;
        ActionInput action{u8{0}, {false, {}, &g.schedule.clock}};
        YardInput input{action};
        make_bark(g, input, 1, 5);
        CHECK(g.audio.size() == (product ? 1u : 0u));
        CHECK(g.sim.state() == (product ? u16{2} : u16{1}));
        CHECK(g.yard.dog_bark_delay == (product ? i32{92} : i32{0}));
        g.view.mode = 0;
        make_bark(g, input, 1, 5);
        CHECK(g.audio.size() == 1 && g.yard.dog_bark_delay == 92 && g.sim.state() == 2);
        g.yard.dog_bark_delay = 93;
        g.schedule.clock.tick = 31;
        make_bark(g, input, 2, 5);
        CHECK(g.audio.size() == 1 && g.yard.dog_bark_delay == 93 && g.sim.state() == 2);
        ++g.schedule.clock.tick;
        make_bark(g, input, 2, 5);
        CHECK(g.audio.size() == 2 && g.yard.dog_bark_delay == 160 && g.sim.state() == 4);
    }

    void crossing() const {
        for (bool enter : {false, true}) {
            Fixture<Game> g(rules);
            configure(g);
            g.controls.tool = game_tool::normal;
            g.view.plane = enter ? i16{2} : i16{1};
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
            ActionInput input{u8{0}, {false, {}, &g.schedule.clock}};
            do_ant_move_y(g, input);
            CHECK(g.player.plane == g.view.plane);
            CHECK((g.player.move == 0) == product);
        }
    }

    void fight() const {
        Fixture<Game> g(rules);
        configure(g);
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
        ActionInput input{u8{0}, {false, {}, &g.schedule.clock}};
        yellow_fight(g, 2, 0, input);
        CHECK(g.red.killed == 1 && !nest.ants.type[0] && !nest.life[21][10]);
        CHECK(nest.life[20][10] == 255);
        // The winner's own marker still digs. Only the six frame coins and
        // six rotations disappear. The ordinary dig takes one S draw.
        CHECK(nest.dug == 1);
        CHECK(g.sim.state() == (product ? u16{2} : u16{8192}));
    }

    void predator_frames() const {
        // Background, no song cut, matching the eight-frame fight_kind2 probe.
        Fixture<Game> g(rules);
        configure(g);
        g.type = game_type::quick;
        g.sim.seed(1);
        g.controls.picture_dialogs = g.controls.music = 0;
        set_player_life(g, 1, 20, 20, 0x10, 2, 255);
        g.surface.terrain[20][20] = 0x50;
        i32 ticks[24]{};
        i32 now = 0;
        for (auto& sample : ticks) sample = (now += 3);
        ActionInput input{u8{0}, {false, ticks}};
        const i16 draws[] = {0};
        input.modal_edit_draws = draws;
        yellow_death(g, 2, input);
        CHECK(g.over && g.black.eaten == 1 && !g.surface.life[20][20]);
        CHECK(g.surface.terrain[20][20] == (product ? i16{0x50} : i16{0x3c}));
        CHECK(g.sim.state() == (product ? u16{2} : u16{512}));
    }

    void insanity() const {
        Fixture<Game> g(rules);
        configure(g);
        g.type = game_type::quick;
        g.sim.seed(1);
        g.controls.picture_dialogs = 0;
        auto& nest = g.black.nest;
        set_player_life(g, 2, 20, 10, 0x10, 2, 255);
        nest.terrain[20][10] = 0x2e;
        ActionInput input{u8{0}, {false, {}, &g.schedule.clock}};
        yellow_death(g, 8, input);
        CHECK(g.over && g.black.expired == 1 && !nest.life[20][10]);
        CHECK((nest.terrain[20][10] == 0x2e) == product);
        CHECK((g.runtime.state() == 1) == product);
        if (product) CHECK(g.sim.state() == 2); // death song only
    }

    void bystander() const {
        // presentation/animation_probe.py, insanity_occupied_neighbor
        Fixture<Game> g(rules);
        configure(g);
        g.controls.picture_dialogs = 0;
        g.type = game_type::quick;
        g.sim.seed(0x1234);
        auto& nest = g.black.nest;
        for (auto& column : nest.terrain) column.fill(0x20);
        nest.terrain[20][20] = nest.terrain[21][20] = 0;
        nest.life[21][20] = 0x12;
        set_player_life(g, 2, 20, 20, 0x10, 2, 255);
        ActionInput input{u8{0}, {false, {}, &g.schedule.clock}};
        yellow_death(g, 8, input);
        CHECK(g.over && !nest.dug);
        CHECK(nest.life[21][20] == (product ? i16{0x12} : i16{0}));
    }

    void tool_sounds() const {
        auto g = world();
        g.controls.experiment_subtypes[1] = 1;
        experiment::wall(g, 10, 10, 10, 10, false);
        CHECK(g.surface.terrain[10][10] == 0x53);
        CHECK(g.sim.state() == (product ? u16{2} : u16{4}));
        g.sim.seed(1);
        experiment::kill(g, 1, 30, 20);
        SimRng sequence(1);
        for (int i = 0; i < (product ? 16 : 24); ++i) sequence.rand8();
        CHECK(g.sim == sequence);
    }

    void chatter() const {
        auto g = world();
        init_spider(g);
        g.controls.silly = 1;
        auto& s = g.creatures.spider;
        s.mode = 3;
        s.burp_count = 1;
        g.surface.terrain_set = 1;
        move_spider(g, {});
        CHECK(s.burp_count == 10 && !s.mode);
        // DeadAntHere still rolls S(2) for the house tile in both cases.
        CHECK(g.sim.state() == (product ? u16{2} : u16{4}));
    }

    void queens() const {
        auto g = world();
        g.runtime.seed(321);
        generate_game(g, game_type::experimental);
        CHECK((g.controls.lay_down_queen == 1) == product);
        set_queen_mode(g, 0);
        sim_colonies(g);
        CHECK(!g.controls.lay_down_queen);
        generate_game(g, game_type::experimental);
        CHECK((g.controls.lay_down_queen == 1) == product);
    }

    void dying_scan() const {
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
        CHECK(spider_scan(g, {}) == (product ? i16{-1} : i16{0}));
        CHECK((a.type[0] != 0) == product);
        CHECK((g.sim.state() == 0x4000) == product);
    }

    void finished() const {
        auto g = world();
        g.over = 1;
        order_recruit(g, 5);
        order_release(g, 1);
        toggle_spider(g, true);
        start_life_transfer(g);
        CHECK(g.audio.empty() == product);
        CHECK((g.controls.tool == game_tool::normal) == product);
        CHECK((g.creatures.spider.command == 0) == product);
    }

    void death_tools() const {
        for (bool transfer : {false, true}) {
            auto g = world();
            if (transfer) start_life_transfer(g);
            else target_ant(g);
            CHECK(g.clocks.paused);
            yellow_death(g, 3, {});
            CHECK(g.over && g.black.killed == 1);
            CHECK((g.controls.tool == game_tool::normal) == product);
            CHECK((g.clocks.paused == 0) == product);
        }
    }

    void experiment_entry() const {
        auto g = world();
        g.player.health = 42;
        g.player.move = 1;
        g.player.drop_alarm = 1;
        g.player.egg_carried = 3;
        experiment::enter(g);
        const auto& p = g.player;
        CHECK(p.mode == 2 && !g.black.nest.life[20][10]);
        if (product) CHECK(p.health == 100 && !p.move && !p.drop_alarm && p.egg_carried == 253 &&
                           p.plane == 1 && p.x == 64 && p.y == 32);
        else CHECK(p.health == 42 && p.move && p.drop_alarm && p.egg_carried == 3 && p.plane == 2);
    }

    void reselect() const {
        auto g = world();
        init_spider(g);
        CHECK(do_life_exchange(g, 1, 64, 32, u8{0}));
        g.creatures.spider.command = 7;
        CHECK(do_life_exchange(g, 1, 64, 32, u8{0}));
        CHECK((g.creatures.spider.command == 7) == product);
        CHECK((g.surface.ants.end == 0) == product);
    }

    void exchange_guards() const {
        for (int raw : {0x90, 0x50, 0x10}) {
            const i16 life = i16::wrap(raw);
            auto g = world();
            g.controls.special_actions = 1;
            auto& a = g.surface.ants;
            a.end = 1;
            a.x[0] = 12;
            a.y[0] = 11;
            g.surface.life[12][11] = a.type[0] = life;
            const bool accepted = life == 0x10 || !product;
            CHECK((do_life_exchange(g, 1, 12, 11, u8{9}) == 1) == accepted);
            CHECK((g.player.plane == 1) == accepted);
        }
    }

    void drop() const {
        for (int raw : {8, 0x18, 0x28}) {
            const i16 type = i16::wrap(raw);
            auto g = world();
            g.player.type = type;
            g.player.egg_carried = 3;
            CHECK(drop_player_object(g, 2, 20, 10, 21, 10, u8{9}) == 1);
            constexpr i16 worker = 0x10;
            CHECK(g.player.type == (product ? worker : type));
            if (type == 8) {
                CHECK(g.black.nest.ants.end == 1);
                CHECK(g.player.egg_carried == (product ? i16{253} : i16{3}));
            } else if (type == 0x18) CHECK(g.black.food == 1);
            else CHECK(is_this_pebble(2, g.black.nest.terrain[21][10]));
        }
    }

    void zero_seed() const {
        auto g = world();
        g.runtime.seed(30069); // Verified zero at [8][11], test_world_generation
        if (product) generate_game(g, game_type::experimental);
        else CHECK_FAULT(generate_game(g, game_type::experimental));
        CHECK(g.yard.seeds[8][11] == 0);
        if (product) {
            auto one = world();
            one.type = game_type::experimental;
            rand_world(one, 1, 1, 1, 11, 8);
            CHECK(g.sim == one.sim && g.surface.terrain == one.surface.terrain);
        } else CHECK(!g.sim.state());
        g.type = game_type::experimental;
        rand_world(g, 0, 1, 1, 0, 8);
        CHECK(!g.sim.state() && g.surface.terrain_set == 1);
    }

    void retry() const {
        auto g = world();
        g.sim.seed(0);
        g.black.nest.exits[5][0] = g.red.nest.exits[5][0] = 4;
        if (product) {
            CHECK(!get_out_b(g, 5, {}));
            CHECK(!get_out_r(g, 5));
        } else {
            CHECK_FAULT(get_out_b(g, 5, {}));
            CHECK_FAULT(get_out_r(g, 5));
        }
        CHECK(g.black.nest.exits[5][0] == 3 && g.red.nest.exits[5][0] == 3);
    }

    void queen_edge() const {
        for (auto cheat : {Cheat::create_black_queen, Cheat::create_red_queen}) {
            auto g = world();
            auto& colony = cheat == Cheat::create_black_queen ? g.black : g.red;
            g.player.x = 62;
            colony.nest.terrain[62][10] = 0x2e;
            special_command(g, cheat, 0, {});
            CHECK((colony.queens == 0) == product);
            CHECK((colony.nest.ants.end == 0) == product);
            CHECK((colony.nest.terrain[62][10] == 0x2e) == product);
            CHECK((g.sim.state() == 1) == product);
            const auto before = colony.queens;
            g.player.x = 61;
            special_command(g, cheat, 0, {});
            CHECK(colony.queens == before + 1);
        }
    }

    void negative_row() const {
        auto g = world();
        for (auto* nest : {&g.black.nest, &g.red.nest}) {
            for (auto& col : nest->terrain) col.fill(32);
            nest->terrain[20][0] = tile_ids::nest_hole;
            smooth_edges(g, *nest, 20, -1);
            CHECK(nest->terrain[19][63] == (product ? i16{32} : i16{42}));
        }
    }

    void footprint() const {
        auto g = world();
        g.black.nest.life[0][0] = 255; // LifeA[127][64]
        g.creatures.spider.user_x = 127;
        g.creatures.spider.user_y = 64;
        foot_fall(g, 127, 63, {});
        CHECK((g.over == 0) == product);
        CHECK(g.creatures.spider.mode == 5);
    }

    void lion() const {
        auto g = world();
        auto& lions = g.creatures.lions;
        add_ant_lion(g, 10, 0);
        g.sim.seed(4); // first S(8) selects north
        g.surface.life[9][63] = 16;
        do_ant_lions(g, {});
        CHECK((g.black.eaten == 0) == product);
        lions.mode[0] = 1;
        for (i16 x = 9; x <= 11; ++x) {
            g.surface.life[x][63] = 16;
            g.surface.life[x][0] = 16;
            g.surface.life[x][1] = 16;
        }
        do_ant_lions(g, {});
        CHECK((lions.end == 1) == product);
    }

    void cross_plane() const {
        auto g = world();
        for (int raw : {2, 3}) {
            const i16 plane = i16::wrap(raw);
            g.player.plane = plane;
            g.red.nest.life[0][1] = 255;
            g.surface.ants.x[1] = 254;
            g.player.move = 0;
            CHECK(order_player(g, 1, 64, 1, false) != product);
            CHECK((g.player.move == 1) == product);
        }
    }

    void empty_experiment() const {
        auto g = world();
        g.type = game_type::experimental;
        yellow_death(g, 3, {});
        CHECK(!g.over && g.black.killed == 1);
        if (product) CHECK(g.player.mode == 2 && !g.black.nest.life[0][0] && !g.player.move);
        else CHECK(!g.player.mode && g.player.type == 40);
    }

    void common() const {
        auto g = world();
        g.surface.life[10][10] = 0x18;
        const auto info = experiment::inspect(g, 10, 10, 0);
        CHECK(info.life == 0x18 && !info.activity);
        g.surface.terrain[10][10] = 0x48;
        g.red.food = 1;
        CHECK(experiment::change_food(g, 1, 10, 10, true));
        CHECK(g.red.food == 1 && g.surface.food == 0);
    }
};
// All three gates run before GetStrategy. With S=1 the first shifts do
// not wrap, so the exact stream position follows from the approved draws.
void yard_sequence(Rules rules) {
    Fixture<Simulation> g(rules);
    g.sim.seed(1);
    g.yard.cat_on = 1;
    g.yard.cat_x = 300;
    g.yard.cat_direction = 2;
    g.controls.lay_down_queen = rules.automatic_queens ? i16{1} : i16{0};
    YardInput in{};
    in.action.time.mac = 90;
    sim_cat(g, in);
    unsigned shifts = rules.always_try_meow ? 3 : 2;
    CHECK(g.sim.state().raw() == (1u << shifts));
    make_bark(g, in, 1, 5);
    if (rules.emit_bark_request) {
        ++shifts;
        CHECK(g.yard.dog_bark_delay.raw() == 150 + (1 << shifts));
    }
    make_bark(g, in, 1, 5);
    g.clocks.yard_cycle = 0;
    sim_colonies(g);
    shifts += rules.automatic_queens ? 2 : 1;
    CHECK(g.black.swarm_delay.raw() == (rules.automatic_queens ? 1 : 0));
    CHECK(g.red.swarm_delay == 1 && g.sim.state().raw() == (1u << shifts));
    g.red.health = 60;
    g.red.adults = 21;
    g.red.nest.dug = 42;
    // At 3 shifts S32 fails. At 4 the second roll fails. At 5 and 6
    // both masks are zero and StartAttack takes one more shift.
    const bool attacks = shifts >= 5;
    CHECK(gstr_r(g, {}).raw() == (attacks ? 0 : 1));
    shifts += attacks ? 3 : shifts == 4 ? 2 : 1;
    CHECK(g.sim.state().raw() == (1u << shifts));
    CHECK(g.forced_attacks.raw() == (attacks ? 30 + (1 << shifts) % 100 : 0));
    CHECK(g.runtime.state() == 1);
}

// GstrR and StartAttack, strategy.c:229-267. Freeze meaningful inputs,
// including generator state, for every intervention. No DOS path supplies
// a result to the other lane.
void strategy(Rules rules) {
    Fixture<Simulation> g(rules);
    struct StrategyDraws final : DrawSink {
        std::vector<std::string_view> calls;
        void record(Draw d) override {
            calls.push_back(d.primitive);
            if (d.primitive == "SRand1") CHECK(d.parameter == 100);
        }
    } trace;
    g.sim.trace(&trace);
    g.sim.seed(32);
    g.red.adults = 21;
    g.black.adults = 21;
    g.red.castes[3] = 21;
    g.red.health = 29;
    CHECK(gstr_r(g, {}) == 5 && g.red.fly_away == 200);
    g.red.health = 49;
    CHECK(gstr_r(g, {}) == 4);
    g.red.health = 50;
    CHECK(gstr_r(g, {}) == 3);
    g.red.nest.dug = 41;
    CHECK(gstr_r(g, {}) == 2 && g.sim.state() == 32);
    g.red.nest.dug = 42;
    CHECK(gstr_r(g, {}) == 1 && g.sim.state() == 64); // tied adults, no S128
    g.black.adults = 1;
    g.sim.seed(16);
    CHECK(gstr_r(g, {}) == 1 && g.sim.state() == 64); // S128 is 64
    g.sim.seed(32);
    CHECK(gstr_r(g, {}) == 0 && g.forced_attacks == 86 && g.sim.state() == 256);
    const std::vector<std::string_view> expected{
        "SRand32", "SRand32", "SRand128", "SRand32", "SRand128", "SRand1"};
    CHECK(trace.calls == expected);
    CHECK(gstr_r(g, {}) == 0 && g.forced_attacks == 85 && g.sim.state() == 256);
    g.forced_attacks = 0;
    g.black.queens = 1;
    g.red.health = 9;
    CHECK(gstr_r(g, {}) == 0 && g.forced_attacks == 42 && g.sim.state() == 512);
    g.forced_attacks = 0;
    g.red.health = 50;
    g.red.adults = 101;
    g.red.nest.dug = 202;
    CHECK(gstr_r(g, {}) == 0 && g.forced_attacks == 54);
    CHECK(trace.calls.size() == 8); // two immediate starts, no draw on continuation
    g.sim.trace(nullptr);
    CHECK(g.sim.state() == 1024 && g.runtime.state() == 1);
    // Equal castes and R=1 give raw rand 41 and R(10)=1.
    CHECK(get_winner(g, 0x10, 0x90) == 0x10 && g.runtime.state() == 2745024);
    g.surface.food = 2;
    g.surface.terrain[5][6] = 0x49;
    pickup_surface_food(g, 5, 6);
    CHECK(g.surface.terrain[5][6] == 0x48 && g.sim.state() == 1024);
    pickup_surface_food(g, 5, 6);
    CHECK(!g.surface.terrain[5][6] && !g.surface.food && g.sim.state() == 2048);
    CHECK(g.red.lost == 1 && !g.black.lost);
}

void death_and_control(Rules rules) {
    auto g = Case{rules, false}.world();
    g.type = game_type::experimental;
    start_life_transfer(g);
    yellow_death(g, 3, {});
    CHECK((g.player.mode == 2) == rules.allow_empty_experiment);
    CHECK((!g.clocks.paused) == rules.cancel_tools_on_death);
    g.audio.clear();
    order_release(g, 1);
    CHECK(g.audio.empty() == (rules.allow_empty_experiment && rules.reject_finished_orders));
}

// Use the very same assertions with the rule absent, alone, and in every
// pair. Testing the other 21 sites as well catches accidental shared flags.
void exercise(Rules rules, bool log = false) {
    strategy(rules);
    yard_sequence(rules);
    death_and_control(rules);
    auto site = [&](bool enabled, void (Case::*probe)() const) {
        Rolls rolls;
        (Case{rules, enabled, &rolls}.*probe)();
        if (log) std::printf(" %u/%u", rolls.s, rolls.r);
    };
    site(rules.always_try_meow, &Case::meow);
    site(rules.finish_crossing, &Case::crossing);
    site(rules.omit_fight_frames, &Case::fight);
    site(rules.omit_insanity_frames, &Case::insanity);
    site(rules.emit_bark_request, &Case::bark);
    site(rules.omit_tool_pitch, &Case::tool_sounds);
    site(rules.omit_chatter_roll, &Case::chatter);
    site(rules.automatic_queens, &Case::queens);
    site(rules.skip_dying_scan, &Case::dying_scan);
    site(rules.reject_finished_orders, &Case::finished);
    site(rules.cancel_tools_on_death, &Case::death_tools);
    site(rules.reset_experiment_body, &Case::experiment_entry);
    site(rules.keep_controlled_spider, &Case::reselect);
    site(rules.restrict_exchange, &Case::exchange_guards);
    site(rules.consume_drop, &Case::drop);
    site(rules.nonzero_yard_seed, &Case::zero_seed);
    site(rules.stop_zero_retry, &Case::retry);
    site(rules.require_queen_space, &Case::queen_edge);
    site(rules.skip_negative_row, &Case::negative_row);
    site(rules.clip_footprint, &Case::footprint);
    site(rules.bound_lion_probes, &Case::lion);
    site(rules.bound_player_probe, &Case::cross_plane);
    site(rules.allow_empty_experiment, &Case::empty_experiment);
    site(rules.omit_fight_frames, &Case::predator_frames);
    site(rules.omit_insanity_frames, &Case::bystander);
    Case{rules, false}.common();
    if (log) std::puts("");
}

}  // namespace

int main() {
    Engine engine(game_type::experimental, {123, 12345, 424242}, {});
    static_assert(!std::is_constructible_v<Engine, i16, EngineSeeds, Array<i16, 64>, Rules>);
    static_assert(!std::is_assignable_v<decltype(engine.simulation().rules()), Rules>);
    static_assert(!std::is_assignable_v<Simulation&, Simulation>);
    const auto product = engine.simulation().rules();
    exercise({}, true);
    exercise(product, true);
    for (const auto& a : simant_test::policies) {
        CHECK(product.*a.member);
        Rules single;
        single.*a.member = true;
        exercise(single);
        for (const auto& b : simant_test::policies) {
            if (&b == &a) break;
            auto pair = single;
            pair.*b.member = true;
            exercise(pair);
        }
    }
    return simant_test::result();
}
