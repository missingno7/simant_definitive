#include "continuation.hpp"
#include "script.hpp"
#include "simant/ant_lists.hpp"
#include "simant/life_tiles.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/strategy.hpp"
#include "simant/yellow_ant.hpp"
#include "simant/creatures.hpp"
#include "simant/experiment.hpp"

using namespace simant;
using namespace persistence_test;

namespace {
Engine start(GameType type = GameType::quick, unsigned seed = 2) {
    return Engine(type, {seed, 12345, 305419896}, sine());
}

void issue(Engine& e, const Command& cmd) {
    auto result = e.apply(cmd);
    if (result != Admission::allowed)
        std::fprintf(stderr, "refused command %zu reason %d\n", cmd.index(), static_cast<int>(result));
    CHECK(result == Admission::allowed);
}

void tutorial_boundaries() {
    auto practice = Engine::practice_colonies(3, 42, sine());
    auto& p = practice.fixture_state();
    CHECK(practice.state().type == GameType::full && !practice.state().tutorial);
    CHECK(p.sim.state() == (42 ^ 0x3751));
    CHECK(p.player.warn_health == 30 && p.warn_black_health == 30);
    CHECK(!p.black.stored_queens && !p.red.stored_queens && !p.red.swarm_count && !p.black.swarm_count);
    for (i16 i = 0; i < 30; ++i) {
        const auto x = p.tables.tutorial_x[i], y = p.tables.tutorial_y[i];
        CHECK(p.yard.black[x][y] == (p.tables.tutorial_black[i] << 5));
        CHECK(p.yard.red[x][y] == (p.tables.tutorial_red[i] << 5));
    }
    boundary("populated practice colonies", practice);

    auto t = start(GameType::tutorial);
    auto& w = t.fixture_state();
    w.lesson = 42;
    w.tutor_count = 7;
    CHECK(t.step());
    issue(t, LessonAction{LessonGoal::focus_map});
    CHECK(t.advance(7 * Engine::normal) == 7);
    issue(t, LessonAction{LessonGoal::focus_map, false});
    CHECK(t.step());
    CHECK(w.lesson == 42 && w.lesson_given && w.lesson_wait == 1);
    issue(t, LessonAction{LessonGoal::focus_map});
    CHECK(t.advance(8 * Engine::normal) == 8);
    CHECK(w.lesson == 43 && !w.lesson_given);
    CHECK(t.advance(7 * Engine::normal) == 7);
    drain(t);
    auto saved = reload(t, "before skipped Help");
    for (auto* engine : {&t, &saved}) {
        CHECK(engine->step());
        auto lesson = engine->state().tutorial.value();
        CHECK(lesson.number == 44 && lesson.given && lesson.waits == 0);
        CHECK(lesson.objective == LessonGoal::advance && lesson.text == 11086);
        int cards = 0;
        for (auto& ev : engine->take_events())
            if (auto* l = std::get_if<LessonGiven>(&ev.data)) {
                CHECK(l->number == 44 && l->illustration == PictureKey::lesson_help);
                ++cards;
            }
        CHECK(cards == 1);
        CHECK(engine->advance(8 * Engine::normal) == 8);
        CHECK(engine->state().tutorial->number == 45);
    }
    compare(t, saved);
}

void sweep(GameType type, unsigned seed) {
    auto a = start(type, seed);
    auto b = a;
    compare(a, b);
    for (unsigned i = 0; i < 320; ++i) {
        play(a.fixture_state(), i);
        play(b.fixture_state(), i);
        compare(a, b);
        b = reload(b, "sweep");
        CHECK(a.step());
        CHECK(b.step());
        compare(a, b);
    }
    boundary(type == GameType::quick ? "mid Quick" : "mid Full", a);
}

void relocations() {
    using Phase = Pending::Resume;
    auto check = [](const char* name, Phase phase, DeathCause cause, i16 role = 0) {
        auto e = start(GameType::full);
        auto& g = e.fixture_state();
        g.yard.black_colonies = 2;
        g.yard.black[8][6] = 3;
        ++g.clocks.game_time;
        ++g.clocks.iteration;
        if (phase == Phase::black || phase == Phase::red) {
            auto& nest = phase == Phase::black ? g.black.nest : g.red.nest;
            add_nest_ant(g, nest, 24, 20, 0x90, role, 0);
            g.ant_index = nest.ants.end - 1;
        }
        if (phase == Phase::surface) {
            add_surface_ant(g, 11, 12, 0x90, role, 0);
            g.ant_index = g.surface.ants.end - 1;
        }
        yellow_death(g, i16::wrap(static_cast<int>(cause)));
        CHECK(g.pending.has_value());
        auto& wait = g.pending.value();
        wait.resume = phase;
        wait.role = role;
        if (phase == Phase::surface || phase == Phase::black || phase == Phase::red)
            wait.slot = g.ant_index;
        wait.foot.inside = cause == DeathCause::foot;
        boundary(name, e);
    };
    check("indoor foot", Phase::yard, DeathCause::foot);
    check("mower death", Phase::yard, DeathCause::mower);
    check("spray", Phase::yard, DeathCause::spray);
    check("overwhelmed", Phase::spider, DeathCause::spider_overwhelmed);
    check("left patch", Phase::spider, DeathCause::spider_left_patch);
    check("surface", Phase::surface, DeathCause::combat, 7);
    check("loiter", Phase::surface, DeathCause::combat, 14);
    check("exit", Phase::surface, DeathCause::combat, 15);
    check("black nest", Phase::black, DeathCause::combat);
    check("black flight", Phase::black, DeathCause::combat, 14);
    check("red nest", Phase::red, DeathCause::combat);
    check("red flight", Phase::red, DeathCause::combat, 14);
    check("drowned", Phase::health, DeathCause::drowning);
    check("electrocuted", Phase::movement, DeathCause::electrocution);
}

void credit() {
    auto a = start(GameType::full);
    auto& g = a.fixture_state();
    g.yard.black_colonies = 2;
    g.yard.black[8][6] = 3;
    g.player.health = 0;
    g.player.health_countdown = 99;
    CHECK(!a.advance(UINT32_MAX - 1, UINT32_MAX));
    CHECK(!a.advance(UINT32_MAX));
    CHECK(a.pending().has_value());
    drain(a);
    auto b = reload(a, "wide credit");
    std::puts("boundary wide credit");
    const auto answer = Relocate{a.pending().value().id, {8, 6}};
    CHECK(a.apply(answer) == Admission::allowed && b.apply(answer) == Admission::allowed);
    compare(a, b);
    CHECK(a.advance(0, UINT32_MAX) == 1);
    CHECK(b.advance(0, UINT32_MAX) == 1);
    compare(a, b);
    CHECK(a.save() == b.save());
}

void environment() {
    auto e = start();
    auto& g = e.fixture_state();
    start_attack(g);
    CHECK(g.forced_attacks);
    boundary("red attack", e);
    init_water(g);
    g.yard.rain = 1;
    g.yard.rain_count = 160;
    add_nest_ant(g, g.black.nest, 28, 63, 16, 2, 0);
    add_water(g, --g.water_table);
    CHECK(g.black.nest.ants.mode[g.black.nest.ants.end - 1] == 17);
    boundary("rain and flood", e);
    auto& y = g.yard;
    y.node_number = 38;
    y.mowing = y.foot_here = 1;
    y.boy_here = 3;
    y.boy_x = 400;
    y.boy_y = 122;
    y.boy_patch_x = y.last_mow_x = 11;
    y.boy_patch_y = y.last_mow_y = 8;
    y.foot_x = 62;
    y.foot_y = 36;
    boundary("mower and foot", e);
    auto& spider = g.creatures.spider;
    spider.enabled = 1;
    spider.mode = 3;
    spider.target = -2;
    spider.eat_count = 37;
    identity::refresh(g, identity::spider);
    auto& lions = g.creatures.lions;
    if (!lions.end) add_ant_lion(g, 15, 20);
    lions.mode[0] = 1;
    lions.hold[0] = 32;
    lions.frame[0] = 4;
    identity::refresh(g, identity::pit);
    boundary("feeding and active pit", e);
}

void player() {
    auto e = start();
    auto& g = e.fixture_state();
    CHECK(e.advance(8) == 0);
    issue(e, Pause{true});
    boundary("paused", e, Pause{false});
    issue(e, Walk{{Plane::surface, 73, 1}});
    boundary("pause walk", e);
    issue(e, Stop{});
    issue(e, Pause{false});
    issue(e, Dig{{Plane::black_nest, 17, 47}});
    boundary("dig", e);
    move_player_life(g, 1, 10, 10, 16, 2);
    reset_yellow_vars(g, 1, 10, 10);
    g.surface.life[11][10] = 0;
    g.surface.terrain[11][10] = 0x48;
    set_player_health(g, 90);
    const Location target{Plane::surface, 11, 10};
    issue(e, PickUp{target});
    boundary("pick up", e);
    do_ant_move_y(g);
    CHECK(g.player.type == 24);
    boundary("carry food", e);
    issue(e, Drop{target});
    boundary("drop", e);
    do_ant_move_y(g);
    add_surface_ant(g, 11, 10, 0x10, 2, 0);
    const auto donor = subject(g, 1, g.surface.ants.end - 1);
    issue(e, RequestFood{donor});
    boundary("request food", e);
    do_ant_move_y(g);
    add_surface_ant(g, 14, 14, 0x90, 2, 0);
    const auto enemy = subject(g, 1, g.surface.ants.end - 1);
    issue(e, Attack{enemy});
    boundary("attack", e);
    issue(e, SelectTarget{Selection::body});
    boundary("body selection", e, Exchange{donor});
    issue(e, Exchange{donor});
    boundary("exchange", e);
    auto carry = [](const char* name, i16 type, i16 plane) {
        auto game = start();
        auto& world = game.fixture_state();
        if (plane == 2 && type == 40) {
            add_nest_ant(world, world.black.nest, 10, 10, type, 5, 0);
            boundary(name, game);
            return;
        }
        move_player_life(world, plane, 10, 10, type, 2);
        reset_yellow_vars(world, plane, 10, 10);
        if (type == 8) {
            world.player.egg_carried = 5;
            auto& nest = world.black.nest;
            add_nest_ant(world, nest, 11, 10, 5, 8, 0);
            identity::pickup(world, 2, nest.ants.end - 1, 0, 0);
            nest.ants.type[nest.ants.end - 1] = nest.life[11][10] = 0;
        }
        identity::refresh(world, identity::player);
        boundary(name, game);
    };
    carry("carry brood", 8, 2);
    carry("carry pebble", 40, 1);
    carry("carry dirt", 40, 2);
}

void spider_orders() {
    auto e = start();
    auto& g = e.fixture_state();
    g.surface.life[64][32] = 0;
    issue(e, Exchange{subject(g, identity::spider)});
    boundary("spider control", e);
    issue(e, SpiderWalk{{Plane::surface, 5, 6}, true});
    boundary("spider walk", e);
    add_surface_ant(g, 57, 31, 0x90, 2, 0);
    const auto prey = subject(g, 1, g.surface.ants.end - 1);
    issue(e, SelectTarget{Selection::prey});
    boundary("prey selection", e, TargetPrey{prey});
    issue(e, TargetPrey{prey});
    boundary("pursuit", e);
}

void modes() {
    auto full = start(GameType::full);
    auto& g = full.fixture_state();
    g.black.castes[3] = 2;
    issue(full, MatingFlight{});
    add_surface_ant(g, 5, 5, 0x20, 16, 0);
    boundary("mating flight", full);
    g.black.swarm_count = 6;
    g.black.stored_queens = 3;
    boundary("swarm", full);
    g.yard.black_colonies = 2;
    g.yard.black[8][6] = 3;
    issue(full, Transfer{{8, 6}});
    boundary("transfer and regeneration", full);
    for (int n : {3, 10, 23, 42, 55}) {
        auto t = start(GameType::tutorial);
        auto& w = t.fixture_state();
        w.lesson = i16::wrap(n);
        w.tutor_count = 7;
        CHECK(t.step());
        CHECK(w.lesson_given);
        if (n == 42) issue(t, LessonAction{LessonGoal::focus_map});
        boundary(("lesson " + std::to_string(n)).c_str(), t);
    }
    auto e = start(GameType::experimental);
    Location a{Plane::surface, 24, 25};
    issue(e, PaintScent{{a, a}, Scent::alarm, false});
    CHECK(e.fixture_state().controls.experiment_repeat);
    boundary("scent repeat", e, PaintScent{{a, a}, Scent::alarm, false});
    issue(e, PaintWall{{a, {a.plane, 25, 25}}, Barrier::wall});
    // Commands are atomic. Split processExp between held samples to test
    // the in-stroke cursor against an uninterrupted command.
    auto uninterrupted = start(GameType::experimental);
    issue(uninterrupted, PaintScent{{a, a}, Scent::alarm, false});
    issue(uninterrupted, PaintWall{{a, {a.plane, 25, 25}, {a.plane, 27, 25}}, Barrier::wall});
    auto& w = e.fixture_state();
    w.controls.experiment_last[0] = 25;
    drain(e);
    auto restored = reload(e, "wall stroke");
    experiment::do_tool(w, 1, 27, 25, false);
    experiment::do_tool(restored.fixture_state(), 1, 27, 25, false);
    compare(e, restored);
    drain(uninterrupted);
    CHECK(e.save() == uninterrupted.save());
    boundary("wall stroke", restored);
}

}  // namespace

int main() try {
    boundary("start", start());
    tutorial_boundaries();
    credit();
    relocations();
    environment();
    player();
    spider_orders();
    modes();
    for (auto type : {GameType::quick, GameType::full})
        for (auto seed : {2u, 119u}) sweep(type, seed);
    return simant_test::result();
} catch (const std::exception& e) {
    std::fprintf(stderr, "%s\n", e.what());
    return 1;
}
