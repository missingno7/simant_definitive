#include "simant/observe.hpp"

#include "scene_internal.hpp"
#include "session_view.hpp"
#include "simant/experiment_commands.hpp"
#include "simant/life_tiles.hpp"
#include "simant/player_commands.hpp"
#include "simant/tutorial.hpp"
#include "simant/table.hpp"

namespace simant {

// recon: CountAnts (src/simulation/ant_lists.c), SimColonies (src/simulation/yard.c)
Progress progress(const Game& g) {
    return {progress(static_cast<const Simulation&>(g)), g.schedule.clock.tick};
}

// recon: YellowCommand (src/ui/yellow_commands.c)
PlayerStatus player_status(const Game& g) {
    using K = Command::Kind;
    PlayerStatus result{player_status(static_cast<const Simulation&>(g)), {}};
    for (auto k : {K::stop, K::center, K::alarm_toggle, K::exchange_begin_or_cancel,
                   K::queen_drop_or_lift, K::queen_become_worker, K::spider_target_begin_or_cancel,
                   K::spider_hunt_toggle, K::spider_laser_toggle})
        if (availability(g, {k}).allowed()) result.actions.push_back({k});
    for (int count : {5, 10, 1000}) {
        Command c{K::recruit, i16::wrap(count)};
        if (availability(g, c).allowed()) result.actions.push_back(c);
    }
    for (int all : {0, 1}) {
        Command c{K::release, i16::wrap(all)};
        if (availability(g, c).allowed()) result.actions.push_back(c);
    }
    return result;
}

std::optional<InspectionText> last_inspection(const Game& g) {
    if (!g.schedule.inspection) return {};
    const auto& i = *g.schedule.inspection;
    return describe(g, i.list, i.index, i.mode, i.load);
}

// recon: processEdit, processSpider (src/ui/yellow_commands.c)
// recon: DoAntMoveY (src/simulation/yellow_ant.c)
// recon: TryMyDropOrLift, PickupMyObject, PickupMyEgg, PickupMyRock, PickupMyFood (src/simulation/life_tiles.c)
std::vector<CellAction> cell_actions(const Game& g, i16 plane, i16 x, i16 y, TargetView visibility) {
    using K = Command::Kind;
    using V = CellVerb;
    std::vector<CellAction> result;
    auto command = [&](K kind) { return Command{kind, x, y, Window::other, plane}; };
    auto offer = [&](V verb, K kind) {
        const auto cmd = command(kind);
        if (availability(g, cmd, visibility).allowed()) result.push_back({verb, cmd});
    };
    if (plane != g.view.plane || plane < 0 || plane > 3 || !valid_location(plane, x, y)) return result;
    if (get_life(g, plane, x, y) >= 0) offer(V::inspect, K::experiment_inspect);
    if (g.type == game_type::experimental) return result;
    const auto& p = g.player;
    if (g.controls.tool == game_tool::life_transfer) {
        offer(V::exchange, K::exchange);
        return result;
    }
    if (p.mode == 1) {
        if (plane <= 1 && !is_player_at(g, p.plane, x, y)) offer(V::spider_walk, K::spider_walk);
        offer(V::spider_target, K::spider_target);
        return result;
    }
    if (availability(g, command(K::walk), visibility).allowed() && !is_player_at(g, p.plane, x, y)) {
        const bool enter = plane <= 1 && is_hole_at(g, 1, x, y);
        result.push_back({enter ? V::enter_nest : V::walk, command(K::walk)});
    }
    if (!availability(g, command(K::interact), visibility).allowed()) return result;
    if (const auto verb = interaction_at(g, plane, x, y)) {
        switch (*verb) {
        case V::attack: offer(*verb, K::attack); break;
        case V::request_food: offer(*verb, K::request_food); break;
        case V::dig: offer(*verb, plane <= 1 ? K::interact : K::dig); break;
        case V::drop: offer(*verb, K::drop); break;
        case V::eat:
        case V::pick_up: offer(*verb, K::pick_up); break;
        default: break;
        }
    }
    return result;
}

// recon: processEdit, processSpider (src/ui/yellow_commands.c)
std::vector<CellAction> cell_actions(const Game& g, i16 plane, i16 x, i16 y) {
    return cell_actions(g, plane, x, y, TargetView::current);
}

// recon: ProcInfoEvent (src/ui/info_cards.c)
std::optional<Command> glossary_link(std::string word) {
    if (auto id = glossary_id(std::move(word))) return Command{Command::Kind::info_popup, *id};
    return {};
}

// recon: ProcInfoEvent (src/ui/info_cards.c)
static Information information_card(const Game& g, i16 selected) {
    using K = Command::Kind;
    using Target = ArticleTarget::Kind;
    auto card = information_card(static_cast<const Simulation&>(g), selected);
    Information result{std::move(card.title), std::move(card.paragraphs), std::move(card.illustrations), {}};
    for (auto& link : card.links) {
        const auto kind = link.kind == Target::back ? K::info_back :
                          link.kind == Target::definition ? K::info_popup : K::info_follow_link;
        result.links.push_back({{kind, link.id}, std::move(link.label), std::move(link.definition)});
    }
    return result;
}

// recon: DisplayCard, ProcInfoEvent and PopUpInfoWindow (src/ui/info_cards.c)
Information information(const Game& g, bool introduction) {
    i16 id = g.view.info_card;
    if (introduction) id = 128;
    return information_card(g, id);
}

// recon: DisplayCard (src/ui/info_cards.c)
std::map<i16, Information> information_cards(const Game& g) {
    if (!g.content)
        // stop: invalid
        throw Fault("Missing encyclopedia content");
    std::map<i16, Information> cards;
    for (const auto& entry : g.content->articles)
        cards.emplace(entry.first, information_card(g, entry.first));
    return cards;
}

// recon: EditMessage, MapMessage (src/ui/ribbon_messages.c), DrawBalloons (src/ui/edit_view.c)
// recon: EditMessage (src/ui/ribbon_messages.c), DrawBalloons (src/ui/edit_view.c)
void post_message(const Game& g, u32 token, std::optional<Anchor> source) {
    const auto& p = g.player;
    if (!source && p.mode == 1) {
        const auto& spider = g.creatures.spider;
        source = Anchor{Anchor::Kind::spider, 1, spider.x >> 4, spider.y >> 4};
    }
    if (!source) source = Anchor{Anchor::Kind::player, p.plane, p.x, p.y};
    g.input->posted({resolve(g, scene::text(g.view, token).message.value()), *source, g.schedule.clock.tick});
}

// recon: SendBoyMsg (src/simulation/yard.c)
void post_human_message(const Game& g) {
    const auto& y = g.yard;
    g.input->posted({content_text(g, Topic::speech, 1200, y.boy_message_offset),
                     {Anchor::Kind::human, 0, y.boy_x, y.boy_y}, g.schedule.clock.tick});
}

Notifications notifications(const Game& g) {
    const auto& v = g.view;
    Notifications result{{}, {}, {}, {}, v.edit_deadline, v.map_deadline};
    auto message = [&](u32 token) { return resolve(g, scene::text(v, token).message.value()); };
    if (v.edit_message) result.local = message(v.edit_message);
    if (v.map_message) result.overview = message(v.map_message);
    if (v.balloon_shown) result.speech = message(v.balloons.tokens[0]);
    if (g.yard.boy_message) result.human = content_text(g, Topic::speech, 1200, g.yard.boy_message_offset);
    return result;
}

}  // namespace simant
