#include "app.hpp"

namespace frontend {
void App::bar() {
    bool compact = ui.compact();
    auto b = ui.row(grow, ui.fixed(compact ? 52 : 60), compact ? 8 : 20, 12);
    b.backgroundColor = panel;
    CLAY (b) {
        ui.button({"menu", ui.tr("menu")}, fit, 36, compact ? 9 : 14, compact ? "" : ui.tr("escape"));
        CLAY (ui.column()) {
            ui.text(ui.tr(state.type == GameType::quick ? "quick" : "full"), 16, bone, true);
            ui.text(ui.tr(state.type == GameType::quick ? "quickGoal" : "fullGoal"), 14, muted);
        }
        space();
        auto alert = state.red_attack_remaining > 0 ? assets.lineAt(1020, 5) : advice;
        if (!alert.empty()) {
            ui.paragraph(alert, ui.px(compact ? 182 : 360), 14, amber);
            ui.button({"show", ui.tr("show")}, fit, 32, 8);
            space();
        } else {
            ui.text(ui.tr("hint"), compact ? 14 : 15, muted);
            space();
        }
        ui.choices(Role::tab, {"surface", "blackNest", "redNest"},
                   world.plane == Plane::surface      ? "surface"
                   : world.plane == Plane::black_nest ? "blackNest"
                                                      : "redNest");
        CLAY (ui.row(fit, fit, 6)) {
            if (!compact) ui.text(ui.tr("speed"), 14, muted, true);
            ui.button({"pause", ui.tr(state.paused ? "play" : "pause"), Role::toggle, state.paused, false,
                       ui.tr("pauseTip")},
                      fit, 34, compact ? 8 : 10, compact ? "" : "P");
            ui.choices(Role::segment, {"slow", "normal", "fast", "ultra"}, state.paused ? "" : speed);
        }
    }
}

void App::orderButton(String id, String label, String key, Command command, bool selected) {
    auto a = game.can(command);
    auto tip = a == Admission::allowed ? ui.tr(id + "Tip") : reason(a);
    ui.button({id, label, id == "alarm" || id == "exchange" ? Role::toggle : Role::button, selected,
               a != Admission::allowed, tip},
              fit, 36, ui.compact() ? 6 : 12, key);
}

void App::commandBar() {
    bool compact = ui.compact();
    auto& p = state.player;
    CLAY (ui.column(fit, fit, 1)) {
        ui.text(ui.tr("followers"), 14, muted);
        ui.text(std::to_string(p.followers), 18, bone, true);
    }
    CLAY (ui.row(fit, fit, 4)) {
        ui.text(ui.tr("recruit"), 14, muted, true);
        orderButton("five", ui.tr("five"), "1", Recruit{RecruitCount::five});
        orderButton("ten", ui.tr("ten"), "2", Recruit{RecruitCount::ten});
        orderButton("all", ui.tr("all"), ui.tr("shift"), Recruit{RecruitCount::all});
    }
    CLAY (ui.row(fit, fit, 4)) {
        ui.text(ui.tr("release"), 14, muted, true);
        orderButton("half", ui.tr("half"), "3", Release{ReleaseCount::half});
        orderButton("free", ui.tr("all"), "4", Release{ReleaseCount::all});
    }
    orderButton("alarm", ui.tr(compact ? "alarmShort" : "alarm"), "A", SetAlarm{!p.depositing_alarm},
                p.depositing_alarm);
    bool exchange = p.selection == Selection::body;
    orderButton("exchange", ui.tr("exchange"), "X",
                SelectTarget{exchange ? Selection::none : Selection::body}, exchange);
}

void App::strip() {
    bool compact = ui.compact();
    auto b = ui.row(grow, ui.fixed(compact ? 68 : 76), compact ? 9 : 24, 12);
    b.backgroundColor = panel;
    auto& p = state.player;
    CLAY (b) {
        Widget w{"center", ui.tr("center"), Role::button,
                 false,    !actor,          ui.tr("center") + "  ·  " + ui.tr("home")};
        auto card = ui.row(fit, ui.fixed(60), compact ? 8 : 12, 10);
        CLAY (ui.control(w, card, {46, 38, 23, 255})) {
            if (actor)
                ui.canvas(ui.fixed(46), ui.fixed(46),
                          [this](Rect r) { world.portrait(ui, r, game, actor->cell); });
            CLAY (ui.column()) {
                ui.text(std::to_string(p.health), 23, amber, true);
                ui.text(ui.tr("health"), 13, muted);
            }
            auto body = actor && actor->kind == Species::spider ? ui.tr("spider")
                                                                : caste(actor ? actor->caste : Caste::none);
            static constexpr const char* loads[]{"empty", "egg", "food", "dirt", "stone"};
            auto load = actor ? actor->load : Load::none;
            CLAY (ui.column(fit, fit, 2)) {
                CLAY (ui.row(fit, fit, 8)) {
                    ui.text(body, 15, bone, true);
                    ui.text(ui.tr(loads[int(load)]), 14, load == Load::food ? green : muted);
                }
                ui.canvas(grow, ui.fixed(9), [this](Rect r) {
                    auto& player = state.player;
                    fill(ui.renderer, r, night, 2);
                    fill(ui.renderer, {r.x, r.y, r.w * std::clamp(player.health, 0, 100) / 100, r.h}, amber,
                         2);
                    fill(ui.renderer, {r.x + r.w * player.warning / 100, r.y - 1, ui.px(2), r.h + 2}, bone);
                });
                ui.text(p.hungry ? ui.tr("hungry") : ui.tr("threshold") + "  ·  " + std::to_string(p.warning),
                        13, muted);
            }
        }
        space();
        commandBar();
        space();
        CLAY (ui.column(ui.fixed(compact ? 134 : 258), fit, 4)) {
            for (bool black : {true, false}) {
                auto& colony = black ? state.black : state.red;
                Color ink = black ? bone : red;
                CLAY (ui.row(grow, fit, 6)) {
                    ui.text(ui.tr(black ? "black" : "red"), 15, ink, true);
                    space();
                    if (!compact) ui.text(ui.tr("population"), 14, muted);
                    ui.text(std::to_string(colony.adults), 16, ink, true);
                    if (!compact) ui.text(ui.tr("colonyHealth"), 14, muted);
                    ui.text(std::to_string(colony.health) + "%", 14, ink);
                }
            }
        }
    }
}

void App::play() {
    const int top = ui.px(ui.compact() ? 52 : 60);
    const int bottom = ui.px(ui.compact() ? 68 : 76);
    world.resize({0, top, ui.width - (settings ? ui.px(390) : 0), ui.height - top - bottom});
    auto window = ui.column(grow, grow);
    window.backgroundColor = night;
    CLAY (window) {
        bar();
        ui.canvas(grow, grow,
                  [this](Rect) { world.draw(ui, game, actor, target ? target : cursor, false); });
        strip();
    }
    if (settings)
        preferences();
    else if (state.decision)
        decision();
    else if (target)
        menu();
    else {
        auto foot = ui.row(fit, ui.fixed(48), 10, 8);
        foot.backgroundColor = panel;
        foot.cornerRadius = CLAY_CORNER_RADIUS(float(ui.px(8)));
        CLAY (ui.floating(foot, {ui.px(14), ui.height - bottom - ui.px(62)})) {
            ui.icon({"zoomOut", ui.tr("zoomOut"), Role::icon, false, world.zoom == 1}, "−");
            ui.text(std::to_string(world.zoom) + "×", 15, bone, true);
            ui.icon({"zoomIn", ui.tr("zoomIn"), Role::icon, false, world.zoom == 10}, "+");
            if (state.player.selection == Selection::body)
                ui.text(assets.lineAt(1010, 3), 15, amber, true);
            else if (state.paused) {
                ui.text(ui.tr("paused"), 16, amber, true);
                ui.text(ui.tr("pauseTip"), 15);
            }
            if (actor &&
                (actor->cell.plane != world.plane || !contains(world.area, world.project(actor->cell))))
                ui.button({"showAnt", ui.tr("center")}, fit, 34, 10, ui.tr("home"));
            if (game.can(QueenDropOrLift{}) == Admission::allowed)
                ui.button({"open", ui.tr("open")}, fit, 34, 10, "Q");
            if (game.can(FoundNest{}) == Admission::allowed)
                ui.button({"found", ui.tr("found")}, fit, 34, 10, "F");
            if (game.can(Stop{}) == Admission::allowed) ui.button({"stop", ui.tr("stop")}, fit, 34, 10, "0");
        }
        if (messageMs > 0) {
            auto toast = ui.card("notice", message, 390);
            toast.layout.padding = CLAY_PADDING_ALL(ui.px(12));
            CLAY (ui.floating(toast, {ui.px(14), top + ui.px(14)})) {
                ui.paragraph(message, ui.px(366), 16, bone);
            }
        }
    }
}
} // namespace frontend
