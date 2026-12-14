#include <algorithm>
#include <type_traits>
#include "continuation.hpp"
#include "check.hpp"
#include "simant/ant_lists.hpp"
#include "simant/life_tiles.hpp"
#include "simant/yard.hpp"

using namespace simant;

namespace {
static_assert(!std::is_polymorphic_v<Simulation>);

Engine full() {
    SineTable sine;
    for (unsigned i = 0; i < 64; ++i) sine[i] = static_cast<std::int16_t>(i * 512);
    Engine engine(GameType::full, {2, 12345, 305419896}, sine);
    auto& g = engine.fixture_state();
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
    auto& g = engine.fixture_state();
    const auto id = subject(g, identity::player);
    CHECK(id != IndividualId{});
    auto& pits = g.creatures.lions;
    identity::reset(g, identity::pit, identity::pit, Cause::generation);
    pits.end = 2;
    pits.mode[0] = 1;
    pits.hold[0] = 50;
    pits.frame[0] = 1;
    pits.x[1] = g.player.x;
    pits.y[1] = g.player.y;
    pits.mode[1] = 0;
    identity::refresh(g, identity::pit, 0);
    identity::refresh(g, identity::pit, 1);
    engine.take_transitions();
    g.surface.terrain[g.player.x][g.player.y] = 0x38;
    CHECK(engine.advance(21) == 0);
    const auto wait = engine.pending();
    CHECK(wait.has_value());
    if (!wait) return;
    persistence_test::boundary("lion", engine);
    CHECK(wait->kind == Decision::Kind::relocation && wait->cause == DeathCause::antlion && wait->subject == id);
    CHECK(wait->place == patch_at(g) && !g.yard.black[11][8]);
    CHECK(g.pending->slot == 1 && g.pending->resume == Pending::Resume::lion);
    CHECK(g.clocks.iteration == 1 && g.clocks.game_time == 1);
    auto checkpoint = engine;
    auto& copy = checkpoint.fixture_state();
    const auto hash = engine.state_hash();
    ++copy.pending->slot;
    CHECK(checkpoint.state_hash() != hash);
    --copy.pending->slot;
    CHECK(checkpoint.state_hash() == hash);
    const auto events = engine.take_events();
    CHECK(checkpoint.take_events() == events);
    CHECK(std::ranges::count_if(events, [](const Event& e) { return std::holds_alternative<PatchLost>(e.data); }) == 1);
    CHECK(std::ranges::any_of(events, [id](auto e) {
        return std::holds_alternative<Death>(e.data) && e.subject == id && std::get<Death>(e.data).cause == DeathCause::antlion;
    }));
    CHECK(engine.apply(PickUp{{Plane::surface, 7, 9}}) == Admission::decision_pending);
    CHECK(!engine.step() && !engine.advance(300));
    CHECK(engine.apply(Acknowledge{wait->id}) == Admission::wrong_decision);
    CHECK(engine.apply(Relocate{wait->id + 1, {8, 6}}) == Admission::stale_decision);
    CHECK(engine.apply(Relocate{wait->id, {11, 8}}) == Admission::no_black_colony);
    CHECK(engine.apply(Relocate{wait->id, {-1, 8}}) == Admission::outside_world);
    CHECK(engine.apply(Relocate{wait->id, {8, 16}}) == Admission::outside_world);
    CHECK(engine.take_events().empty() && engine.state_hash() == hash);
    CHECK(engine.apply(Relocate{wait->id, {8, 6}}) == Admission::allowed);
    CHECK(engine.apply(Relocate{wait->id, {8, 6}}) != Admission::allowed);
    CHECK(!engine.pending() && g.yard.patch[0] == 8 && g.yard.patch[1] == 6);
    CHECK(!g.just_transferred && !g.clocks.cycle && g.clocks.game_time == 1);
    CHECK(pits.hold[1] == 50 && pits.mode[1] == 1 && pits.frame[1] == 1);
    CHECK(g.surface.terrain[pits.x[1]][pits.y[1]] == 57);
    CHECK(g.player.health == 99 && g.creatures.spider.cycle2 == 1);
    CHECK(std::ranges::count(engine.take_transitions(), Change::regenerated, &Transition::change) == 1);
    CHECK(std::ranges::count_if(engine.take_events(), [](const Event& e) { return std::holds_alternative<Transferred>(e.data); }) == 1);
    CHECK(checkpoint.apply(Relocate{wait->id, {8, 6}}) == Admission::allowed);
    CHECK(checkpoint.state_hash() == engine.state_hash());
    CHECK(engine.advance(0) == 1 && g.clocks.game_time == 2);
    CHECK(engine.advance(6) == 1 && g.clocks.game_time == 3);
}

// SimColonies counts the remote colony before red neighbours extinguish it.
void no_destination() {
    auto engine = full();
    auto& g = engine.fixture_state();
    g.black.adults = 1;
    g.yard.red[8][6] = g.yard.red[9][6] = 1;
    sim_colonies(g);
    CHECK(g.yard.black_colonies == 2 && !g.yard.black[8][6] && !g.over);
    g.player.health = 0;
    g.player.health_countdown = 99;
    CHECK(engine.step());
    CHECK(engine.over() && !engine.black_won());
    CHECK(engine.pending() && engine.pending()->kind == Decision::Kind::result);
    auto events = engine.take_events();
    CHECK(std::ranges::count_if(events, [](const Event& e) {
        auto* pic = std::get_if<Picture>(&e.data);
        return pic && pic->text == TextKey::no_black_breeders && pic->mandatory;
    }) == 1);
    CHECK(std::ranges::none_of(events, [](const Event& e) { return std::holds_alternative<PatchLost>(e.data); }));
}

void exhausted() {
    auto engine = full();
    auto& g = engine.fixture_state();
    g.player.health = 0;
    g.player.health_countdown = 99;
    CHECK(!engine.step());
    const auto wait = engine.pending();
    CHECK(wait && wait->cause == DeathCause::starvation);
    if (!wait) return;
    auto stranded = engine;
    stranded.fixture_state().yard.black = {};
    persistence_test::drain(stranded);
    auto loaded = Engine::load(stranded.save(), persistence_test::sine());
    CHECK(std::get_if<LoadError>(&loaded) && std::get<LoadError>(loaded) == LoadError::invalid_decision);
    persistence_test::boundary("health", engine);
    CHECK(engine.apply(Relocate{wait->id, {8, 6}}) == Admission::allowed);
    // The health phase and creature dispatch have already run.
    CHECK(g.player.health == 100 && !g.creatures.spider.cycle2 && g.clocks.game_time == 1);
}

void footprint() {
    auto engine = full();
    auto& g = engine.fixture_state();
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
    CHECK(wait && wait->cause == DeathCause::foot);
    if (!wait) return;
    persistence_test::boundary("outdoor foot", engine);
    CHECK(g.pending->foot.scan && !g.pending->foot.inside);
    CHECK(g.pending->x == 62 && g.pending->y == 37);
    CHECK(engine.apply(Relocate{wait->id, {8, 6}}) == Admission::allowed);
    CHECK(g.clocks.yard_cycle == 1 && g.clocks.game_time == 1);
    CHECK(g.creatures.spider.cycle2 == 1 && g.player.health == 99);
}

void feeding() {
    auto engine = full();
    auto& g = engine.fixture_state();
    auto& spider = g.creatures.spider;
    spider.enabled = 1;
    spider.mode = 3;
    spider.target = -1;
    spider.x = 16 * 45;
    spider.y = 16 * 31;
    g.creatures.lions.end = g.creatures.lions.initial = 0;
    identity::reset(g, identity::pit, identity::pit, Cause::generation);
    CHECK(!engine.step());
    const auto wait = engine.pending();
    CHECK(wait && wait->cause == DeathCause::spider);
    if (!wait) return;
    persistence_test::boundary("spider feeding", engine);
    CHECK(g.pending->x == 45 && g.pending->y == 31);
    CHECK(engine.apply(Relocate{wait->id, {8, 6}}) == Admission::allowed);
    CHECK(spider.target == -2 && spider.eat_count == 49 && !spider.mode);
    CHECK(!spider.cycle2 && !spider.corpse_base);
    CHECK(g.player.health == 99);
}

// DoAntMoveY resumes after YellowFight, past the health phase. The
// transfer puts the new worker in the nest before the order is cleared.
void player_attack() {
    auto engine = full();
    auto& g = engine.fixture_state();
    auto& p = g.player;
    const auto id = subject(g, identity::player);
    const i16 x = p.x + 1, y = p.y;
    g.surface.terrain[x][y] = 0;
    add_surface_ant(g, x, y, 0xb0, 13, 0);
    CHECK(engine.apply(Attack{subject(g, identity::surface, g.surface.ants.end - 1)}) == Admission::allowed);
    CHECK(p.command == 3 && p.move);
    CHECK(!engine.step());
    const auto wait = engine.pending();
    CHECK(wait && wait->cause == DeathCause::combat && wait->subject == id);
    if (!wait) return;
    persistence_test::boundary("combat movement", engine);
    CHECK(g.pending->resume == Pending::Resume::movement && p.started_fight);
    CHECK(engine.apply(Relocate{wait->id, {8, 6}}) == Admission::allowed);
    CHECK(!p.started_fight && !p.move && !p.command && p.plane == 2);
    CHECK(p.health == 100 && g.clocks.game_time == 1 && !engine.pending());
    const auto events = engine.take_events();
    CHECK(std::ranges::count_if(events, [id](const Event& e) {
        auto* end = std::get_if<OrderEnded>(&e.data);
        return end && e.subject == id && end->outcome == OrderOutcome::death;
    }) == 1);
    CHECK(std::ranges::count_if(events, [](const Event& e) { return std::holds_alternative<Fight>(e.data); }) == 1);
    CHECK(std::ranges::count_if(events, [](const Event& e) { return std::holds_alternative<Death>(e.data); }) == 1);
}

void victory() {
    auto engine = full();
    auto& g = engine.fixture_state();
    g.yard.for_sale = 1;
    g.red.adults = 0;
    g.yard.red = {};
    g.clocks.yard_cycle = 31;
    CHECK(!engine.step());
    auto wait = engine.pending();
    CHECK(wait && wait->kind == Decision::Kind::payoff);
    if (!wait) return;
    persistence_test::boundary("payoff", engine);
    CHECK(engine.apply(Relocate{wait->id, {8, 6}}) != Admission::allowed);
    CHECK(engine.apply(Acknowledge{wait->id}) == Admission::allowed);
    CHECK(engine.apply(Acknowledge{wait->id}) != Admission::allowed);
    wait = engine.pending();
    CHECK(wait && wait->kind == Decision::Kind::result);
    persistence_test::boundary("result", engine);
    CHECK(engine.over() && engine.black_won() && g.clocks.game_time == 1);
    const auto events = engine.take_events();
    CHECK(std::ranges::count_if(events, [](const Event& e) { return std::holds_alternative<Result>(e.data); }) == 1);
    CHECK(std::ranges::count_if(events, [](const Event& e) { return std::holds_alternative<Payoff>(e.data); }) == 1);
    CHECK(wait && engine.apply(Acknowledge{wait->id}) == Admission::allowed);
    CHECK(!engine.pending() && !engine.step());
}
}  // namespace

int main() try {
    lion();
    no_destination();
    exhausted();
    footprint();
    feeding();
    player_attack();
    victory();
    return simant_test::result();
}
catch (const std::exception& e) {
    std::fprintf(stderr, "%s\n", e.what());
    return 1;
}
