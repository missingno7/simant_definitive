#include <simant/engine.hpp>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <utility>

template<class T> concept CanReadGame = requires(T& e) { e.game_; };
template<class T> concept CanUseFixture = requires(T& e) { e.fixture_state(); };
static_assert(!CanReadGame<simant::Engine> && !CanUseFixture<simant::Engine>);

#include "refusal.hpp"

using namespace simant;

namespace {
using A = Admission;
constexpr EngineSeeds seeds{2, 12345, 305419896};

void check(bool ok, int line) {
    if (!ok) {
        std::fprintf(stderr, "Public client check failed at line %d\n", line);
        std::exit(1);
    }
}
#define REQUIRE(condition) check((condition), __LINE__)

void refuse(Engine& game, const Command& command, A reason) {
    REQUIRE(simant_test::refused(game, command, reason));
}

void issue(Engine& game, const Command& command) {
    if (game.can(command) != A::allowed)
        std::fprintf(stderr, "Command %zu refused with %d\n", command.index(), int(game.can(command)));
    REQUIRE(game.can(command) == A::allowed);
    REQUIRE(game.apply(command) == A::allowed);
}

void observe(const Engine& game) {
    const auto hash = game.state_hash();
    const auto state = game.state();
    const auto yard = game.yard();
    REQUIRE(yard.at(static_cast<unsigned>(state.patch.x)).at(static_cast<unsigned>(state.patch.y)).current);
    REQUIRE(state.decision.has_value() == game.pending().has_value());
    REQUIRE(state.winner.has_value() == game.over());
    REQUIRE(game.statistics().history.size() <= 63);
    for (const auto& a : game.individuals()) {
        REQUIRE(game.individual(a.id) == a);
        (void)game.can(Exchange{a.id});
        (void)game.can(Attack{a.id});
        (void)game.can(RequestFood{a.id});
    }
    for (auto plane : {Plane::surface, Plane::black_nest, Plane::red_nest}) {
        const int width = plane == Plane::surface ? 128 : 64;
        for (int x = 0; x < width; ++x) {
            for (int y = 0; y < 64; ++y) {
                const Location at{plane, x, y};
                const auto cell = game.inspect(at);
                REQUIRE(cell && cell->at == at);
                REQUIRE(cell->food >= 0 && cell->food <= 4);
                REQUIRE(cell->scent.has_value() == (plane == Plane::surface));
                REQUIRE(cell->exit_strength.has_value() == (plane != Plane::surface));
                if (cell->occupant && cell->occupant->id != IndividualId{})
                    REQUIRE(game.individual(cell->occupant->id).has_value());
            }
        }
    }
    REQUIRE(hash == game.state_hash());
}

// The driver issues the same commands to all three games. Only the number of readers varies.
void replay(GameType type) {
    Engine zero(type, seeds, {});
    auto one = zero, two = zero;
    for (unsigned step = 0; step < 24; ++step) {
        for (Engine* game : {&zero, &one, &two}) {
            if (step == 0) {
                issue(*game, SetCaste{0, 40000, 25535});
                issue(*game, SetBehavior{30000, 20000, 15535});
                if (type == GameType::full) {
                    issue(*game, QueenDropOrLift{});
                    const auto founder = game->individual(game->state().player.body).value();
                    issue(*game, Dig{{Plane::black_nest, founder.cell.x, 5}});
                } else issue(*game, Dig{{Plane::black_nest, 32, 16}});
            }
            if (step == 8 && type == GameType::full) issue(*game, FoundNest{});
            if (step == 10) issue(*game, Recruit{RecruitCount::five});
            if (step == 12) issue(*game, Walk{{Plane::surface, 82, 15}});
            if (step == 20) issue(*game, Release{ReleaseCount::all});
            REQUIRE(game->step());
        }
        observe(one);
        observe(two);
        observe(two);
        REQUIRE(zero.state_hash() == one.state_hash() && one.state_hash() == two.state_hash());
        const auto events = zero.take_events();
        const auto audio = zero.take_audio();
        const auto transitions = zero.take_transitions();
        for (Engine* game : {&one, &two}) {
            REQUIRE(game->take_events() == events);
            REQUIRE(game->take_audio() == audio);
            REQUIRE(game->take_transitions() == transitions);
        }
    }
}

void tools(Engine& game, const Stroke& cells, A reason) {
    refuse(game, PaintWall{cells, Barrier::wall}, reason);
    refuse(game, Excavate{cells, true}, reason);
    refuse(game, PlaceAnt{cells, Side::black}, reason);
    refuse(game, PaintFood{cells, false, false}, reason);
    refuse(game, PaintScent{cells, Scent::black_home, false}, reason);
    refuse(game, Kill{cells, false}, reason);
}

void movement(Engine& game, Location cell, A reason) {
    refuse(game, Walk{cell}, reason);
    refuse(game, PickUp{cell}, reason);
    refuse(game, Drop{cell}, reason);
    refuse(game, Dig{cell}, reason);
    refuse(game, SpiderWalk{cell}, reason);
}

void refusals() {
    Engine game(GameType::quick, seeds, {});
    const Location bad{Plane::black_nest, 64, 0};
    const Location nest{Plane::black_nest, 15, 5};
    const Location surface{Plane::surface, 1, 1};
    const IndividualId absent{};
    const auto body = game.state().player.body;
    movement(game, bad, A::outside_world);
    tools(game, {surface}, A::requires_experiment);
    refuse(game, Walk{game.individual(body)->cell}, A::already_here);
    refuse(game, Attack{body}, A::ineligible_individual);
    refuse(game, RequestFood{body}, A::ineligible_individual);
    refuse(game, TargetPrey{body}, A::requires_spider);
    refuse(game, SelectTarget{Selection::none}, A::idle);
    refuse(game, SelectTarget{Selection(4)}, A::invalid_parameter);
    refuse(game, ToggleSpider{SpiderAbility(-1)}, A::invalid_parameter);
    refuse(game, Transfer{{12, 0}}, A::outside_world);
    refuse(game, PlaceQueen{{0, -1}}, A::outside_world);
    refuse(game, NewGame{GameType(-1), seeds}, A::invalid_parameter);
    refuse(game, Stop{}, A::idle);
    refuse(game, PickUp{nest}, A::wrong_action);
    refuse(game, Drop{nest}, A::empty_handed);
    refuse(game, Attack{absent}, A::missing_individual);
    refuse(game, RequestFood{absent}, A::missing_individual);
    refuse(game, Recruit{RecruitCount(-1)}, A::invalid_parameter);
    refuse(game, Release{ReleaseCount(9)}, A::invalid_parameter);
    refuse(game, SetAlarm{true}, A::requires_surface);
    refuse(game, QueenDropOrLift{}, A::requires_founder);
    refuse(game, FoundNest{}, A::requires_founder);
    refuse(game, SelectTarget{Selection::prey}, A::requires_spider);
    refuse(game, Exchange{absent}, A::missing_individual);
    refuse(game, SpiderWalk{{Plane::surface, 1, 1}}, A::requires_spider);
    refuse(game, TargetPrey{absent}, A::missing_individual);
    refuse(game, ToggleSpider{SpiderAbility::hunt}, A::requires_spider);
    {
        auto thresholds = game;
        for (auto subject : {HealthSubject::player, HealthSubject::black_colony}) {
            refuse(thresholds, SetWarning{subject, -1}, A::invalid_parameter);
            issue(thresholds, SetWarning{subject, 100});
            issue(thresholds, SetWarning{subject, 0});
        }
        auto saved = Engine::load(thresholds.save(), {});
        REQUIRE(std::holds_alternative<Engine>(saved));
        const auto restored = std::get<Engine>(saved).state();
        REQUIRE(restored.player.warning == 0 && restored.black.warning == 0);
    }
    refuse(game, SetWarning{HealthSubject::player, 101}, A::invalid_parameter);
    refuse(game, SetNotification{Notification(8), true}, A::invalid_parameter);
    refuse(game, SetAutomatic{AllocationKind(-1), true}, A::invalid_parameter);
    refuse(game, SetPreset{AllocationKind::behavior, 3}, A::invalid_parameter);
    refuse(game, SetBehavior{0, 0, 0}, A::invalid_parameter);
    refuse(game, SetCaste{65535, 65535, 1}, A::invalid_parameter);
    refuse(game, Transfer{{3, 5}}, A::requires_full);
    refuse(game, MatingFlight{}, A::requires_full);
    refuse(game, BeginPlacement{}, A::no_queens);
    refuse(game, PlaceQueen{{0, 0}}, A::no_queens);
    refuse(game, Relocate{1, {1, 0}}, A::stale_decision);
    refuse(game, Acknowledge{1}, A::stale_decision);
    refuse(game, LessonAction{LessonGoal::focus_map}, A::wrong_lesson);
    refuse(game, LeaveExperiment{}, A::requires_experiment);
    refuse(game, Special{SpecialAction(100)}, A::invalid_parameter);
    issue(game, SelectTarget{Selection::body});
    movement(game, nest, A::targeting);
    refuse(game, EnterExperiment{}, A::targeting);
    refuse(game, SelectTarget{Selection::body}, A::targeting);
    refuse(game, Attack{body}, A::targeting);
    refuse(game, RequestFood{body}, A::targeting);
    refuse(game, TargetPrey{body}, A::targeting);
    issue(game, SelectTarget{Selection::none});
    const auto retired = body;
    refuse(game, Exchange{retired}, A::ineligible_individual);
    issue(game, EnterExperiment{});
    refuse(game, EnterExperiment{}, A::requires_quick);
    movement(game, nest, A::no_player);
    tools(game, {}, A::invalid_parameter);
    tools(game, {surface, bad}, A::outside_world);
    tools(game, {surface, nest}, A::wrong_plane);
    refuse(game, PlaceAnt{{nest}, Side(2)}, A::invalid_parameter);
    refuse(game, PaintWall{{surface}, Barrier(3)}, A::invalid_parameter);
    refuse(game, PaintScent{{surface}, Scent(5), true}, A::invalid_parameter);
    refuse(game, PaintWall{{nest}, Barrier::rock}, A::requires_surface);
    refuse(game, PaintScent{{nest}, Scent::alarm, false}, A::requires_surface);
    issue(game, LeaveExperiment{});
    REQUIRE(retired != IndividualId{} && !game.individual(retired));
    refuse(game, Attack{retired}, A::missing_individual);
    refuse(game, RequestFood{retired}, A::missing_individual);
    refuse(game, Exchange{retired}, A::missing_individual);
    refuse(game, TargetPrey{retired}, A::missing_individual);

    issue(game, NewGame{GameType::quick, seeds});
    const auto spider = game.state().spider.value().id;
    issue(game, Exchange{spider});
    refuse(game, SpiderWalk{nest}, A::requires_surface);
    refuse(game, TargetPrey{spider}, A::ineligible_individual);
    refuse(game, SetAlarm{true}, A::requires_ant);
    refuse(game, Walk{surface}, A::requires_ant);
    issue(game, SelectTarget{Selection::prey});
    refuse(game, Exchange{spider}, A::targeting);
    issue(game, SelectTarget{Selection::none});
    refuse(game, Special{SpecialAction::create_black_queen}, A::no_room);
    issue(game, NewGame{GameType::quick, seeds});
    issue(game, Special{SpecialAction::add_ants});
    for (const auto& a : game.individuals()) {
        if (a.kind == Species::ant && a.cell.plane == Plane::surface &&
            game.can(Exchange{a.id}) == A::allowed) {
            issue(game, Exchange{a.id});
            break;
        }
    }
    issue(game, Special{SpecialAction::add_food});
    const Location stone{Plane::surface, 25, 47};
    REQUIRE(game.inspect(stone)->pebble);
    issue(game, PickUp{stone});
    for (int n = 0; n < 80 && game.state().player.destination; ++n) REQUIRE(game.step());
    REQUIRE(game.individual(game.state().player.body)->load == Load::pebble);
    refuse(game, PickUp{stone}, A::already_carrying);

    issue(game, NewGame{GameType::full, seeds});
    refuse(game, Transfer{{11, 8}}, A::already_here);
    refuse(game, Transfer{{8, 6}}, A::colony_too_small);
    refuse(game, FoundNest{}, A::requires_deeper_nest);
    refuse(game, MatingFlight{}, A::no_reproductives);
    refuse(game, Recruit{RecruitCount::ten}, A::requires_ant);
    issue(game, Special{SpecialAction::black_queen_stock});
    refuse(game, PlaceQueen{{5, 6}}, A::beyond_range);
    issue(game, QueenDropOrLift{});
    refuse(game, QueenDropOrLift{}, A::requires_surface);
    const auto founder = game.individual(game.state().player.body).value();
    issue(game, Dig{{Plane::black_nest, founder.cell.x, 5}});
    for (int n = 0; n < 8; ++n) REQUIRE(game.step());
    issue(game, FoundNest{});
    issue(game, Special{SpecialAction::add_ants});
    refuse(game, Transfer{{8, 6}}, A::no_black_colony);
    issue(game, NewGame{GameType::quick, seeds});
    for (int n = 0; n < 1024 && !game.pending(); ++n) {
        issue(game, Special{SpecialAction::kill_black_colony});
        game.step();
    }
    REQUIRE(game.pending().has_value());
    const auto result = game.pending().value();
    REQUIRE(result.kind == Decision::Kind::result && result.winner == Side::red);
    movement(game, nest, A::decision_pending);
    tools(game, {surface}, A::decision_pending);
    refuse(game, NewGame{GameType::quick, seeds}, A::decision_pending);
    refuse(game, Pause{true}, A::decision_pending);
    refuse(game, BeginPlacement{}, A::decision_pending);
    refuse(game, SetDispersal{false}, A::decision_pending);
    refuse(game, Relocate{result.id, {0, 0}}, A::wrong_decision);
    issue(game, Acknowledge{result.id});
    movement(game, nest, A::game_over);
    tools(game, {surface}, A::game_over);
    refuse(game, Pause{false}, A::game_over);
    refuse(game, BeginPlacement{}, A::game_over);
    refuse(game, SetDispersal{true}, A::game_over);
}
}  // namespace

int main() {
    static_assert(std::variant_size_v<Command> == 42);
    Engine game(GameType::quick, seeds, {});
    auto bad = static_cast<GameType>(99);
    refuse(game, NewGame{bad, seeds}, A::invalid_parameter);
    try { Engine invalid(bad, seeds, {}); REQUIRE(false); }
    catch (const std::invalid_argument&) {}
    try { game.advance(1, 0); REQUIRE(false); }
    catch (const std::invalid_argument&) {}
    auto moved = std::move(game);
    game = moved;
    REQUIRE(game.state_hash() == moved.state_hash());
    moved = std::move(game);
    game = Engine(GameType::quick, seeds, {});
    REQUIRE(game.state_hash() == moved.state_hash());
    refusals();
    replay(GameType::quick);
    replay(GameType::full);
}
