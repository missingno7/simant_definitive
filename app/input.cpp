#include "app.hpp"

namespace frontend {
void App::activate(String id, int value) {
    if (id == "quick" || id == "full")
        start(id == "quick" ? GameType::quick : GameType::full);
    else if (id == "quit")
        quit = true;
    else if (id == "cs" || id == "en")
        ui.tr.czech = id == "cs";
    else if (id == "scale")
        setScale(value * 25);
    else if (id == "auto")
        setScale(0);
    else if (id == "menu") {
        settings = true;
        panelTime = 0;
        ui.focus = "resume";
        close();
    } else if (id == "resume") {
        settings = confirm = false;
        ui.focus = "menu";
        close();
    } else if (id == "end" || id == "back")
        confirm = id == "end";
    else if (id == "return") {
        if (state.decision) apply(Acknowledge{state.decision->id});
        settings = started = confirm = false;
        ui.focus.clear();
        resize(ui.width, ui.height, float(defaultScale) / 100);
    } else if (id == "next")
        ++page;
    else if (id == "prev")
        --page;
    else if (id.starts_with("answer"))
        apply(answers.at(std::stoul(id.substr(6))));
    else if (id == "surface")
        view(Plane::surface);
    else if (id == "blackNest")
        view(Plane::black_nest);
    else if (id == "redNest")
        view(Plane::red_nest);
    else if (id == "center" || id == "show" || id == "showAnt")
        focusPlayer();
    else if (id == "pause")
        apply(Pause{!state.paused});
    else if (id == "slow" || id == "normal" || id == "fast" || id == "ultra") {
        speed = id;
        if (state.paused) apply(Pause{false});
    } else if (id == "zoomIn" || id == "zoomOut")
        world.magnify(id == "zoomIn" ? 1 : -1, middle(world.area));
    else if (id == "five")
        apply(Recruit{RecruitCount::five});
    else if (id == "ten")
        apply(Recruit{RecruitCount::ten});
    else if (id == "all")
        apply(Recruit{RecruitCount::all});
    else if (id == "half")
        apply(Release{ReleaseCount::half});
    else if (id == "free")
        apply(Release{ReleaseCount::all});
    else if (id == "alarm")
        apply(SetAlarm{!state.player.depositing_alarm});
    else if (id == "exchange")
        apply(SelectTarget{state.player.selection == Selection::body ? Selection::none : Selection::body});
    else if (id == "open")
        apply(QueenDropOrLift{});
    else if (id == "found")
        apply(FoundNest{});
    else if (id == "stop")
        apply(Stop{});
    else if (id.ends_with("Order")) {
        for (auto& action : actions)
            if (action.id + "Order" == id) {
                Command command = action.command;
                close();
                apply(command);
                return;
            }
        throw std::logic_error("Missing order " + id);
    } else
        throw std::logic_error("Unbound control " + id);
}

void App::shortcut(String key) {
    if (target) {
        for (auto& order : actions)
            if (order.key == key) {
                activate(order.id + "Order");
                return;
            }
        close();
    }
    static const std::map<String, String> controls{
        {"P", "pause"},  {"1", "five"},      {"2", "ten"},      {"Shift+2", "all"},  {"3", "half"},
        {"4", "free"},   {"0", "stop"},      {"A", "alarm"},    {"X", "exchange"},   {"Q", "open"},
        {"F", "found"},  {"Home", "center"}, {"F1", "surface"}, {"F2", "blackNest"}, {"F3", "redNest"},
        {"+", "zoomIn"}, {"-", "zoomOut"}};
    if (auto it = controls.find(key); it != controls.end()) {
        activate(it->second);
        return;
    }
    if (key.starts_with("pan")) {
        int d = 16 * world.zoom;
        world.pan(key == "panLeft"    ? -d
                  : key == "panRight" ? d
                                      : 0,
                  key == "panUp"     ? -d
                  : key == "panDown" ? d
                                     : 0);
        return;
    }
    auto at = cursor ? cursor : world.pick(pointer);
    if (!at && actor) at = actor->cell;
    if (!at) return;
    for (auto& action : orders(*at))
        if (action.key == key) {
            apply(action.command);
            return;
        }
    if (key == "E")
        apply(PickUp{*at});
    else if (key == "D")
        apply(Drop{*at});
    else if (key == "G")
        apply(Dig{*at});
    else if (key == "W")
        apply(Walk{*at});
    else if (key == "R" || key == "T") {
        auto cell = game.inspect(*at);
        auto id = cell && cell->occupant ? cell->occupant->id : IndividualId{};
        if (key == "R") apply(RequestFood{id});
        else apply(Attack{id});
    }
}

void App::aim(Action action) {
    ui.focus.clear();
    if (!cursor)
        cursor = actor && actor->cell.plane == world.plane ? actor->cell : world.pick(middle(world.area));
    if (!cursor) return;
    auto at = *cursor;
    at.x += int(action == Action::right) - int(action == Action::left);
    at.y += int(action == Action::down) - int(action == Action::up);
    if (game.inspect(at)) cursor = at;
    auto p = world.project(*cursor);
    if (!contains(world.area, p)) world.show(*cursor);
    ui.keyboard = true;
}

void App::point(Input in) {
    pointer = in.at;
    auto hit = ui.hit(pointer);
    bool background = started && !settings && !state.decision && !target && !hit;
    if (captured) {
        if (in.action == Action::hover) {
            if (std::abs(pointer.x - dragOrigin.x) + std::abs(pointer.y - dragOrigin.y) > ui.px(5))
                dragging = true;
            if (dragging) world.pan(lastDrag.x - pointer.x, lastDrag.y - pointer.y);
            lastDrag = pointer;
        }
        if (in.action == Action::release) {
            captured = false;
            auto at = world.pick(pointer);
            if (!dragging && at && background) {
                if (state.player.selection == Selection::body)
                    apply(orders(*at).front().command);
                else if (actor && actor->kind == Species::spider)
                    apply(SpiderWalk{*at});
                else
                    apply(Walk{*at});
            }
            dragging = false;
        }
        return;
    }
    if (target && !hit && (in.action == Action::press || in.action == Action::context)) {
        close();
        return;
    }
    if (background && ui.down.empty()) {
        cursor.reset();
        if (in.action == Action::scroll) {
            world.magnify(in.delta, pointer);
            return;
        }
        if (in.action == Action::context) {
            ui.keyboard = false;
            if (auto at = world.pick(pointer)) open(*at);
            return;
        }
        if (in.action == Action::press) {
            ui.focus.clear();
            ui.keyboard = false;
            captured = true;
            dragging = in.delta != 0;
            dragOrigin = lastDrag = pointer;
            return;
        }
    }
    if (in.action == Action::context) return;
    int value{};
    auto id = ui.input(in, value);
    if (!id.empty()) activate(id, value);
}

void App::input(Input in) {
    if (in.action == Action::hover && !captured && !cursor && !ui.keyboard && ui.down.empty()) {
        auto hit = ui.hit(in.at);
        if ((!hit && ui.hot.empty()) || (hit && hit->id == ui.hot)) {
            pointer = in.at;
            return;
        }
    }
    dirty = true;
    if (in.action == Action::cancel) {
        if (state.decision) return;
        if (target || cursor) {
            close();
            ui.focus.clear();
        } else if (settings)
            activate(confirm ? "back" : "resume");
        else if (state.player.selection != Selection::none)
            apply(SelectTarget{Selection::none});
        else if (started && ui.keyboard && !ui.focus.empty()) {
            ui.focus.clear();
            ui.keyboard = false;
        } else if (started)
            activate("menu");
        return;
    }
    if (in.action == Action::shortcut) {
        if (started && !settings && !state.decision) shortcut(in.key);
        return;
    }
    if (in.action == Action::press || in.action == Action::release || in.action == Action::hover ||
        in.action == Action::context || in.action == Action::scroll) {
        point(in);
        return;
    }
    if (started && !target && !settings && !state.decision && (!ui.keyboard || !ui.find(ui.focus)) &&
        in.action != Action::next && in.action != Action::previous) {
        aim(in.action);
        if (in.action == Action::activate && cursor) open(*cursor);
        return;
    }
    cursor.reset();
    int value{};
    String id = ui.input(in, value);
    if (!id.empty()) activate(id, value);
}
} // namespace frontend
