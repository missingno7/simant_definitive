#include "app.hpp"

namespace frontend {
String App::reason(Admission a) const {
    static constexpr const char* keys[]{
        "",           "invalid",  "outside",       "plane",      "over",      "pending",     "stale",
        "stale",      "noPlayer", "needAnt",       "needSpider", "needQueen", "needSurface", "deeper",
        "targeting",  "here",     "idle",          "wrong",      "loaded",    "unloaded",    "missing",
        "ineligible", "room",     "requiresFull",  "tooSmall",   "noColony",  "noBreeders",  "noQueens",
        "range",      "lesson",   "requiresQuick", "experiment"};
    return a == Admission::allowed ? "" : ui.tr(keys[int(a)]);
}

String App::caste(Caste c) const {
    static constexpr const char* keys[]{"ant",   "brood", "worker",  "soldier", "male",
                                        "young", "queen", "replete", "fight",   "ant"};
    return ui.tr(keys[int(c)]);
}

String App::name(const CellInfo& cell) const {
    if (cell.food && cell.occupant && cell.occupant->controlled)
        return ui.tr("food") + "  × " + std::to_string(cell.food);
    if (cell.occupant) {
        auto& ant = *cell.occupant;
        return ui.tr(ant.controlled            ? "you"
                     : ant.colony == Side::red ? "red"
                                               : "black") +
               "  ·  " + caste(ant.caste);
    }
    if (state.spider) {
        auto spider = game.individual(state.spider->id);
        if (spider && spider->cell == cell.at) return ui.tr("spider");
    }
    if (cell.food) return ui.tr("food") + "  × " + std::to_string(cell.food);
    if (cell.entrance) return ui.tr(cell.at.plane == Plane::surface ? "entrance" : "exit");
    if (cell.pebble) return ui.tr("stone");
    if (cell.at.plane != Plane::surface) return ui.tr(cell.diggable ? "dirt" : "tunnel");
    return ui.tr("ground");
}

std::vector<Order> App::orders(Location at) const {
    auto cell = game.inspect(at).value();
    std::vector<Order> result;
    auto add = [&](String id, String key, Command command, bool explain = false) {
        if (explain || game.can(command) == Admission::allowed)
            result.push_back({id, ui.tr(id), key, std::move(command)});
    };
    auto id = cell.occupant ? cell.occupant->id : IndividualId{};
    if (!cell.occupant && state.spider) {
        auto spider = game.individual(state.spider->id);
        if (spider && spider->cell == at) id = spider->id;
    }
    if (state.player.selection == Selection::body) {
        add("exchange", "X", Exchange{id}, true);
        return result;
    }
    if (actor && actor->cell == at) {
        add("open", "Q", QueenDropOrLift{});
        add("found", "F", FoundNest{});
    }
    if (id != IndividualId{}) {
        add("attack", "T", Attack{id});
        add("ask", "R", RequestFood{id});
        add("prey", "T", TargetPrey{id});
    }
    if (cell.food || cell.pebble || cell.liftable || cell.occupant)
        add(cell.food && state.player.hungry ? "eat" : "pick", "E", PickUp{at});
    add("drop", "D", Drop{at});
    add("dig", "G", Dig{at});
    if (actor && actor->kind == Species::spider)
        add("walk", "W", SpiderWalk{at});
    else
        add(cell.entrance ? (at.plane == Plane::surface ? "enter" : "leave") : "walk", "W", Walk{at});
    if (id != IndividualId{}) add("exchange", "X", Exchange{id});
    if (!cell.food && !cell.occupant && !cell.liftable && !cell.pebble) add("pick", "E", PickUp{at});
    add("stop", "0", Stop{});
    if (result.empty()) add("walk", "W", Walk{at}, true);
    return result;
}

void App::open(Location at) {
    actions = orders(at);
    target = at;
    auto cell = game.inspect(at).value();
    targetLabel = name(cell);
    targetColor = cell.occupant ? (cell.occupant->colony == Side::red ? red : bone)
                  : cell.food   ? green
                                : bone;
    ui.focus = actions.front().id + "Order";
    ui.hot.clear();
    ui.hoverMs = 0;
    dirty = true;
}

void App::menu() {
    ui.modal();
    CLAY (
        ui.menu(targetLabel, world.project(*target), 264, int(actions.size()), 8 * world.zoom + ui.px(12))) {
        CLAY (ui.row(grow, ui.fixed(32), 6, 10)) {
            ui.text(targetLabel, 16, targetColor, true);
        }
        bool first = true;
        for (auto& action : actions) {
            auto a = game.can(action.command);
            Widget w{action.id + "Order",     action.label, Role::item, first,
                     a != Admission::allowed, reason(a)};
            auto b = ui.row(grow, ui.fixed(36), 8, 12);
            Color ink = w.disabled ? dim : first ? night : bone;
            CLAY (ui.control(w, b, raised)) {
                ui.text(w.label, 15, ink, true);
                space();
                if (first) ui.text(ui.tr("leftClick"), 13, ink);
                ui.text(action.key, 14, ink, true);
            }
            first = false;
        }
    }
}
} // namespace frontend
