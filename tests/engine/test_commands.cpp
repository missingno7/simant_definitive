#include "simant/engine.hpp"
#include "simant/step.hpp"
#include "simant/spider.hpp"
#include <algorithm>
#include "check.hpp"
#include "simant/ant_lists.hpp"
#include "simant/life_tiles.hpp"
#include "simant/yellow_ant.hpp"

#include "refusal.hpp"

using namespace simant;

namespace {
constexpr EngineSeeds seeds{2, 12345, 305419896};
using A = Admission;

void refuse(Engine& game, const Command& command, A reason) {
    CHECK(simant_test::refused(game, command, reason));
}

void issue(Engine& game, const Command& command) {
    CHECK(game.can(command) == A::allowed);
    CHECK(game.apply(command) == A::allowed);
}

void ended(Engine& game, OrderOutcome outcome) {
    unsigned count = 0;
    for (auto& event : game.take_events())
        if (auto* end = std::get_if<OrderEnded>(&event.data)) {
            CHECK(event.subject != IndividualId{} && end->outcome == outcome);
            ++count;
        }
    CHECK(count == 1);
}

// processEdit, DoAntMoveY, TryMyDropOrLift. Orders bind now, effects occur at arrival.
void orders() {
    Engine game(GameType::quick, seeds, {});
    auto& g = game.fixture_state();
    auto& p = g.player;
    issue(game, Pause{true});
    CHECK(g.clocks.paused && !game.step());
    issue(game, Walk{{Plane::surface, 73, 1}});
    CHECK(p.move && !p.command && p.goal_x == 73);
    issue(game, Stop{});
    CHECK(!p.move);
    ended(game, OrderOutcome::stopped);
    issue(game, Walk{{Plane::surface, 73, 1}});
    CHECK(std::holds_alternative<Dig>(game.default_action({Plane::black_nest, 17, 47})));
    issue(game, Dig{{Plane::black_nest, 17, 47}});
    CHECK(p.command == 2 && p.goal_plane == 2);
    ended(game, OrderOutcome::superseded);
    move_player_life(g, 1, 10, 10, 16, 2);
    reset_yellow_vars(g, 1, 10, 10);
    g.surface.life[11][10] = 0;
    g.surface.terrain[11][10] = 0x48;
    set_player_health(g, 90);
    const Location target{Plane::surface, 11, 10};
    CHECK(std::get<Walk>(game.default_action(target, Intent::travel)).to == target);
    CHECK(std::get<PickUp>(game.default_action(target)).at == target);
    issue(game, PickUp{target});
    CHECK(p.command == 1 && p.type == 16);
    do_ant_move_y(g);
    CHECK(p.type == 24);
    ended(game, OrderOutcome::completed);
    refuse(game, PickUp{target}, A::already_carrying);
    CHECK(std::get<Drop>(game.default_action(target)).at == target);
    issue(game, Drop{target});
    do_ant_move_y(g);
    CHECK(p.type == 16 && g.surface.terrain[11][10] == 0x48);
    ended(game, OrderOutcome::completed);
    issue(game, SetAlarm{true});
    CHECK(p.drop_alarm && std::holds_alternative<Alarm>(game.take_events().back().data));
    add_surface_ant(g, 11, 10, 0x10, 2, 0);
    const auto donor = subject(g, 1, g.surface.ants.end - 1);
    refuse(game, Attack{donor}, A::ineligible_individual);
    CHECK(std::get<RequestFood>(game.default_action(target)).donor == donor);
    issue(game, RequestFood{donor});
    CHECK(p.command == 4);
    do_ant_move_y(g);
    CHECK(p.health == 100);
    ended(game, OrderOutcome::completed);
    add_surface_ant(g, 14, 14, 0x90, 2, 0);
    const auto enemy = subject(g, 1, g.surface.ants.end - 1);
    refuse(game, RequestFood{enemy}, A::ineligible_individual);
    refuse(game, Exchange{enemy}, A::ineligible_individual);
    CHECK(std::get<Attack>(game.default_action({Plane::surface, 14, 14})).enemy == enemy);
    issue(game, Attack{enemy});
    CHECK(p.command == 3 && p.target_x == 14);
    issue(game, SelectTarget{Selection::body});
    CHECK(g.controls.tool == game_tool::life_transfer);
    issue(game, Exchange{donor});
    CHECK(subject(g, identity::player) == donor && p.command == 3 && g.clocks.paused);
    refuse(game, Exchange{donor}, A::ineligible_individual);
    // A black egg carrier and the empty marker have equal high nibbles.
    add_surface_ant(g, 12, 10, 8, 1, 0);
    const auto slot = g.surface.ants.end - 1;
    const auto carrier = subject(g, 1, slot);
    issue(game, RequestFood{carrier});
    ended(game, OrderOutcome::superseded);
    set_player_health(g, 33);
    set_ant_index(g, 1, slot, 12, 10, 0, 0, 0);
    do_ant_move_y(g);
    CHECK(!p.move && p.health == 33);
    ended(game, OrderOutcome::target_gone);
    g.surface.terrain[12][10] = 0;
    g.surface.life[12][10] = 0;
    issue(game, Walk{{Plane::surface, 12, 10}});
    do_ant_move_y(g);
    ended(game, OrderOutcome::completed);
    // An empty square remains a delayed attempt. The player can walk
    // there, and an item can appear before TryMyDropOrLift runs.
    issue(game, PickUp{{Plane::surface, 12, 10}});
    do_ant_move_y(g);
    ended(game, OrderOutcome::target_gone);
    g.surface.terrain[13][10] = g.surface.life[13][10] = 0;
    issue(game, PickUp{{Plane::surface, 13, 10}});
    g.surface.terrain[13][10] = 0x48;
    do_ant_move_y(g);
    ended(game, OrderOutcome::completed);
    issue(game, Walk{{Plane::surface, 15, 10}});
    for (i16 x = 11; x <= 13; ++x)
        for (i16 y = 9; y <= 11; ++y) g.surface.terrain[x][y] = 0x60;
    do_ant_move_y(g);
    ended(game, OrderOutcome::blocked);
    // DropMyFood searches all eight neighbours before reporting refusal.
    issue(game, Drop{{Plane::surface, 13, 10}});
    do_ant_move_y(g);
    CHECK(p.type == 24);
    ended(game, OrderOutcome::refused);
    for (Command cmd : {Command{Exchange{carrier}}, Command{Attack{carrier}},
                        Command{RequestFood{carrier}}, Command{TargetPrey{carrier}}})
        refuse(game, cmd, A::missing_individual);
}

// TargetAnt, processSpider, YellowCommand. Explicit targeting also sets the hunt command.
void spider() {
    Engine game(GameType::quick, seeds, {});
    auto& g = game.fixture_state();
    auto& s = g.creatures.spider;
    g.surface.life[64][32] = 0;
    const auto id = subject(g, identity::spider);
    auto& tag = g.identities.rows[identity::spider][0].body;
    const auto here = tag.cell;
    tag.cell = {Plane::surface, 1, 1};
    g.surface.life[1][1] = 0;
    refuse(game, Exchange{id}, A::ineligible_individual);
    tag.cell = here;
    // DoLifeExchange tests Life at the requested cell before spider
    // distance. Another body at the centre must not hide the legs.
    {
        auto covered = game;
        auto& world = covered.fixture_state();
        add_surface_ant(world, 64, 32, 0x10, 2, 0);
        refuse(covered, Exchange{id}, A::ineligible_individual);
        refuse(covered, Exchange{id, Location{Plane::surface, 55, 32}}, A::ineligible_individual);
        issue(covered, SelectTarget{Selection::body});
        const Location leg{Plane::surface, 63, 32};
        const auto exchange = std::get<Exchange>(covered.default_action(leg));
        CHECK(exchange.body == id && exchange.at == leg);
        issue(covered, exchange);
        CHECK(world.player.mode == 1 && world.surface.life[64][32] == 0x10);
    }
    const auto end = g.black.nest.ants.end;
    g.black.nest.ants.end = ant_ids::nest_limit;
    refuse(game, Exchange{id}, A::no_room);
    g.black.nest.ants.end = end;
    issue(game, Walk{{Plane::surface, 10, 10}});
    issue(game, Exchange{id});
    ended(game, OrderOutcome::exchange);
    CHECK(g.player.mode == 1 && !g.clocks.paused);
    CHECK(game.player_at({Plane::surface, 63, 32}));
    CHECK(!game.player_at({Plane::surface, 62, 32}));
    CHECK(!game.player_at({Plane::black_nest, 63, 32}));
    CHECK(std::get<SpiderWalk>(game.default_action({Plane::surface, 5, 6})).fast);
    issue(game, SpiderWalk{{Plane::surface, 5, 6}});
    CHECK(s.user_x == 5 && s.user_y == 6 && !g.player.command);
    issue(game, SpiderWalk{{Plane::surface, 7, 8}, true});
    CHECK(s.user_x == 7 && s.user_y == 8 && g.player.command == 1);
    issue(game, ToggleSpider{SpiderAbility::hunt});
    issue(game, Exchange{id});
    CHECK(s.command == 7);
    issue(game, ToggleSpider{SpiderAbility::laser});
    CHECK(s.command == 8);
    // SpiderScan. With a zero sine table every ray starts on this ant.
    // Moving again before events are drained must not alter the origin.
    {
        auto shot = game;
        auto& world = shot.fixture_state();
        auto& spider = world.creatures.spider;
        spider.x = 1031;
        spider.y = 515;
        add_surface_ant(world, 64, 32, 0x10, 2, 0);
        CHECK(spider_scan(world) >= 0);
        spider.x++;
        spider.y++;
        int hits = 0;
        for (auto& event : shot.take_events())
            if (auto* hit = std::get_if<LaserHit>(&event.data)) {
                CHECK(hit->x_sixteenths == 1031 && hit->y_sixteenths == 515);
                CHECK(event.place.x == 64 && event.place.y == 32);
                ++hits;
            }
        CHECK(hits == 1);
    }
    add_surface_ant(g, 10, 10, 0x10, 2, 0);
    const auto prey = subject(g, 1, g.surface.ants.end - 1);
    CHECK(std::get<TargetPrey>(game.default_action({Plane::surface, 10, 10})).prey == prey);
    issue(game, TargetPrey{prey});
    CHECK(s.mode == 2 && s.command == 8);
    issue(game, SelectTarget{Selection::prey});
    CHECK(g.clocks.paused);
    CHECK(std::get<TargetPrey>(game.default_action({Plane::surface, 10, 10}, Intent::travel)).prey == prey);
    issue(game, TargetPrey{prey});
    CHECK(s.target == g.surface.ants.end - 1 && s.command == 6 && !g.clocks.paused);
}

// YellowCommand, PlaceQueenInYard, XferPatch, ProcYardEvent.
void founding() {
    Engine game(GameType::full, seeds, {});
    auto& g = game.fixture_state();
    auto dig = game;
    const auto here = dig.individual(dig.state().player.body)->cell;
    CHECK(dig.player_at(here) && std::get<Dig>(dig.default_action(here)).at == here);
    issue(dig, Dig{here});
    do_ant_move_y(dig.fixture_state());
    ended(dig, OrderOutcome::completed);
    issue(game, QueenDropOrLift{});
    CHECK(g.player.plane == 2);
    move_player_life(g, 2, 32, 5, 0x40, 4);
    issue(game, FoundNest{});
    CHECK(g.player.nest_started && g.player.type == 16 && g.black.castes[5] == 1);
    refuse(game, BeginPlacement{}, A::no_queens);
    CHECK(game.state().settings.automatic_dispersal);
    issue(game, SetDispersal{false});
    CHECK(!g.controls.lay_down_queen);
    issue(game, Special{SpecialAction::black_queen_stock});
    CHECK(g.black.stored_queens == 10);
    // PlaceQueenInYard exits without restoring automatic dispersal on focus loss.
    const auto manual = game.state_hash();
    issue(game, SetDispersal{true});
    issue(game, BeginPlacement{});
    CHECK(!game.state().settings.automatic_dispersal && game.state_hash() == manual);
    issue(game, SetDispersal{true});
    refuse(game, PlaceQueen{{0, 0}}, A::beyond_range);
    issue(game, PlaceQueen{{8, 6}});
    CHECK(!game.state().settings.automatic_dispersal);
    CHECK(g.black.stored_queens == 9 && g.yard.black[8][6] == 1);
    g.black.castes[3] = 1;
    issue(game, MatingFlight{});
    CHECK(g.black.fly_away == 200);
    g.yard.black_colonies = 2;
    refuse(game, Transfer{{3, 5}}, A::no_black_colony);
    const auto old = subject(g, identity::player);
    issue(game, Walk{{Plane::surface, 14, 14}});
    issue(game, Transfer{{8, 6}});
    ended(game, OrderOutcome::transfer);
    CHECK(g.yard.patch[0] == 8 && g.yard.patch[1] == 6 && !game.individual(old));
    refuse(game, Exchange{old}, A::missing_individual);
}

// Recruit, UnRecruit, colony_controls.c and LessonDone.
void controls() {
    Engine game(GameType::quick, seeds, {});
    auto& g = game.fixture_state();
    add_surface_ant(g, 15, 15, 0x30, 2, 0);
    const auto slot = g.surface.ants.end - 1;
    issue(game, Recruit{RecruitCount::five});
    CHECK(g.surface.ants.mode[slot] == 6);
    issue(game, Release{ReleaseCount::all});
    CHECK(!g.surface.ants.mode[slot]);
    issue(game, SetNotification{Notification::chatter, true});
    CHECK(g.controls.silly);
    issue(game, SetWarning{HealthSubject::player, 56});
    CHECK(g.player.warn_health == 56);
    issue(game, SetPreset{AllocationKind::behavior, 1});
    CHECK(!g.controls.activity.automatic && g.controls.activity.levels[0] == u16{65535});
    issue(game, SetBehavior{0, 20000, 45535});
    CHECK(g.controls.activity.presets[1][1] == 20000);
    issue(game, SetPreset{AllocationKind::caste, 2});
    CHECK(g.controls.ideal_caste[0] == 100 && !g.controls.ideal_caste[1]);
    issue(game, SetPreset{AllocationKind::caste, 1});
    for (unsigned i = 0; i < 4; ++i) CHECK(g.controls.ideal_caste[i] == 25);
    const auto shares = game.state().settings.caste.shares;
    CHECK(shares == game.state().settings.caste.presets[1]);
    CHECK(game.state().settings.caste.counts[0] == g.black.castes[3].raw() + g.black.castes[4].raw());
    CHECK(shares[0] + shares[1] + shares[2] == 65533);
    issue(game, SetCaste{shares[0], shares[1], shares[2]});
    issue(game, SetCaste{0, 65535, 0});
    CHECK(!g.controls.caste.automatic && g.controls.ideal_caste[0] == 100);
    issue(game, SetAutomatic{AllocationKind::caste, true});
    CHECK(g.controls.caste.automatic);
    issue(game, SetNotification{Notification::pictures, true});
    game.take_events();
    game.take_audio();
    issue(game, Special{SpecialAction::riddle_messages});
    const auto messages = game.take_events();
    CHECK(messages.size() == 2 && game.take_audio().empty());
    CHECK(std::get<Picture>(messages.at(0).data).text == TextKey::glen_campbell_riddle);
    CHECK(std::get<Picture>(messages.at(1).data).text == TextKey::elvis_minus_two);
    issue(game, NewGame{GameType::tutorial, seeds});
    auto& tutorial = game.fixture_state();
    CHECK((game.state_hash() == Engine(GameType::tutorial, seeds, {}).state_hash()));
    tutorial.lesson = 10;
    tutorial.lesson_given = 1;
    issue(game, LessonAction{LessonGoal::focus_map});
    for (int i = 0; i < 8; ++i) CHECK(game.step());
    CHECK(tutorial.lesson == 11);
}

// processExp / DoTool. A rejected path cannot paint its prefix.
void experiment_tools() {
    Engine game(GameType::quick, seeds, {});
    auto& g = game.fixture_state();
    const auto body = game.state().player.body;
    issue(game, Dig{{Plane::black_nest, 17, 47}});
    issue(game, EnterExperiment{});
    ended(game, OrderOutcome::editing);
    CHECK(std::ranges::any_of(game.take_transitions(), [body](const Transition& t) {
        return t.change == Change::removed && t.subject == body && t.cause == Cause::edit;
    }));
    CHECK(g.type == game_type::experimental && g.player.mode == 2);
    const Stroke surface{{Plane::surface, 12, 8}};
    const Stroke nest{{Plane::red_nest, 15, 34}};
    g.surface.terrain[12][8] = g.surface.life[12][8] = 0;
    refuse(game, PaintWall{{surface.front(), {Plane::surface, 128, 0}}, Barrier::wall}, A::outside_world);
    refuse(game, PaintWall{surface, Barrier::wall, true}, A::invalid_parameter);
    // processExp: splitting after any sample must not repaint the previous cell,
    // lose a connecting segment, or miss a stationary scent / spray repeat.
    auto compare = [&](auto command, Location a) {
        auto whole = game, split = game;
        Location b{a.plane, a.x + 4, a.y + 2};
        command.cells = {a, b, b};
        issue(whole, command);
        command.cells = {a};
        issue(split, command);
        command.continuation = true;
        command.cells = {a, b};
        issue(split, command);
        command.cells = {b, b};
        issue(split, command);
        CHECK(whole.take_audio() == split.take_audio());
        CHECK(whole.take_events() == split.take_events());
        CHECK(whole.take_transitions() == split.take_transitions());
        CHECK(whole.save() == split.save());
    };
    compare(PaintWall{{}, Barrier::wall}, surface.front());
    compare(Excavate{{}, false}, nest.front());
    compare(PlaceAnt{{}, Side::black}, surface.front());
    compare(PaintFood{{}, true, false}, surface.front());
    compare(PaintScent{{}, Scent::alarm, false}, surface.front());
    compare(Kill{{}, true}, surface.front());
    issue(game, PaintWall{surface, Barrier::wall});
    CHECK(g.surface.terrain[12][8] >= 0x60);
    issue(game, PaintWall{surface, Barrier::erase});
    CHECK(g.surface.terrain[12][8] < 16);
    issue(game, PaintFood{surface, false, false});
    CHECK(g.surface.terrain[12][8] == 0x48);
    issue(game, PaintScent{surface, Scent::alarm, false});
    CHECK(g.surface.alarm[6][4] > 0);
    issue(game, Excavate{nest, false});
    CHECK(g.red.nest.terrain[15][34] < 0x1c);
    issue(game, PlaceAnt{nest, Side::black});
    CHECK(g.red.nest.life[15][34] && g.red.nest.ants.mode[g.red.nest.ants.end - 1] == 7);
    issue(game, Kill{nest, false});
    CHECK(!g.red.nest.life[15][34]);
    issue(game, LeaveExperiment{});
    CHECK(g.type == game_type::quick && !g.player.mode);
}
}  // namespace

int main() {
    orders();
    spider();
    founding();
    controls();
    experiment_tools();
    return simant_test::result();
}
