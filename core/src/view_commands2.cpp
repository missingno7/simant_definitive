#include "simant/view_commands2.hpp"

#include <algorithm>

#include "session_view.hpp"
#include "simant/game_commands.hpp"
#include "simant/player_commands.hpp"
#include "simant/table.hpp"

namespace simant {
namespace {
using Kind = Command::Kind;

// recon: ToggleHistButton (src/ui/history_window.c)
void toggle_graph(History& h, i16 index) {
    // stop: invalid
    if (index < 0 || index >= 10) throw Fault("ToggleHistButton: invalid series");
    auto& graphs = h.graphs;
    constexpr i16 empty{-32768};
    auto release = [&](i16 graph) {
        h.shown[graph] = 0;
        h.free_colors |= i16{1} << h.colors[graph];
    };
    if (h.shown[index]) {
        for (i16 i = 0; i < 4; ++i)
            if (graphs[i] == index) {
                // The last copied word is immediately overwritten by the sentinel.
                for (; i < 3; ++i) graphs[i] = graphs[i + 1];
                graphs[3] = empty;
                break;
            }
        release(index);
    } else {
        h.shown[index] = 1;
        if (graphs[3] != empty) release(graphs[3]);
        for (i16 i = 3; i > 0; --i) graphs[i] = graphs[i - 1];
        graphs[0] = index;
        for (i16 color = 0, bit = 1; color < 4; ++color, bit <<= 1)
            if (h.free_colors & bit) {
                h.free_colors &= ~bit;
                h.colors[index] = color;
                break;
            }
    }
}

// recon: ProcInfoEvent (src/ui/info_cards.c)
void info_event(Game& g, const Command& c) {
    auto& v = g.view;
    if (c.kind == Kind::info_back) {
        const i16 previous = v.info_cards[(v.info_index - 1) & 15];
        if (!previous) return;
        v.info_card = previous;
        window_draw(g, Window::info);
        --v.info_index;
    } else if (c.kind == Kind::info_follow_link) {
        // stop: invalid
        if (c.value < 2) throw Fault("ProcInfoEvent: invalid card link");
        v.info_cards[++v.info_index & 15] = c.value;
        v.info_card = c.value;
        v.info_cards[(v.info_index + 1) & 15] = 0;
        window_draw(g, Window::info);
    } else {
        // sink: command PopUpInfoWindow. The app displays the selected link.
        effect(g, "PopUpInfoWindow", {c.value});
    }
}

// recon: OpenMapYard (src/ui/view_dialog_helpers.c)
// recon: OpenInfoWindow (src/ui/info_cards.c)
// recon: OpenEditWindow (src/ui/edit_view.c)
// recon: OpenHistoryWindow (src/ui/history_window.c)
// recon: OpenCasteWindow (src/ui/colony_controls.c)
// recon: OpenModeWindow (src/ui/colony_controls.c)
void open_view(Game& g, Window window, EditInput& edit) {
    switch (window) {
    case Window::map:
        if (g.schedule.open(Window::yard)) window = Window::yard;
        else if (!g.schedule.open(Window::map)) return return_patch(g, edit);
        break;
    case Window::info:
        if (!g.schedule.open(window)) {
            g.view.info_card = g.view.info_cards[0] = 0x80;
            g.view.info_index = 0;
        }
        break;
    case Window::edit: case Window::history: case Window::caste: case Window::behavior: break;
    // stop: invalid
    default: throw Fault("ProcMenu: invalid view");
    }
    raise_window(g, window);
}

// recon: ProcMenu (src/ui/game_menu.c)
// recon: SetYardMode (src/ui/view_commands.c)
// recon: MapToYard (src/ui/view_dialog_helpers.c)
// recon: ProcYardEvent (src/ui/yard_window.c)
void yard_mode(Game& g, const Command& c, ActionInput& action) {
    // effect: rule view-commands
    const i16 mode = c.value;
    // stop: invalid
    if (mode < 0 || mode > 3) throw Fault("SetYardMode: invalid mode");
    auto& s = g.schedule;
    const i16 admission[] = {3};
    YardViewInput view{s.open(Window::yard), action.map_open, false, action, admission};
    if (c.window == Window::yard) {
        if (action.front != Window::yard) return;
        // A button calls SetYardMode even when the selected mode is unchanged.
        g.view.yard_mode = mode;
        return redraw_yard(g, view);
    }
    auto swap = [&] {
        std::erase(s.windows, Window::map);
        window_changed(g);
        s.windows.insert(s.windows.begin(), Window::yard);
    };
    if (g.view.yard_mode != mode) {
        g.view.yard_mode = mode;
        if (!view.yard_open && view.map_open) {
            swap();
            view.yard_open = true;
            view.map_open = false;
            redraw_yard(g, view, 3);
        }
        redraw_yard(g, view);
    }
    if (g.view.plane != 0) {
        if (!view.yard_open && view.map_open) swap();
        select_yard_plane(g, view);
    }
    if (!s.open(Window::yard)) raise_window(g, Window::yard);
}

// recon: MapAreaEvent (src/ui/minimap.c)
// recon: OpenMiniMapWin (src/ui/minimap.c)
void center_tile(Game& g, const Command& c, ActionInput& action) {
    if (action.front != Window::minimap && action.front != Window::map) return;
    if (!c.plane) return;
    const i16 plane = *c.plane;
    if (plane != g.view.plane || plane < 1 || plane > 3) return;
    const i16 width = plane == 1 ? i16{128} : i16{64};
    if (c.value < 0 || c.value >= width || c.y < 0 || c.y >= 64) return;
    center_view(g, c.value, c.y, action.edit);
    edit_update_draw(g, action.edit);
    if (c.double_click && action.front != Window::minimap) raise_window(g, Window::edit);
}

// recon: win_track_move (src/window/move_resize.c)
// recon: win_track_resize (src/window/move_resize.c)
// recon: win_lower_or_dismiss (src/window/lifecycle.c)
void layout_changed(Game& g) {
    window_changed(g);
    redraw_windows(g);
}

}  // namespace

// recon: win_Close (src/window/lifecycle.c)
// Transient menus are absent from schedule.windows. Only the live session
// runs the window state hook and redraws the windows exposed by the close.
void close_popup(Game& g, const EditInput& edit) {
    if (edit.clock) layout_changed(g);
}

// recon: win_DoProxMenu (src/window/object_attributes.c)
void accept_proximity_menu(Game& g, const EditInput& edit, u16 polls) {
    if (!edit.clock) return;
    for (u16 i = 0; i < polls; ++i) edit.clock->advance();
    close_popup(g, edit);
}

// recon: main (src/startup/main.c)
// recon: yard_refresh_message_area (src/ui/yard_window.c)
void update_yard_window(Game& g, YardViewInput& view) {
    auto& s = g.schedule;
    if (s.clock.waited_enough(s.yard_stamp, 72) || g.view.yard_mode <= 2)
        redraw_yard(g, view);
    else if (g.view.map_pending) {
        if (g.view.map_message && next_tick(view.action.edit) > g.view.map_deadline)
            g.view.map_message = 0;
        g.view.map_pending = 0;
    }
}

// recon: CalcScore (src/ui/scenario_dialogs.c)
i32 calc_score(const Game& g, Array<i16, 8>& scores) {
    constexpr auto weights = table<i8>({13, 17, 19, 23, 29, 31, 37, 41});
    const auto& h = g.history;
    scores.fill(0);
    i16 k = (h.start - h.count) & 63;
    i16 sum = 0;
    for (i16 i = 0; i < h.count; ++i) {
        sum += h.black_health[k];
        k = (k + 1) & 63;
    }
    if (h.count > 0) scores[0] = sum / h.count;
    k = (h.start - h.count) & 63;
    i16 sum2 = 0;
    sum = 0;
    for (i16 i = 0; i < h.count; ++i) {
        sum += h.black_food[k];
        sum2 += h.red_food[k];
        k = (k + 1) & 63;
    }
    i16 n = sum2 + sum;
    if (n > 0) scores[1] = i32(sum) * 100 / n;
    if (h.eggs_laid > 0) scores[2] = (h.eggs_laid - h.eggs_died) * 100 / h.eggs_laid;
    else scores[2] = 100;
    n = g.black.lost + g.red.lost;
    if (n > 0) scores[3] = g.black.lost * 100 / n;
    else scores[3] = 100;
    if (g.type == game_type::full || g.type == game_type::experimental) {
        n = g.red.colonies_started + g.black.colonies_started;
        if (n > 0) scores[4] = i32(g.black.colonies_started) * 100 / n;
        else scores[4] = 100;
        n = g.black.colonies_killed + g.black.colonies_started;
        if (n > 0) scores[5] = i32(g.black.colonies_started) * 100 / n;
        else scores[5] = 100;
        sum = 0;
        for (i16 j = 0; j < 16; ++j)
            for (k = j < 5 ? i16{3} : i16{2}; k < 12; ++k)
                if (g.yard.black[k][j]) ++sum;
        if (sum > 0) scores[6] = i32(sum) * 100 / 155;
        sum = 0;
        for (i16 j = 0; j < 16; ++j)
            for (k = 0; k < 2 || (j < 5 && k < 3); ++k)
                if (g.yard.black[k][j]) ++sum;
        if (sum > 0) scores[7] = i32(sum) * 100 / 37;
    }
    i32 score = g.player.health;
    for (k = 0; k < 8; ++k) score += i32(scores[k]) * weights[k] * 51;
    const i32 time = g.clocks.game_time;
    const bool full = g.type == game_type::full;
    if (!full) score = score * 29 / 10;
    const i16 scale = full ? i16{81} : i16{41};
    if (time < scale * 100) {
        i32 q = time / 100;
        if (q <= 0) q = 1;
        score = q * score / scale;
    }
    if (full) score *= 5;
    return time + score;
}

// recon: DrawControlLevels (src/ui/colony_controls.c)
Array<i32, 3> control_labels(const Game& g, AllocationKind allocation) {
    const auto& a = allocation == AllocationKind::behavior ? g.controls.activity : g.controls.caste;
    const auto& counts = g.black.activity_counts;
    i32 total = g.black.castes[0];
    if (allocation == AllocationKind::behavior) total = i32(counts[2]) + counts[1] + counts[0];
    Array<i32, 3> labels;
    for (i16 i = 0; i < 3; ++i) {
        if (a.display_percent) labels[i] = (i32{100} * a.levels[i] + 0x3fff) / 65535;
        else labels[i] = (a.levels[i] * u32(total) + 0x3fff) / 65535;
    }
    return labels;
}

// recon: drawHistGraph (src/ui/history_window.c)
HistoryPlot history_plot(const Game& g, i16 series, i16 height) {
    // stop: invalid
    if (height <= 0 || height > 16384) throw Fault("drawHistGraph: invalid plot height");
    const auto& h = g.history;
    using Samples = Array<i16, 64>;
    Array<const Samples*, 10> data;
    data[0] = &h.black_population;
    data[1] = &h.black_food;
    data[2] = &h.black_health;
    data[3] = &h.surface_food;
    data[4] = &h.expired;
    data[5] = &h.red_population;
    data[6] = &h.red_food;
    data[7] = &h.red_health;
    data[8] = &h.eaten;
    data[9] = &h.killed;
    // recon: HistGraphs, AltHistGraphs (src/simulation/tables.c)
    constexpr auto paired = table<i16>({5, 6, 7, 3, 9, 0, 1, 2, 9, 8});
    HistoryPlot plot;
    plot.label = (series & 1) * 5 + (series >> 1);
    const auto& samples = *data[plot.label];
    const auto& other = *data[paired[plot.label]];
    i16 peak = 0;
    for (i16 n = h.count; n > 0; --n) {
        const i16 j = (h.start - n) & 63;
        peak = std::max(peak, std::max(samples[j], other[j]));
    }
    i16 mul = 1, div = 1;
    if (peak > 0) {
        while (peak * mul < height) ++mul;
        if (mul > 1) --mul;
        else while (peak / div > height) ++div;
    }
    for (i16 n = 0; n < 64; ++n) {
        const i16 v = samples[(h.start + n) & 63];
        plot.values[n] = v;
        if (div == 1) plot.heights[n] = v * mul;
        else plot.heights[n] = v / div;
    }
    return plot;
}

// recon: EndGameDialog, ScoreDialog (src/ui/scenario_dialogs.c)
Score score_dialog(const Game& g) {
    Score result;
    result.total = calc_score(g, result.components);
    i32 scaled = result.total;
    if (g.type == game_type::full) scaled /= 5;
    result.rating = g.black_won ? i16{0} : i16{5};
    for (i32 threshold = 214220; threshold <= 856880; threshold += 214220)
        if (scaled >= threshold) ++result.rating;
    return result;
}

// recon: YellowHelp (src/ui/yellow_commands.c)
i16 player_help_picture(const Game& g) {
    if (g.player.mode) return 4505;
    return g.player.type == 0x40 ? i16{4503} : i16{4501};
}

// recon: ui_choice_prompt (src/window/alerts.c)
// recon: ui_prompt_save_discard_cancel (src/startup/game_session.c)
void open_prompt(Game& g, Prompt prompt) {
    auto& s = g.schedule;
    // stop: invalid
    if (modal_window(g)) throw Fault("ui_choice_prompt: nested prompt");
    s.prompt = prompt;
    s.quitting = false;
    s.dialog_result.reset();
    // Generic choices save a screen rectangle. Only the dirty-game prompt
    // opens a window and redraws the exposed views on close.
    if (prompt == Prompt::save_decision) raise_window(g, Window::save_prompt);
}

// recon: OpenMiniMapWin (src/ui/minimap.c)
// recon: ScoreDialog (src/ui/scenario_dialogs.c)
bool modal_window(const Game& g) {
    if (g.schedule.prompt) return true;
    const auto& w = g.schedule.windows;
    return !w.empty() && (w.front() == Window::minimap || w.front() == Window::score ||
                          w.front() == Window::player_help);
}

// recon: OpenMiniMapWin (src/ui/minimap.c)
// recon: ScoreDialog (src/ui/scenario_dialogs.c)
// recon: ui_choice_prompt (src/window/alerts.c)
// recon: ui_prompt_save_discard_cancel (src/startup/game_session.c)
void dismiss_or_center(Game& g, const Command& c) {
    auto& s = g.schedule;
    if (s.prompt) {
        const bool save = *s.prompt == Prompt::save_decision;
        if (c.kind != (save ? Kind::dialog_save_decision : Kind::dialog_choose)) return;
        const i16 count = save || *s.prompt == Prompt::yes_no_cancel ? i16{3} : i16{2};
        // stop: invalid
        if (c.value < 0 || c.value >= count) throw Fault("dialog: result outside button set");
        for (u16 i = 0; i < c.elapsed; ++i) s.clock.advance();
        if (save) close_window(g, Window::save_prompt);
        s.prompt.reset();
        s.dialog_result = c.value;
        return;
    }
    auto a = inputs(g);
    if (a.front == Window::minimap && c.kind == Kind::center_tile) return center_tile(g, c, a);
    const bool map = a.front == Window::minimap && c.kind == Kind::open_view && c.window == Window::map;
    if (!map && c.kind != Kind::dialog_continue && c.kind != Kind::window_close &&
        !(a.front == Window::minimap && c.kind == Kind::window_focus_or_dismiss)) return;
    auto& clock = g.schedule.clock;
    u16 elapsed = c.elapsed;
    if (!elapsed && a.front == Window::player_help) elapsed = 1;
    for (u16 i = 0; i < elapsed; ++i) {
        clock.advance();
        if (a.front == Window::player_help && clock.waited_enough(clock.dialog_stamp, clock.dialog_delay))
            break;
    }
    close_window(g, a.front);
    if (map) open_view(g, Window::map, a.edit);
}

// recon: ProcMenu (src/ui/game_menu.c)
// recon: ProcMapEvent (src/ui/map_window.c)
// recon: EditScentMenu (src/ui/editor_menus.c)
// recon: DoTab (src/ui/editor_menus.c)
// recon: GotoSpider (src/ui/view_commands.c)
// recon: GotoBQueen (src/ui/view_commands.c)
// recon: GotoRQueen (src/ui/view_commands.c)
// recon: DrawCastePopUp (src/ui/scenario_dialogs.c)
// recon: DoWinHelp (src/ui/scenario_dialogs.c)
// recon: win_translate_pending_event (src/window/events.c)
// recon: win_dispatch_desktop_click (src/window/events.c)
void view_command(Game& g, const Command& c, ActionInput& a) {
    auto& windows = g.schedule.windows;
    auto& edit = a.edit;
    auto& v = g.view;
    switch (c.kind) {
    case Kind::history_toggle_series:
        if (a.front == Window::history) toggle_graph(g.history, c.value);
        return;
    case Kind::history_inspect:
        // sink: command win_DrawHistoryWindow. The app selects the sample.
        if (a.front == Window::history) effect(g, "win_DrawHistoryWindow", {3});
        return;
    case Kind::info_follow_link: case Kind::info_back: case Kind::info_popup:
        if (a.front == Window::info) info_event(g, c);
        return;
    case Kind::open_view: return open_view(g, c.window, edit);
    case Kind::switch_primary:
        return open_view(g, a.front == Window::edit ? Window::map : Window::edit, edit);
    case Kind::yard_mode: return yard_mode(g, c, a);
    case Kind::return_patch: return return_patch(g, edit);
    case Kind::edit_scent:
        if (a.front != Window::edit) return;
        // stop: invalid
        if (c.value < -1 || c.value > 4) throw Fault("EditScentMenu: invalid layer");
        accept_proximity_menu(g, edit, 1);
        // EditScentMenu calls ForceUpdateEdit after changing the layer.
        v.scent_layer = c.value;
        return edit_update_draw(g, edit);
    case Kind::center_tile: return center_tile(g, c, a);
    // effect: rule view-commands
    case Kind::scroll: scroll_view(g, c.value, c.y, edit); return;
    case Kind::focus_player:
        // recon: YellowCommandKey (src/ui/yellow_commands.c)
        if (c.value) effect(g, "myBeginSound", {15, 0, 0x7e}); // Home key only
        return goto_my_ant(g, edit);
    case Kind::focus_spider: {
        const auto& spider = g.creatures.spider;
        if (!spider.enabled) return effect(g, "myBeginSound", {1, 0, 0x7e});
        return goto_point(g, 1, spider.x >> 4, spider.y >> 4, edit);
    }
    case Kind::focus_black_queen: case Kind::focus_red_queen: {
        const bool black = c.kind == Kind::focus_black_queen;
        const auto& p = black ? g.black.last_egg : g.red.last_egg;
        return goto_point(g, black ? i16{2} : i16{3}, p[0], p[1], edit);
    }
    case Kind::minimap:
        if (a.front == Window::edit) raise_window(g, Window::minimap);
        return;
    case Kind::map_traces_toggle:
        if (a.front == Window::map) v.hide_map_actors = v.hide_map_actors ? i16{0} : i16{1};
        return;
    case Kind::score: {
        Array<i16, 8> scores;
        // effect: rule score-dialog
        // effect: artifact score-dialog
        g.history.score = calc_score(g, scores);
        return raise_window(g, Window::score);
    }
    case Kind::population:
        if (a.front != Window::map) return;
        // effect: rule tutorial-observations
        g.lesson_temp = 1;
        raise_window(g, Window::population);
        for (u16 i = 0; i < c.elapsed; ++i) g.schedule.clock.advance();
        return close_window(g, Window::population);
    case Kind::help:
        if (c.window == Window::player_help) {
            // recon: YellowCommand (src/ui/yellow_commands.c)
            // recon: YellowHelp (src/ui/yellow_commands.c)
            if (g.player.mode > 1) return;
            if (c.elapsed) {
                // processEdit held selection, followed by the AntMenu choice.
                wait_for_click(a);
                g.player.died = 0;
                effect(g, "snd_service_pending");
                accept_proximity_menu(g, edit, c.elapsed);
            }
            raise_window(g, c.window);
            g.schedule.clock.dialog_stamp = g.schedule.clock.tick;
            g.schedule.clock.dialog_delay = 30 * 18;
            return;
        }
        if (a.front != c.window || windows.empty()) return;
        // effect: rule tutorial-observations
        if (a.front == Window::map) g.lesson_temp = 1;
        // ButtonHeldInit / ButtonHeld (src/window/menu_helpers.c).
        for (u16 i = 0; i < c.elapsed; ++i) g.schedule.clock.advance();
        window_changed(g);
        return window_draw(g, a.front);
    // sink: command AboutDialog. The app opens the About page.
    case Kind::about: return effect(g, "AboutDialog");
    case Kind::window_close:
        if (!windows.empty()) close_window(g, a.front);
        return;
    case Kind::window_lower:
        if (windows.empty()) return;
        std::rotate(windows.begin(), windows.begin() + 1, windows.end());
        return layout_changed(g);
    case Kind::window_focus_or_dismiss:
        if (g.schedule.open(c.window)) raise_window(g, c.window);
        return;
    case Kind::window_zoom:
        if (a.front == Window::edit) zoom_edit(g);
        return;
    case Kind::window_resize:
        if (a.front != Window::edit) return;
        v.edit_zoomed = false;
        [[fallthrough]];
    case Kind::window_move:
        if (!windows.empty()) layout_changed(g);
        return;
    case Kind::window_focus_step: // win_step_object_focus changes only the pointer.
    case Kind::cancel_popup: // Proximity menu cancellation preserves the current selection.
    case Kind::dialog_continue: return;
    // stop: invalid
    default: throw Fault("view command: unsupported operation");
    }
}

}  // namespace simant
