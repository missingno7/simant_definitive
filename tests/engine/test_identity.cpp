#include "simant/engine.hpp"
#include "simant/step.hpp"
#include <algorithm>
#include "check.hpp"
#include "roster.hpp"
#include "simant/ant_lists.hpp"
#include "simant/black_nest.hpp"
#include "simant/creatures.hpp"
#include "simant/engine.hpp"
#include "simant/experiment.hpp"
#include "simant/life_tiles.hpp"
#include "simant/red_initiator.hpp"
#include "simant/red_nest.hpp"
#include "simant/spider.hpp"
#include "simant/surface_ants.hpp"
#include "simant/world_generation.hpp"
#include "simant/yard.hpp"
#include "simant/yellow_ant.hpp"

using namespace simant;
namespace {

struct World : Simulation {
    World() {
        identity::begin(*this);
        player.mode = 2;
        for (auto& word : sine) word = i16{0};
    }
    Individual at(Plane plane, int x, int y, Caste caste, Species kind = Species::ant) const {
        for (const auto& a : identity::individuals(*this))
            if (a.kind == kind && a.cell == Location{plane, x, y} && a.caste == caste) return a;
        throw Fault("missing individual at expected location");
    }
    Individual body(IndividualId id) const {
        for (const auto& a : identity::individuals(*this)) if (a.id == id) return a;
        throw Fault("lost individual");
    }
    bool fact(IndividualId id, Change change, Cause cause = Cause::none) const {
        return std::ranges::any_of(identities.events, [&](const Transition& e) {
            return e.subject == id && e.change == change && (cause == Cause::none || e.cause == cause);
        });
    }
    IndividualId start_player() {
        player.reborn_x = 20;
        player.reborn_y = 10;
        init_yellow_ant(*this);
        return at(Plane::black_nest, 20, 10, Caste::worker).id;
    }
};

constexpr Plane A = Plane::surface, B = Plane::black_nest, R = Plane::red_nest;

// AddAntToAList, RemoveFromAList, SetAntIndex, CompactListA, MakeRedInitiator.
void lists() {
    World g;
    add_surface_ant(g, 9, 8, 18, 2, 0);
    add_surface_ant(g, 10, 8, 0, 0, 0);
    add_surface_ant(g, 11, 8, 0x92, 0, 0);
    const auto one = g.at(A, 9, 8, Caste::worker).id;
    const auto red = g.at(A, 11, 8, Caste::worker).id;
    CHECK(g.fact(one, Change::created, Cause::placement));
    CHECK(identity::individuals(g).size() == 2);
    identity::drain(g);
    remove_surface_ant(g, 0);
    CHECK(g.fact(one, Change::removed) && !g.surface.ants.type[0]);
    compact_surface_list(g);
    CHECK(g.surface.ants.end == 1 && g.surface.ants.x[0] == 11);
    g.black.adults = 30;
    make_red_initiator(g);
    CHECK(g.at(A, 11, 8, Caste::soldier).id == red);
    CHECK(g.fact(red, Change::changed_activity, Cause::conversion));
    CHECK(g.fact(red, Change::turned));
    set_ant_index(g, 1, 0, 11, 8, 0, 0, 0);
    CHECK(g.fact(red, Change::removed));
    set_ant_index(g, 1, 0, 11, 8, 3, 0, 0);
    const auto revived = g.at(A, 11, 8, Caste::brood).id;
    CHECK(revived != red && g.fact(revived, Change::created, Cause::stale_record));
}

// AddBlackAnts, AddRedAnts, BuildAntListA. A tile at capacity can
// survive for a later rebuild. Replacing it with the same byte ends it.
void seeds() {
    World g;
    g.sim.seed(0);
    add_ants(g, Side::black, 1);
    auto first = g.at(A, 0, 16, Caste::soldier);
    CHECK(first.form == Form::body && g.fact(first.id, Change::changed_form));
    CHECK(std::ranges::count(g.identities.events, Change::created, &Transition::change) == 1);
    while (g.surface.ants.end < 1000) add_surface_ant(g, 1, 1, 0, 0, 0);
    identity::drain(g);
    add_ants(g, Side::red, 1);
    add_ants(g, Side::black, 1);
    auto red = g.at(A, 127, 16, Caste::soldier);
    auto black = g.at(A, 0, 17, Caste::soldier);
    CHECK(red.form == Form::tile && black.form == Form::tile);
    CHECK(g.fact(red.id, Change::created) && g.fact(black.id, Change::created));
    identity::drain(g);
    set_life(g, 1, 0, 17, g.surface.life[0][17]);
    CHECK(g.fact(black.id, Change::removed, Cause::overwrite));
    build_surface_list(g);
    CHECK(g.body(red.id).form == Form::body && g.fact(red.id, Change::changed_form));
    CHECK(!g.fact(red.id, Change::created) && g.fact(first.id, Change::removed));
    CHECK(g.at(A, 0, 17, Caste::soldier).id != black.id);
}

// GetOutB restores a temporarily cleared type on failure. ClearLifeB
// then destroys every matching record even when only one is visible.
void blocked_exit() {
    World g;
    auto& b = g.black.nest;
    add_nest_ant(g, b, 5, 1, 18, 6, 0);
    auto worker = g.at(B, 5, 1, Caste::worker).id;
    b.terrain[5][0] = 24;
    b.holes[5] = 40;
    for (i16 x = 39; x <= 41; ++x)
        for (i16 y = 4; y <= 6; ++y) g.surface.terrain[x][y] = 80;
    identity::drain(g);
    CHECK(!get_out_b(g, 5));
    CHECK(b.ants.type[0] == 18 && g.body(worker).activity == Activity::random);
    CHECK(g.fact(worker, Change::changed_activity) && !g.fact(worker, Change::removed));
    add_nest_ant(g, b, 5, 1, 0x32, 0, 0);
    auto soldier = g.at(B, 5, 1, Caste::soldier).id;
    experiment::clear_life(g, b, 5, 1);
    CHECK(g.fact(worker, Change::removed, Cause::edit) && g.fact(soldier, Change::removed, Cause::edit));
    CHECK(identity::individuals(g).empty());
}

// GoInNest, TryMoveDirB and GetOutB. The same record can run in both lists.
void crossing() {
    World g;
    add_surface_ant(g, 14, 8, 18, 6, 37);
    const auto id = g.at(A, 14, 8, Caste::worker).id;
    go_in_nest(g, 14, 8, 0);
    CHECK(g.at(B, 8, 1, Caste::worker).id == id && g.fact(id, Change::changed_plane));
    identity::drain(g);
    CHECK(try_move_dir_b(g, 8, 1, 2));
    CHECK(g.at(B, 9, 1, Caste::worker).id == id && g.fact(id, Change::moved));
    auto& b = g.black.nest;
    b.terrain[9][0] = 24;
    b.holes[9] = 42;
    CHECK(get_out_b(g, 9));
    CHECK(g.at(A, 42, 8, Caste::worker).id == id && g.fact(id, Change::changed_plane));

    // ExitHole writes 1000, packs out slot 0, then promotes stale 999.
    go_in_nest(g, 42, 8, 1);
    g.ant_index = 1;
    b.holes[8] = 42;
    while (g.surface.ants.end < 1000) add_surface_ant(g, 12, 12, 0x32, 2, 0);
    identity::drain(g);
    CHECK(leave_nest_b(g, 8, 1));
    CHECK(g.fact(id, Change::removed, Cause::capacity));
    CHECK(std::ranges::any_of(g.identities.events, [](auto e) {
        return e.change == Change::created && e.cause == Cause::stale_record && e.to.x == 12;
    }));
}

// DoDigInR:887-893, including a failed B insertion.
void tunnel(bool full) {
    World g;
    auto& r = g.red.nest;
    if (full) for (int i = 0; i < 500; ++i) add_nest_ant(g, g.black.nest, 1, 2, 0, 0, 0);
    add_nest_ant(g, r, 8, 9, 0x92, 4, 0);
    r.exits[8][9] = 3;
    r.exits[9][9] = 2;
    r.terrain[9][9] = 20;
    const auto id = g.at(R, 8, 9, Caste::worker).id;
    do_dig_in_r(g, 8, 9, 0x92, 2);
    CHECK(g.at(B, 9, 9, Caste::worker).id == id);
    CHECK(g.fact(id, Change::moved) && g.fact(id, Change::changed_plane));
    CHECK((g.body(id).form == Form::tile) == full);
    if (full) {
        set_life(g, 2, 9, 9, 0);
        CHECK(g.fact(id, Change::removed, Cause::overwrite));
    }
}

// StartFightA picks the black attacker. DoFightA restores it without a second death.
void combat() {
    World g;
    g.controls.invincible = 1;
    add_surface_ant(g, 4, 8, 0x12, 2, 0);
    add_surface_ant(g, 5, 8, 0xb0, 7, 0);
    auto winner = g.at(A, 4, 8, Caste::worker).id;
    auto loser = g.at(A, 5, 8, Caste::soldier).id;
    start_fight_a(g, 0, 4, 8, 5, 8);
    CHECK(g.fact(loser, Change::removed, Cause::combat));
    CHECK(g.body(winner).form == Form::fight && g.fact(winner, Change::changed_form));
    identity::drain(g);
    g.ant_index = 1;
    do_fight_a(g, 1);
    CHECK(g.at(A, 5, 8, Caste::worker).id == winner && g.fact(winner, Change::changed_form));
    CHECK(!g.fact(winner, Change::removed) && !g.fact(loser, Change::removed));

    // CheckNestFightB leaves the attacker in its own slot.
    auto& b = g.black.nest;
    add_nest_ant(g, b, 7, 9, 18, 0, 0);
    add_nest_ant(g, b, 8, 9, 0x90, 7, 0);
    g.ant_index = 0;
    auto attacker = g.at(B, 7, 9, Caste::worker).id;
    auto defender = g.at(B, 8, 9, Caste::worker).id;
    CHECK(check_nest_fight_b(g, 8, 9, 18));
    const auto proxy = g.at(B, 8, 9, Caste::worker);
    CHECK(proxy.id != attacker && proxy.form == Form::fight);
    CHECK(g.fact(proxy.id, Change::created, Cause::combat) && g.fact(defender, Change::removed));
    CHECK(g.body(attacker).cell.x == 7);
}

// DoNestingB/R, CompactListB/R, SimEggB/R. R stores no age and deposits 82h.
void brood(bool black) {
    World g;
    auto& nest = (black ? g.black : g.red).nest;
    const auto plane = black ? B : R;
    const i16 bit = black ? i16{0} : i16{128};
    add_nest_ant(g, nest, 5, 9, bit + 18, 1, 0);
    add_nest_ant(g, nest, 5, 9, bit + 7, 8, 0);
    auto nurse = g.at(plane, 5, 9, Caste::worker).id;
    auto egg = g.at(plane, 5, 9, Caste::brood).id;
    if (black) do_nesting_b(g, 5, 9, 18, 2);
    else do_nesting_r(g, 5, 9, 0x92, 2);
    CHECK(g.body(egg).carrier == nurse && g.fact(egg, Change::changed_form, Cause::custody));
    compact_nest_list(g, nest);
    identity::drain(g);
    nest.life[5][9] = nest.ants.type[0];
    if (black) {
        nest.ants.status[0] = 15;
        do_nesting_b(g, 5, 9, 10, 1);
    } else do_nesting_r(g, 5, 9, 0x8a, 1);
    CHECK(g.body(egg).form == Form::body && g.fact(egg, Change::changed_form));
    CHECK(nest.ants.type[1] == (black ? i16{7} : i16{130}));
    g.ant_index = 1;
    g.controls.activity.automatic = 1;
    identity::drain(g);
    if (black) sim_egg_b(g, 5, 9);
    else for (int n = 0; n < 6; ++n) sim_egg_r(g, 5, 9);
    CHECK(g.body(egg).caste != Caste::brood && g.fact(egg, Change::changed_form, Cause::development));
    if (!black) {
        int next_phase = 3;
        for (const auto& t : g.identities.events) {
            if (t.subject != egg || t.change != Change::changed_form) continue;
            CHECK(t.cause == Cause::development);
            if (next_phase < 8) CHECK(t.caste == Caste::brood && t.brood_phase == next_phase);
            else CHECK(t.caste != Caste::brood && !t.brood_phase);
            ++next_phase;
        }
        CHECK(next_phase == 9);
    }
    CHECK(!g.fact(egg, Change::created));
}

// PickupMyEgg/DropMyEgg, DoLifeExchange, YellowDeath:625-710.
void player() {
    World g;
    auto id = g.start_player();
    auto& nest = g.black.nest;
    add_nest_ant(g, nest, 21, 10, 4, 8, 0);
    auto egg = g.at(B, 21, 10, Caste::brood).id;
    CHECK(pickup_player_egg(g, 2, 21, 10));
    CHECK(g.body(egg).carrier == id && g.fact(egg, Change::relocated));
    CHECK(drop_player_egg(g, 2, 20, 10, 21, 10));
    CHECK(g.at(B, 21, 10, Caste::brood).id == egg);
    add_surface_ant(g, 12, 8, 0x32, 0, 0);
    auto soldier = g.at(A, 12, 8, Caste::soldier).id;
    identity::drain(g);
    CHECK(do_life_exchange(g, 1, 12, 8));
    CHECK(g.body(soldier).controlled && g.fact(soldier, Change::took_control));
    CHECK(g.at(B, 20, 10, Caste::worker).id == id && g.fact(id, Change::released_control));
    yellow_death(g, 3);
    CHECK(g.fact(soldier, Change::removed) && g.fact(egg, Change::took_control));
    CHECK(g.at(B, 21, 10, Caste::soldier).id == egg);
    yellow_death(g, 3);
    CHECK(g.fact(egg, Change::removed) && g.fact(id, Change::took_control));
}

// YellowDeath captures GetBestDir inputs before the adjacent egg hatches.
void surroundings() {
    World g;
    g.start_player();
    add_nest_ant(g, g.black.nest, 21, 10, 4, 8, 0);
    set_map(g, 2, 20, 9, 0x30);
    set_map(g, 2, 19, 10, 8);
    yellow_death(g, 8);
    auto it = std::ranges::find_if(g.events, [](const Event& e) {
        return std::holds_alternative<Death>(e.data);
    });
    CHECK(it != g.events.end());
    const auto& cells = std::get<Death>(it->data).surroundings.value();
    CHECK(cells[1] == Death::Passage::blocked);
    CHECK(cells[3] == Death::Passage::rough);
    CHECK(cells[5] == Death::Passage::occupied);
    CHECK(cells[7] == Death::Passage::clear);
    CHECK(g.at(B, 21, 10, Caste::worker).controlled);
}

// YellowDeath scans the excluded suffix. The compacted egg survives separately.
void stale() {
    World g;
    const auto old = g.start_player();
    auto& b = g.black.nest;
    add_nest_ant(g, b, 2, 3, 0, 0, 0);
    add_nest_ant(g, b, 5, 6, 2, 8, 0);
    const auto egg = g.at(B, 5, 6, Caste::brood).id;
    compact_nest_list(g, b);
    yellow_death(g, 3);
    auto child = g.at(B, 5, 6, Caste::worker);
    CHECK(child.controlled && child.id != egg && child.id != old);
    CHECK(g.fact(child.id, Change::created, Cause::replacement));
    CHECK(g.body(egg).caste == Caste::brood && !g.fact(egg, Change::removed));
}

// YellowBirth:392-480, MakeBlkQueen, DoRepoFly, MaintainSwarm.
void founding() {
    World g;
    g.type = game_type::full;
    g.player.plane = 2;
    g.player.x = 10;
    g.player.y = 10;
    g.player.type = 0x40;
    g.player.direction = 2;
    g.player.mode = 0;
    identity::import_world(g);
    auto founder = g.at(B, 10, 10, Caste::new_queen).id;
    identity::drain(g);
    yellow_birth(g, 2, 8, 10, 0x10, 1);
    CHECK(g.at(B, 10, 10, Caste::queen).id == founder && g.fact(founder, Change::released_control));
    CHECK(g.black.nest.ants.end == 2 && g.black.nest.ants.type[1] == 0x6a);
    CHECK(std::ranges::count(identity::individuals(g), Caste::queen, &Individual::caste) == 1);
    auto worker = g.at(B, 8, 10, Caste::worker).id;
    CHECK(worker != founder && g.fact(worker, Change::created, Cause::birth));
    CHECK(g.fact(worker, Change::took_control));
    kill_tail_b(g, 1);
    CHECK(!g.fact(founder, Change::removed));
    add_surface_ant(g, 12, 8, 0x42, 16, 0);
    auto queen = g.at(A, 12, 8, Caste::new_queen).id;
    g.sim.seed(0);
    do_repo_fly(g, 0);
    CHECK(g.black.swarm_count == 1 && g.fact(queen, Change::removed, Cause::aggregation));
    identity::drain(g);
    maintain_swarm(g);
    CHECK(g.identities.events.empty());
}

// KillAntLion shifts pits. KillSpider merely begins the dying interval.
void creatures() {
    World g;
    g.type = game_type::quick;
    g.start_player();
    add_ant_lion(g, 8, 8);
    add_ant_lion(g, 12, 8);
    auto pit = g.at(A, 8, 8, Caste::none, Species::antlion).id;
    auto other = g.at(A, 12, 8, Caste::none, Species::antlion).id;
    kill_ant_lion(g, 0);
    CHECK(g.fact(pit, Change::removed) && g.body(other).cell.x == 12);
    init_spider(g);
    auto spider = g.at(A, 64, 32, Caste::none, Species::spider).id;
    CHECK(do_life_exchange(g, 1, 64, 32));
    CHECK(g.fact(spider, Change::took_control));
    CHECK(g.black.nest.life[20][10] == 0 && g.black.nest.ants.type[0] != 0);
    add_nest_ant(g, g.black.nest, 21, 10, 18, 2, 0);
    CHECK(do_life_exchange(g, 2, 21, 10));
    CHECK(g.fact(spider, Change::released_control));
    kill_spider(g);
    CHECK(g.body(spider).activity == Activity::dying && !g.fact(spider, Change::removed));
    g.creatures.spider.death_count = 1;
    move_spider(g);
    CHECK(g.fact(spider, Change::removed));
    init_sim_yard(g);
    g.controls.global_key = 0x8d;
    StepInput input{};
    input.mac = 100;
    sim_cat(g, input);
    auto cat = g.at(Plane::yard, 252, 25, Caste::none, Species::cat).id;
    CHECK(g.fact(cat, Change::created));
    g.yard.cat_on = 3;
    g.yard.cat_frame = 29;
    sim_cat(g, input);
    CHECK(g.fact(cat, Change::removed, Cause::departure));
}

// DoLifeExchange:716-815. A queen head can commit without its tail.
// The old Me is still controlled. The extra copy has a separate owner.
void partial_exchange() {
    World g;
    auto& p = g.player;
    p.mode = 0;
    p.plane = 2;
    p.type = 0x60;
    p.direction = 2;
    p.x = 12;
    p.y = 11;
    identity::import_world(g);
    auto queen = g.at(B, 12, 11, Caste::queen).id;
    auto& b = g.black.nest;
    add_nest_ant(g, b, 13, 11, 18, 2, 0);
    auto selected = g.at(B, 13, 11, Caste::worker).id;
    while (b.ants.end < 499) add_nest_ant(g, b, 1, 1, 0, 0, 0);
    identity::drain(g);
    CHECK(!do_life_exchange(g, 2, 13, 11));
    CHECK(b.ants.end == 500 && b.ants.type[499] == 0x62);
    CHECK(g.body(queen).controlled && !g.fact(queen, Change::released_control));
    CHECK(g.fact(selected, Change::removed, Cause::capacity));
    const auto bodies = identity::individuals(g);
    CHECK(std::ranges::count(bodies, Caste::queen, &Individual::caste) == 2);
    CHECK(std::ranges::any_of(bodies, [&](const auto& a) {
        return a.caste == Caste::queen && !a.controlled && a.id != queen && g.fact(a.id, Change::created);
    }));
}

// DeadAntHere:1242-1278 only paints terrain. DoDrownB clears the record.
// DoRepoFly:517-541 in a Quick game has no yard successor.
void losses() {
    World g;
    g.type = game_type::quick;
    g.sim.seed(0);
    add_surface_ant(g, 6, 6, 0x42, 16, 0);
    auto flier = g.at(A, 6, 6, Caste::new_queen).id;
    identity::drain(g);
    dead_ant_here(g, 6, 6, 0);
    CHECK(g.surface.terrain[6][6] == 16 && g.identities.events.empty());
    do_repo_fly(g, 0);
    CHECK(!g.black.swarm_count && g.fact(flier, Change::removed, Cause::flight));

    auto& b = g.black.nest;
    add_nest_ant(g, b, 4, 7, 18, 17, 0);
    auto victim = g.at(B, 4, 7, Caste::worker).id;
    b.terrain[4][7] = 20;
    do_drown_b(g, 4, 7, 18);
    CHECK(!b.ants.type[0] && g.fact(victim, Change::removed, Cause::drowning));
}

// InitSow:85-104 leaves the implicit sowbug in place. DoPillar:375-494
// creates one owner for every segment together. SimBird:786-848.
void visitors() {
    World g;
    g.sim.seed(123);
    init_pillar(g);
    auto retained = g.at(A, 0, 0, Caste::none, Species::sowbug).id;
    auto initial = identity::individuals(g);
    CHECK(initial.size() == 3);
    identity::drain(g);
    init_sow(g);
    for (const auto& a : initial)
        CHECK(g.fact(a.id, Change::removed) == (a.id != retained));
    do_pillar(g);
    const auto& c = g.creatures;
    auto head = g.at(A, c.pillar_x.raw(), c.pillar_y.raw(), Caste::none, Species::caterpillar);
    CHECK(g.fact(head.id, Change::created));
    CHECK(std::ranges::count(identity::individuals(g), Species::caterpillar, &Individual::kind) == 1);

    g.sim.seed(0);
    g.clocks.iteration = 1;
    g.yard.patch[0] = 5;
    g.black.swarm_count = 1;
    sim_bird(g);
    auto bird = g.at(Plane::yard, 0, 4, Caste::none, Species::bird).id;
    CHECK(g.fact(bird, Change::created, Cause::arrival));
    sim_bird(g);
    CHECK(g.body(bird).cell.x == 16 && g.fact(bird, Change::moved));
    for (int i = 0; i < 64 && g.yard.bird_on; ++i) sim_bird(g);
    CHECK(!g.yard.bird_on && g.fact(bird, Change::removed, Cause::departure));
}

// SimKidInside, SimKidOutside, SimDog, SimCat, SimBird (src/simulation/yard.c).
// Inspect the pose after movement, including a heading changed at the boundary.
void yard_motion() {
    using F = YardPose::Family;
    Engine engine(GameType::quick, {123, 12345, 424242}, {});
    auto& g = engine.fixture_state();
    auto& y = g.yard;
    auto motion = [&] { return engine.state().environment.motion; };
    y.patch[0] = 11;
    y.patch[1] = 15;
    y.node_number = 20;
    engine.take_events();
    for (int pose : {7, 8, 900, 901, 902, 6, 7}) {
        sim_kid_inside(g, {});
        const auto m = motion();
        CHECK(m.route == 20);
        CHECK(m.human.family == (pose >= 900 ? F::door : F::walking));
        CHECK(m.human.phase == pose - (pose >= 900 ? 900 : 6));
        if (pose < 900) CHECK(m.human.facing == Heading::south);
        CHECK((m.task != HumanTask::inside) == (m.progress > 2));
        if (pose == 900) CHECK(m.human.x == 172 && m.human.y == 73);
    }
    y.node_number = 21;
    y.node_count = 0;
    for (int pose : {903, 900, 1, 2}) {
        sim_kid_inside(g, {});
        CHECK(motion().human.family == (pose >= 900 ? F::door : F::walking));
        CHECK(motion().human.phase == (pose >= 900 ? pose - 900 : pose));
        if (pose < 900) CHECK(motion().human.facing == Heading::north);
    }
    std::vector<bool> door;
    for (const auto& event : engine.take_events())
        if (auto* move = std::get_if<DoorMovement>(&event.data)) door.push_back(move->opening);
    CHECK(door == std::vector<bool>({true, false, true, false}));
    y.node_number = 30;
    sim_kid_inside(g, {});
    CHECK(motion().human.family == F::absent);
    y.node_number = 38;
    y.boy_direction = y.boy_here = 1;
    y.boy_turn_count = 12;
    y.boy_x = 250;
    y.boy_y = 100;
    y.dog_direction = 3;
    y.dog_turn_count = 12;
    g.clocks.yard_cycle = 0;
    for (int phase : {0, 1, 2, 1}) {
        y.boy_stand_count = 0;
        sim_kid_outside(g, {});
        sim_dog(g, {});
        CHECK(motion().human.family == F::walking && motion().human.facing == Heading::east);
        CHECK(motion().dog.family == F::running && motion().dog.facing == Heading::west);
        CHECK(motion().human.phase == phase && motion().dog.phase == phase);
        ++g.clocks.yard_cycle;
    }
    y.foot_here = 1;
    ++g.clocks.yard_cycle;
    const auto held = motion().human;
    sim_kid_outside(g, {});
    CHECK(motion().human == held);
    y.foot_here = 0;
    y.boy_stand_count = 1;
    sim_kid_outside(g, {});
    CHECK(motion().human.family == F::standing && motion().human.facing == Heading::east);
    y.mowing = 1;
    y.boy_here = 3;
    y.last_mow_x = y.boy_patch_x;
    y.last_mow_y = y.boy_patch_y;
    sim_kid_outside(g, {});
    CHECK(motion().human.family == F::mowing && motion().human.facing == Heading::east && motion().human.phase == 1);
    for (i16 direction = 4; direction <= 5; ++direction) {
        y.dog_direction = direction;
        for (i16 phase = 0; phase <= 1; ++phase) {
            g.clocks.yard_cycle = phase;
            sim_dog(g, {});
            CHECK(motion().dog.family == (direction == 4 ? F::wagging : F::stretching));
            CHECK(motion().dog.phase == phase.raw());
            CHECK(motion().dog_direction == direction.raw());
        }
    }
    y.cat_on = 3;
    y.cat_frame = 20;
    for (int phase = 20; phase < 30; ++phase) {
        CHECK(motion().cat && motion().cat->family == F::jumping && motion().cat->phase == phase - 20);
        sim_cat(g, {});
    }
    CHECK(!motion().cat);
    y.bird_on = 2;
    y.bird_x = 490;
    y.bird_y = 50;
    y.bird_frame = 0;
    sim_bird(g);
    CHECK(motion().bird && motion().bird->family == F::flying && motion().bird->phase == 1);
    sim_bird(g);
    CHECK(motion().bird && motion().bird->phase == 0);
    sim_bird(g);
    CHECK(!motion().bird);

    Engine live(GameType::quick, {3, 12345, 305419896}, {});
    CHECK(live.advance(Engine::normal * 15) == 15);
    live.take_events();
    live.take_audio();
    live.take_transitions();
    const auto before = live.state_hash();
    const auto poses = live.state().environment.motion;
    auto restored = Engine::load(live.save(), {});
    CHECK(std::get<Engine>(restored).state().environment.motion == poses);
    CHECK(live.state_hash() == before);
}

// XferPatch:469-506 regenerates the local world. Yard actors survive.
// A native checkpoint copy keeps IDs. Unpaired LoadGame cannot recover them.
void regeneration() {
    Engine engine(GameType::full, {123, 12345, 424242}, {});
    auto& g = engine.fixture_state();
    auto snapshot = engine.individuals();
    const auto before = engine.state_hash();
    auto checkpoint = engine;
    CHECK(!engine.take_transitions().empty() && engine.take_transitions().empty());
    CHECK(engine.state_hash() == before && checkpoint.individuals() == snapshot);
    ++g.identities.next;
    CHECK(engine.state_hash() != before);
    --g.identities.next;
    CHECK(!engine.individual(IndividualId{}));
    g.yard.black_colonies = 2;
    g.yard.black[9][8] = 3;
    transfer_patch(g, 9, 8);
    auto events = engine.take_transitions();
    CHECK(std::ranges::count(events, Change::regenerated, &Transition::change) == 1);
    for (const auto& a : snapshot) {
        if (a.kind == Species::ant) CHECK(!engine.individual(a.id));
        if (a.kind == Species::dog) CHECK(engine.individual(a.id));
    }
    snapshot = engine.individuals();
    identity::import_world(g);
    for (const auto& a : snapshot) CHECK(!engine.individual(a.id));
    CHECK(std::ranges::any_of(engine.take_transitions(), [](auto e) {
        return e.change == Change::created && e.cause == Cause::load;
    }));
}

}  // namespace

int main() {
    lists();
    seeds();
    blocked_exit();
    crossing();
    tunnel(false);
    tunnel(true);
    combat();
    brood(true);
    brood(false);
    player();
    surroundings();
    stale();
    founding();
    creatures();
    partial_exchange();
    losses();
    visitors();
    yard_motion();
    regeneration();
    return simant_test::result();
}
