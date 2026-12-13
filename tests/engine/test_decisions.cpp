#include <algorithm>
#include <type_traits>
#include "access.hpp"
#include "check.hpp"
#include "simant/ant_lists.hpp"
#include "simant/life_tiles.hpp"
#include "simant/yard.hpp"

using namespace simant;

namespace {
static_assert(!std::is_polymorphic_v<Simulation>);

Engine full() {
    Array<i16, 64> sine;
    for (i16 i = 0; i < 64; ++i) sine[i] = i * 512;
    Engine engine(game_type::full, {2, 12345, 305419896}, sine);
    auto& g = EngineTestAccess::state(engine);
    g.yard.black_colonies = 2;
    g.yard.black[8][6] = 3;
    g.yard.black[11][8] = 1;
    g.clocks.yard_cycle = 0;
    engine.take_transitions();
    engine.take_events();
    return engine;
}

// YellowDeath.SpecialXfer: interrupt the actual pit traversal at slot one.
void lion() {
    auto engine = full();
    auto& g = EngineTestAccess::state(engine);
    const auto id = subject(g, identity::player);
    CHECK(id != IndividualId{});
    auto& pits = g.creatures.lions;
    pits.end = 2;
    pits.mode[0] = 1;
    pits.hold[0] = 50;
    pits.frame[0] = 1;
    pits.x[1] = g.player.x;
    pits.y[1] = g.player.y;
    pits.mode[1] = 0;
    g.surface.terrain[g.player.x][g.player.y] = 0x38;
    CHECK(engine.advance(21) == 0);
    const auto wait = engine.pending();
    CHECK(wait.has_value());
    if (!wait) return;
    CHECK(wait->kind == Decision::Kind::relocation && wait->cause == 2 && wait->subject == id);
    CHECK(wait->place == patch_at(g) && !g.yard.black[11][8]);
    CHECK(g.pending->slot == 1 && g.pending->resume == Pending::Resume::lion);
    CHECK(g.clocks.iteration == 1 && g.clocks.game_time == 1);
    auto checkpoint = engine;
    auto& copy = EngineTestAccess::state(checkpoint);
    const auto hash = engine.state_hash();
    ++copy.pending->slot;
    CHECK(checkpoint.state_hash() != hash);
    --copy.pending->slot;
    CHECK(checkpoint.state_hash() == hash);
    const auto events = engine.take_events();
    CHECK(checkpoint.take_events() == events);
    CHECK(std::ranges::count(events, Event::Kind::patch_lost, &Event::kind) == 1);
    CHECK(std::ranges::any_of(events, [id](auto e) {
        return e.kind == Event::Kind::death && e.subject == id && e.number == 2;
    }));
    CHECK(!engine.order({Plane::surface, 7, 9}, true));
    CHECK(!engine.step() && !engine.advance(300));
    CHECK(!engine.acknowledge(wait->id));
    CHECK(!engine.choose_patch(wait->id + 1, 8, 6));
    CHECK(!engine.choose_patch(wait->id, 11, 8));
    CHECK(!engine.choose_patch(wait->id, -1, 8));
    CHECK(!engine.choose_patch(wait->id, 8, 16));
    CHECK(engine.take_events().empty() && engine.state_hash() == hash);
    CHECK(engine.choose_patch(wait->id, 8, 6));
    CHECK(!engine.choose_patch(wait->id, 8, 6));
    CHECK(!engine.pending() && g.yard.patch[0] == 8 && g.yard.patch[1] == 6);
    CHECK(!g.just_transferred && !g.clocks.cycle && g.clocks.game_time == 1);
    CHECK(pits.hold[1] == 50 && pits.mode[1] == 1 && pits.frame[1] == 1);
    CHECK(g.surface.terrain[pits.x[1]][pits.y[1]] == 57);
    CHECK(g.player.health == 99 && g.creatures.spider.cycle2 == 1);
    CHECK(std::ranges::count(engine.take_transitions(), Change::regenerated, &Transition::change) == 1);
    CHECK(std::ranges::count(engine.take_events(), Event::Kind::transfer, &Event::kind) == 1);
    CHECK(checkpoint.choose_patch(wait->id, 8, 6));
    CHECK(checkpoint.state_hash() == engine.state_hash());
    CHECK(engine.advance(0) == 1 && g.clocks.game_time == 2);
    CHECK(engine.advance(6) == 1 && g.clocks.game_time == 3);
}

void exhausted() {
    auto engine = full();
    auto& g = EngineTestAccess::state(engine);
    g.player.health = 0;
    g.player.health_countdown = 99;
    CHECK(!engine.step());
    const auto wait = engine.pending();
    CHECK(wait && wait->cause == 8);
    if (!wait) return;
    CHECK(engine.choose_patch(wait->id, 8, 6));
    // The health phase and creature dispatch have already run.
    CHECK(g.player.health == 100 && !g.creatures.spider.cycle2 && g.clocks.game_time == 1);
}

void footprint() {
    auto engine = full();
    auto& g = EngineTestAccess::state(engine);
    auto& yard = g.yard;
    yard.node_number = 38;
    yard.boy_here = 0;
    yard.boy_direction = 0;
    yard.boy_turn_count = 5;
    yard.boy_stand_count = 1;
    yard.boy_x = 400;
    yard.boy_y = 122;
    yard.foot_toggle = 0;
    move_player_life(g, 1, 62, 36, 0x10, 2);
    CHECK(!engine.step());
    const auto wait = engine.pending();
    CHECK(wait && wait->cause == 5);
    if (!wait) return;
    CHECK(g.pending->foot.scan && !g.pending->foot.inside);
    CHECK(g.pending->x == 62 && g.pending->y == 37);
    CHECK(engine.choose_patch(wait->id, 8, 6));
    CHECK(g.clocks.yard_cycle == 1 && g.clocks.game_time == 1);
    CHECK(g.creatures.spider.cycle2 == 1 && g.player.health == 99);
}

void feeding() {
    auto engine = full();
    auto& g = EngineTestAccess::state(engine);
    auto& spider = g.creatures.spider;
    spider.enabled = 1;
    spider.mode = 3;
    spider.target = -1;
    spider.x = 16 * 45;
    spider.y = 16 * 31;
    g.creatures.lions.end = g.creatures.lions.initial = 0;
    CHECK(!engine.step());
    const auto wait = engine.pending();
    CHECK(wait && wait->cause == 1);
    if (!wait) return;
    CHECK(g.pending->x == 45 && g.pending->y == 31);
    CHECK(engine.choose_patch(wait->id, 8, 6));
    CHECK(spider.target == -2 && spider.eat_count == 49 && !spider.mode);
    CHECK(!spider.cycle2 && !spider.corpse_base);
    CHECK(g.player.health == 99);
}

// DoAntMoveY resumes after YellowFight, past the health phase. The
// transfer puts the new worker in the nest before the order is cleared.
void player_attack() {
    auto engine = full();
    auto& g = EngineTestAccess::state(engine);
    auto& p = g.player;
    const auto id = subject(g, identity::player);
    const i16 x = p.x + 1, y = p.y;
    g.surface.terrain[x][y] = 0;
    add_surface_ant(g, x, y, 0xb0, 13, 0);
    engine.order(cell_at(1, x, y), true);
    CHECK(p.command == 3 && p.move);
    CHECK(!engine.step());
    const auto wait = engine.pending();
    CHECK(wait && wait->cause == 0 && wait->subject == id);
    if (!wait) return;
    CHECK(g.pending->resume == Pending::Resume::movement && p.started_fight);
    CHECK(engine.choose_patch(wait->id, 8, 6));
    CHECK(!p.started_fight && !p.move && !p.command && p.plane == 2);
    CHECK(p.health == 100 && g.clocks.game_time == 1 && !engine.pending());
    const auto events = engine.take_events();
    CHECK(std::ranges::count(events, Event::Kind::fight, &Event::kind) == 1);
    CHECK(std::ranges::count(events, Event::Kind::death, &Event::kind) == 1);
}

void victory() {
    auto engine = full();
    auto& g = EngineTestAccess::state(engine);
    g.yard.for_sale = 1;
    g.red.adults = 0;
    g.yard.red = {};
    g.clocks.yard_cycle = 31;
    CHECK(!engine.step());
    auto wait = engine.pending();
    CHECK(wait && wait->kind == Decision::Kind::payoff);
    if (!wait) return;
    CHECK(!engine.choose_patch(wait->id, 8, 6));
    CHECK(engine.acknowledge(wait->id));
    CHECK(!engine.acknowledge(wait->id));
    wait = engine.pending();
    CHECK(wait && wait->kind == Decision::Kind::result);
    CHECK(engine.over() && engine.black_won() && g.clocks.game_time == 1);
    const auto events = engine.take_events();
    CHECK(std::ranges::count(events, Event::Kind::result, &Event::kind) == 1);
    CHECK(std::ranges::count(events, Event::Kind::payoff, &Event::kind) == 1);
    CHECK(wait && engine.acknowledge(wait->id));
    CHECK(!engine.pending() && !engine.step());
}
}  // namespace

int main() {
    lion();
    exhausted();
    footprint();
    feeding();
    player_attack();
    victory();
    return simant_test::result();
}
