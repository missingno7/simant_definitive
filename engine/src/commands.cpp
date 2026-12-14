#include "simant/engine.hpp"
#include "location.hpp"

#include "simant/experiment.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/observations.hpp"
#include "simant/orders.hpp"
#include "simant/yard.hpp"

namespace simant {
namespace {
using A = Admission;

bool inside(Patch p) { return p.x >= 0 && p.x < 12 && p.y >= 0 && p.y < 16; }
i16 plane_of(Location p) { return i16::wrap(static_cast<int>(p.plane)); }
i16 flag(bool enabled) { return enabled ? i16{1} : i16{0}; }

// recon: processEdit, processSpider (src/ui/yellow_commands.c)
// Resolve only at issue. A live but hidden body must not silently select the top occupant.
A check_body(const Engine& engine, const Simulation& g, IndividualId id, const Command& command) {
    const auto body = engine.individual(id);
    if (!body) return A::missing_individual;
    const auto* transfer = std::get_if<Exchange>(&command);
    const auto at = transfer && transfer->at ? *transfer->at : body->cell;
    if (body->kind != Species::spider && at != body->cell) return A::ineligible_individual;
    if (!local(at)) return A::ineligible_individual;
    const i16 plane = plane_of(at), x = i16::wrap(at.x), y = i16::wrap(at.y);
    const auto life = get_life(g, plane, x, y);
    const auto& p = g.player;
    const bool exchange = transfer != nullptr;
    const bool prey = std::holds_alternative<TargetPrey>(command);
    if (g.controls.tool != game_tool::normal &&
        !(exchange && g.controls.tool == game_tool::life_transfer) &&
        !(prey && g.controls.tool == game_tool::spider_target)) return A::targeting;
    if (prey && p.mode != 1) return A::requires_spider;
    if (!prey && !exchange && p.mode) return A::requires_ant;
    if (body->kind == Species::spider) {
        const auto& spider = g.creatures.spider;
        // recon: DoLifeExchange (src/simulation/life_tiles.c)
        if (!exchange || plane != 1 || life > 0 || !spider.enabled ||
            body->cell != cell_at(1, spider.x >> 4, spider.y >> 4) ||
            !within_spider_reach(g, x, y))
            return A::ineligible_individual;
    } else {
        if (body->kind != Species::ant || life <= 0 || is_yellow_ant(life))
            return A::ineligible_individual;
        const i16 slot = find_ant_index(g, plane, x, y, life);
        if (slot < 0 || subject(g, plane, slot) != id) return A::ineligible_individual;
        if (prey) return plane == 1 ? A::allowed : A::requires_surface;
        if (!exchange) {
            const i16 action = std::holds_alternative<Attack>(command) ? i16{3} : i16{4};
            return tile_action(g, plane, x, y).command == action ? A::allowed : A::ineligible_individual;
        }
        // recon: DoLifeExchange (src/simulation/life_tiles.c)
        const i16 caste = (life & 0x78) >> 3;
        if ((life & 0x80) || !caste || caste == 10 || caste == 11 || caste > 12 ||
            is_player_at(g, plane, x, y)) return A::ineligible_individual;
        if (caste == 12 && !valid_location(plane, x + g.tables.dx[(life ^ 4) & 7],
                                         y + g.tables.dy[(life ^ 4) & 7])) return A::no_room;
    }
    // AddAntToList appends even when the exchange left a hole.
    if (!p.mode) {
        const auto free = p.plane == 1 ? ant_ids::surface_limit - g.surface.ants.end :
            ant_ids::nest_limit - (p.plane == 2 ? g.black : g.red).nest.ants.end;
        if (free < (p.type == 0x60 ? i16{2} : i16{1})) return A::no_room;
    }
    return A::allowed;
}

// recon: processEdit (src/ui/yellow_commands.c), TryMyDropOrLift (src/simulation/life_tiles.c)
A check_cell(const Simulation& g, Location at, const Command& command) {
    if (!local(at)) return A::outside_world;
    if (g.controls.tool != game_tool::normal) return A::targeting;
    const auto& p = g.player;
    const auto plane = plane_of(at), x = i16::wrap(at.x), y = i16::wrap(at.y);
    if (auto* spider = std::get_if<SpiderWalk>(&command)) {
        if (p.mode != 1) return A::requires_spider;
        if (plane != 1) return A::requires_surface;
        if (spider->fast) {
            const auto life = get_life(g, plane, x, y);
            if (life > 0 && find_ant_index(g, plane, x, y, life) >= 0) return A::wrong_action;
            return A::allowed;
        }
    } else if (p.mode) return A::requires_ant;
    if (std::holds_alternative<Walk>(command) || std::holds_alternative<SpiderWalk>(command))
        return is_player_at(g, p.plane, x, y) ? A::already_here : A::allowed;
    if (std::holds_alternative<PickUp>(command) && (p.type & 8)) return A::already_carrying;
    if (std::holds_alternative<Drop>(command) && !(p.type & 8)) return A::empty_handed;
    const auto verb = interaction_at(g, plane, x, y);
    if (std::holds_alternative<Dig>(command)) return verb == CellVerb::dig ? A::allowed : A::wrong_action;
    if (std::holds_alternative<Drop>(command)) return verb == CellVerb::drop ? A::allowed : A::wrong_action;
    // A surface pickup is an attempt. An object can appear before arrival.
    if (!verb && plane == 1) return A::allowed;
    return verb == CellVerb::pick_up || verb == CellVerb::eat ? A::allowed : A::wrong_action;
}

// recon: processExp, DoTool (src/ui/experiment_tools.c)
A check_stroke(const Simulation& g, const Stroke& cells, bool continuation, bool surface = false) {
    if (g.type != game_type::experimental) return A::requires_experiment;
    if (cells.empty() || (continuation && cells.size() < 2)) return A::invalid_parameter;
    for (auto cell : cells) {
        if (!local(cell)) return A::outside_world;
        if (cell.plane != cells.front().plane) return A::wrong_plane;
        if (surface && cell.plane != Plane::surface) return A::requires_surface;
    }
    return A::allowed;
}

// recon: LessonDone (src/simulation/tutorial.c)
A exercise(const Simulation& g, LessonAction sample) {
    auto action = sample.action;
    if (g.type != game_type::tutorial || !g.lesson_given || action != lesson_goal(g.lesson))
        return A::wrong_lesson;
    switch (action) {
    case LessonGoal::center_player: case LessonGoal::map_help: case LessonGoal::inspect_population:
        return sample.active ? A::allowed : A::invalid_parameter;
    case LessonGoal::focus_map: case LessonGoal::focus_local: case LessonGoal::scroll_or_wait:
    case LessonGoal::view_yard: case LessonGoal::view_house: case LessonGoal::view_surface:
    case LessonGoal::focus_behavior: case LessonGoal::focus_caste: return A::allowed;
    default: return A::wrong_lesson;
    }
}

}  // namespace

// recon: IsItYellow (src/simulation/life_tiles.c)
bool Engine::player_at(Location at) const {
    return local(at) && game_->player.mode <= 1 &&
           is_player_at(*game_, plane_of(at), i16::wrap(at.x), i16::wrap(at.y));
}

// recon: processEdit, processSpider (src/ui/yellow_commands.c)
// Selection takes precedence over travel. Keep failed attempts as commands so
// the caller gets the usual refusal instead of an unrelated walk.
Command Engine::default_action(Location at, Intent intent) const {
    const auto& g = *game_;
    if (!local(at)) return Walk{at};
    if (g.controls.tool == game_tool::normal && intent == Intent::travel) {
        if (g.player.mode == 1) return SpiderWalk{at};
        return Walk{at};
    }
    const auto cell = inspect(at);
    const auto id = cell->occupant ? cell->occupant->id : IndividualId{};
    if (g.controls.tool == game_tool::life_transfer) {
        if (!cell->occupant && at.plane == Plane::surface && g.creatures.spider.enabled)
            return Exchange{subject(g, identity::spider), at};
        return Exchange{id, at};
    }
    if (g.controls.tool == game_tool::spider_target) return TargetPrey{id};
    if (g.player.mode == 1) {
        if (can(TargetPrey{id}) == A::allowed) return TargetPrey{id};
        return SpiderWalk{at, true};
    }
    const auto verb = interaction_at(g, plane_of(at), i16::wrap(at.x), i16::wrap(at.y));
    if (verb == CellVerb::attack) return Attack{id};
    if (verb == CellVerb::request_food) return RequestFood{id};
    if (verb == CellVerb::dig) return Dig{at};
    if (verb == CellVerb::drop) return Drop{at};
    return PickUp{at}; // includes eating and bare ground
}

// recon: YellowCommand, SpecialXfer (src/ui/yellow_commands.c), ProcYardEvent (src/ui/yard_window.c)
// recon: ProcModeEvent, ProcCasteEvent (src/ui/colony_controls.c), CheatKeys (src/ui/cheats.c)
Admission Engine::can(const Command& command) const {
    const auto& g = *game_;
    const auto& p = g.player;
    const auto& yard = g.yard;
    const auto* c = &command;
    if (auto* a = std::get_if<Relocate>(c)) {
        if (!g.pending || g.pending->decision.id != a->decision) return A::stale_decision;
        if (g.pending->decision.kind != Decision::Kind::relocation) return A::wrong_decision;
        if (!inside(a->patch)) return A::outside_world;
        return yard.black[i16::wrap(a->patch.x)][i16::wrap(a->patch.y)] ? A::allowed : A::no_black_colony;
    }
    if (auto* a = std::get_if<Acknowledge>(c)) {
        if (!g.pending || g.pending->decision.id != a->decision) return A::stale_decision;
        return g.pending->decision.kind == Decision::Kind::relocation ? A::wrong_decision : A::allowed;
    }
    if (g.pending) return A::decision_pending;
    if (auto* a = std::get_if<NewGame>(c))
        return a->type >= GameType::tutorial && a->type <= GameType::experimental ? A::allowed : A::invalid_parameter;
    if (g.over) return A::game_over;
    if (std::get_if<Pause>(c) || std::get_if<SetDispersal>(c)) return A::allowed;
    if (auto* a = std::get_if<SetNotification>(c))
        return a->channel >= Notification::pictures && a->channel <= Notification::effects ? A::allowed : A::invalid_parameter;
    // recon: DoHealthSetY, DoWarnSetB (simantw_recon/src/recovered/tu_antedit_675E_6EC8), PointInRect includes left.
    if (auto* a = std::get_if<SetWarning>(c))
        return (a->subject == HealthSubject::player || a->subject == HealthSubject::black_colony) &&
               a->percent >= 0 && a->percent <= 100 ? A::allowed : A::invalid_parameter;
    auto allocation_group = [](AllocationKind k) {
        return k == AllocationKind::behavior || k == AllocationKind::caste ? A::allowed : A::invalid_parameter;
    };
    if (auto* a = std::get_if<SetAutomatic>(c)) return allocation_group(a->group);
    if (auto* a = std::get_if<SetPreset>(c))
        return a->preset >= 0 && a->preset <= 2 ? allocation_group(a->group) : A::invalid_parameter;
    if (auto* a = std::get_if<SetBehavior>(c))
        return a->forage + a->dig + a->nurse == 65535 ? A::allowed : A::invalid_parameter;
    if (auto* a = std::get_if<SetCaste>(c))
        return a->reproductive + a->worker + a->soldier == 65535 ||
               (a->reproductive == 32767 && a->worker == 16383 && a->soldier == 16383)
                   ? A::allowed : A::invalid_parameter;
    if (auto* a = std::get_if<LessonAction>(c)) return exercise(g, *a);
    if (auto* a = std::get_if<Special>(c)) {
        if (a->action < SpecialAction::red_queen_stock || a->action > SpecialAction::mystery ||
            (a->colony != Side::black && a->colony != Side::red)) return A::invalid_parameter;
        if ((a->action == SpecialAction::create_black_queen || a->action == SpecialAction::create_red_queen) &&
            (!valid_nest(p.x, p.y) || p.x > 61)) return A::no_room;
        return A::allowed;
    }
    if (std::get_if<MatingFlight>(c)) return flight_eligibility(g);
    if (std::get_if<BeginPlacement>(c)) return g.black.stored_queens < 1 ? A::no_queens : A::allowed;
    if (auto* a = std::get_if<PlaceQueen>(c)) {
        if (!inside(a->patch)) return A::outside_world;
        if (g.black.stored_queens < 1) return A::no_queens;
        return within_queen_range(g, i16::wrap(a->patch.x), i16::wrap(a->patch.y)) ? A::allowed : A::beyond_range;
    }
    if (auto* a = std::get_if<Transfer>(c)) {
        if (!inside(a->patch)) return A::outside_world;
        return transfer_eligibility(g, i16::wrap(a->patch.x), i16::wrap(a->patch.y));
    }
    if (std::get_if<EnterExperiment>(c)) {
        if (g.controls.tool != game_tool::normal) return A::targeting;
        return g.type == game_type::quick ? A::allowed : A::requires_quick;
    }
    if (std::get_if<LeaveExperiment>(c))
        return g.type == game_type::experimental ? A::allowed : A::requires_experiment;
    if (auto* a = std::get_if<PaintWall>(c))
        return a->material >= Barrier::wall && a->material <= Barrier::erase ?
            check_stroke(g, a->cells, a->continuation, true) : A::invalid_parameter;
    if (auto* a = std::get_if<PaintScent>(c))
        return a->field >= Scent::alarm && a->field <= Scent::red_trail ?
            check_stroke(g, a->cells, a->continuation, true) : A::invalid_parameter;
    if (auto* a = std::get_if<PlaceAnt>(c))
        return a->colony == Side::black || a->colony == Side::red ? check_stroke(g, a->cells, a->continuation) : A::invalid_parameter;
    if (auto* a = std::get_if<PaintFood>(c)) return check_stroke(g, a->cells, a->continuation);
    if (auto* a = std::get_if<Excavate>(c)) return check_stroke(g, a->cells, a->continuation);
    if (auto* a = std::get_if<Kill>(c)) return check_stroke(g, a->cells, a->continuation);

    if (p.mode > 1 || g.type == game_type::experimental) return A::no_player;
    if (auto* a = std::get_if<Walk>(c)) return check_cell(g, a->to, command);
    if (auto* a = std::get_if<SpiderWalk>(c)) return check_cell(g, a->to, command);
    if (auto* a = std::get_if<PickUp>(c)) return check_cell(g, a->at, command);
    if (auto* a = std::get_if<Drop>(c)) return check_cell(g, a->at, command);
    if (auto* a = std::get_if<Dig>(c)) return check_cell(g, a->at, command);
    if (auto* a = std::get_if<Exchange>(c)) return check_body(*this, g, a->body, command);
    if (auto* a = std::get_if<Attack>(c)) return check_body(*this, g, a->enemy, command);
    if (auto* a = std::get_if<RequestFood>(c)) return check_body(*this, g, a->donor, command);
    if (auto* a = std::get_if<TargetPrey>(c)) return check_body(*this, g, a->prey, command);
    if (auto* a = std::get_if<SelectTarget>(c)) {
        if (a->mode < Selection::none || a->mode > Selection::prey) return A::invalid_parameter;
        if (a->mode == Selection::none) return g.controls.tool == game_tool::normal ? A::idle : A::allowed;
        if (g.controls.tool != game_tool::normal) return A::targeting;
        return a->mode == Selection::prey && p.mode != 1 ? A::requires_spider : A::allowed;
    }
    if (auto* a = std::get_if<ToggleSpider>(c)) {
        if (a->ability != SpiderAbility::hunt && a->ability != SpiderAbility::laser) return A::invalid_parameter;
        return p.mode == 1 ? A::allowed : A::requires_spider;
    }
    if (auto* a = std::get_if<SetAlarm>(c)) {
        if (a->enabled && p.mode) return A::requires_ant;
        return a->enabled && p.plane != 1 ? A::requires_surface : A::allowed;
    }
    const bool founder = !p.mode && p.type == 0x40 && !p.nest_started;
    if (std::get_if<FoundNest>(c)) {
        if (!founder) return A::requires_founder;
        if (p.plane != 2 || p.y < 3) return A::requires_deeper_nest;
        return valid_nest(p.x + g.tables.dx[p.direction ^ 4] * 2, p.y + g.tables.dy[p.direction ^ 4] * 2)
                   ? A::allowed : A::no_room;
    }
    if (std::get_if<QueenDropOrLift>(c)) {
        if (!founder) return A::requires_founder;
        return p.plane == 1 ? A::allowed : A::requires_surface;
    }
    if (auto* a = std::get_if<Recruit>(c)) {
        if (a->count == RecruitCount::all) return A::allowed;
        if (a->count != RecruitCount::five && a->count != RecruitCount::ten) return A::invalid_parameter;
        return p.mode || founder ? A::requires_ant : A::allowed;
    }
    if (auto* a = std::get_if<Release>(c))
        return a->count == ReleaseCount::half || a->count == ReleaseCount::all ? A::allowed : A::invalid_parameter;
    if (std::get_if<Stop>(c)) {
        const auto& s = g.creatures.spider;
        return (p.mode ? (s.user_x == p.x && s.user_y == p.y) : !p.move) ? A::idle : A::allowed;
    }
    return A::invalid_parameter;
}

namespace {
// recon: processExp (src/ui/experiment_tools.c)
void paint(Simulation& g, const Stroke& cells, bool continuation, i16 tool, i16 subtype, bool reverse = false) {
    std::vector<Point> path(cells.size() - 1);
    for (std::size_t i = 1; i < cells.size(); ++i) {
        path[i - 1][0] = i16::wrap(cells[i].x);
        path[i - 1][1] = i16::wrap(cells[i].y);
    }
    experiment::set_tool(g, tool);
    experiment::set_subtype(g, tool, subtype);
    const auto at = cells.front();
    experiment::process(g, plane_of(at), i16::wrap(at.x), i16::wrap(at.y), path, reverse, continuation);
}

// recon: ProcModeEvent, ProcCasteEvent (src/ui/colony_controls.c)
void weights(Simulation& g, AllocationKind group, std::uint16_t a, std::uint16_t b, std::uint16_t c) {
    Array<u16, 3> shares;
    shares[0] = u16::wrap(a);
    shares[1] = u16::wrap(b);
    shares[2] = u16::wrap(c);
    set_weights(g, group, shares);
}

// recon: CheatKeys (src/ui/cheats.c), MysteryButton (src/ui/view_commands.c)
void special(Simulation& g, Special action) {
    if (!special_command(g, action.action, flag(action.colony == Side::black), {g.mac_time(), {}})) return;
    auto picture = [&](TextKey key) {
        if (g.controls.picture_dialogs) notify(g, Picture{key, PictureKey::none, false}, {}, patch_at(g));
    };
    if (action.action == SpecialAction::payoff_animation) notify(g, Payoff{}, {}, patch_at(g));
    else if (action.action == SpecialAction::money_message) picture(TextKey::money_is_worthless);
    else {
        picture(TextKey::glen_campbell_riddle);
        // myBeginSoundList between these messages has an empty body.
        picture(TextKey::elvis_minus_two);
    }
}
}  // namespace

// recon: processEdit, YellowCommand (src/ui/yellow_commands.c), ProcMenu (src/ui/game_menu.c)
// recon: ProcYardEvent (src/ui/yard_window.c), EditToolsMenu (src/ui/editor_menus.c)
Admission Engine::apply(const Command& command) {
    const auto result = can(command);
    if (result != A::allowed) return result;
    auto& g = *game_;
    auto& o = g.controls;
    const auto* c = &command;
    auto order = [&](Location at, bool interact) {
        order_player(g, plane_of(at), i16::wrap(at.x), i16::wrap(at.y), interact);
    };
    if (auto* start = std::get_if<NewGame>(c)) {
        SineTable sine;
        for (std::size_t i = 0; i < sine.size(); ++i) sine[i] = g.sine[i].value().raw();
        *this = Engine(start->type, start->seeds, sine);
    } else if (auto* pause = std::get_if<Pause>(c)) pause_game(g, flag(pause->paused));
    else if (auto* walk = std::get_if<Walk>(c)) order(walk->to, false);
    else if (auto* pickup = std::get_if<PickUp>(c)) order(pickup->at, true);
    else if (auto* drop = std::get_if<Drop>(c)) order(drop->at, true);
    else if (auto* dig = std::get_if<Dig>(c)) order(dig->at, true);
    else if (auto* attack = std::get_if<Attack>(c)) order(individual(attack->enemy)->cell, true);
    else if (auto* food = std::get_if<RequestFood>(c)) order(individual(food->donor)->cell, true);
    else if (std::get_if<Stop>(c)) stop_player(g);
    else if (auto* recruit = std::get_if<Recruit>(c)) {
        i16 count = 1000;
        if (recruit->count == RecruitCount::five) count = 5;
        if (recruit->count == RecruitCount::ten) count = 10;
        order_recruit(g, count);
    } else if (auto* release = std::get_if<Release>(c)) order_release(g, flag(release->count == ReleaseCount::all));
    else if (auto* alarm = std::get_if<SetAlarm>(c)) set_alarm_drop_state(g, flag(alarm->enabled), 0);
    else if (std::get_if<QueenDropOrLift>(c)) queen_drop_or_lift(g);
    else if (std::get_if<FoundNest>(c)) queen_become_worker(g);
    else if (auto* select = std::get_if<SelectTarget>(c)) {
        if (select->mode == Selection::body || o.tool == game_tool::life_transfer) start_life_transfer(g);
        else target_ant(g);
    } else if (auto* exchange = std::get_if<Exchange>(c)) {
        if (o.tool == game_tool::normal) start_life_transfer(g);
        order(exchange->at.value_or(individual(exchange->body)->cell), false);
    } else if (auto* spider = std::get_if<SpiderWalk>(c)) order(spider->to, spider->fast);
    else if (auto* prey = std::get_if<TargetPrey>(c)) order(individual(prey->prey)->cell, true);
    else if (auto* toggle = std::get_if<ToggleSpider>(c)) toggle_spider(g, toggle->ability == SpiderAbility::hunt);
    else if (auto* warning = std::get_if<SetWarning>(c))
        set_health_warning(g, warning->subject == HealthSubject::black_colony, i16::wrap(warning->percent));
    else if (auto* setting = std::get_if<SetNotification>(c)) {
        const auto enabled = flag(setting->enabled);
        switch (setting->channel) {
        case Notification::pictures: o.picture_dialogs = enabled; break;
        case Notification::advice: o.messages = enabled; break;
        case Notification::chatter: o.silly = enabled; break;
        case Notification::effects: o.effects = enabled; break;
        case Notification::music:
            set_music(g, enabled);
            break;
        }
    } else if (auto* automatic = std::get_if<SetAutomatic>(c)) set_automatic(g, automatic->group, flag(automatic->enabled));
    else if (auto* preset = std::get_if<SetPreset>(c)) set_preset(g, preset->group, i16::wrap(preset->preset));
    else if (auto* jobs = std::get_if<SetBehavior>(c)) weights(g, AllocationKind::behavior, jobs->forage, jobs->dig, jobs->nurse);
    else if (auto* caste = std::get_if<SetCaste>(c)) weights(g, AllocationKind::caste, caste->reproductive, caste->worker, caste->soldier);
    else if (auto* transfer = std::get_if<Transfer>(c))
        transfer_patch(g, i16::wrap(transfer->patch.x), i16::wrap(transfer->patch.y));
    else if (std::get_if<MatingFlight>(c)) mating_flight(g);
    else if (auto* mode = std::get_if<SetDispersal>(c)) set_queen_mode(g, flag(mode->automatic));
    else if (std::get_if<BeginPlacement>(c)) begin_placement(g);
    else if (auto* queen = std::get_if<PlaceQueen>(c)) place_queen(g, i16::wrap(queen->patch.x), i16::wrap(queen->patch.y));
    else if (auto* relocate = std::get_if<Relocate>(c)) answer(&relocate->patch);
    else if (std::get_if<Acknowledge>(c)) answer(nullptr);
    else if (auto* lesson = std::get_if<LessonAction>(c)) {
        switch (lesson->action) {
        case LessonGoal::center_player: case LessonGoal::map_help: case LessonGoal::inspect_population:
            record_lesson_action(g);
            break;
        case LessonGoal::scroll_or_wait:
            g.exercise.navigation = lesson->active ? g.lesson_temp + 1 : g.lesson_temp;
            break;
        default: g.exercise.action = lesson->active ? lesson->action : LessonGoal::none; break;
        }
    } else if (std::get_if<EnterExperiment>(c)) experiment::enter(g);
    else if (std::get_if<LeaveExperiment>(c)) experiment::leave(g, 1);
    else if (auto* wall = std::get_if<PaintWall>(c))
        paint(g, wall->cells, wall->continuation, 1, flag(wall->material == Barrier::rock), wall->material == Barrier::erase);
    else if (auto* digger = std::get_if<Excavate>(c)) paint(g, digger->cells, digger->continuation, 2, flag(digger->fill));
    else if (auto* ant = std::get_if<PlaceAnt>(c)) paint(g, ant->cells, ant->continuation, 3, flag(ant->colony == Side::red));
    else if (auto* supply = std::get_if<PaintFood>(c)) paint(g, supply->cells, supply->continuation, 4, flag(supply->scatter), supply->remove);
    else if (auto* scent = std::get_if<PaintScent>(c)) {
        const int subtype = scent->field == Scent::alarm ? 4 : static_cast<int>(scent->field) - 1;
        paint(g, scent->cells, scent->continuation, 5, i16::wrap(subtype), scent->decrease);
    } else if (auto* kill = std::get_if<Kill>(c)) paint(g, kill->cells, kill->continuation, 6, flag(!kill->scatter));
    else special(g, std::get<Special>(command));
    return A::allowed;
}

}  // namespace simant
