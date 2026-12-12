#include "session_internal.hpp"
#include "simant/session.hpp"

#include <algorithm>

#include "session_view.hpp"
#include "simant/content.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/experiment_commands.hpp"
#include "simant/game_commands.hpp"
#include "simant/control_commands.hpp"
#include "simant/cheat_commands.hpp"
#include "simant/view_commands2.hpp"
#include "simant/life_tiles.hpp"
#include "simant/player_commands.hpp"
#include "simant/random.hpp"
#include "simant/surface_ants.hpp"
#include "simant/yard_commands.hpp"

namespace simant {

LogicalView logical_view(const Game& g) {
    const auto& v = g.view;
    const auto& o = g.controls;
    return {v.plane, v.mode, v.yard_mode, v.scent_layer, v.origin, v.columns, v.rows,
            v.edit_zoomed, g.schedule.windows, o.autotrack != 0, o.music != 0, o.effects != 0,
            o.picture_dialogs != 0, o.messages != 0, o.silly != 0, !v.hide_map_actors};
}

// recon: initStuff (src/resources/game_strings.c)
// recon: win_toggle_zoom, win_constrain_drag_rect (src/window/move_resize.c)
// The logical-v2 extents are fixed. Replay checks these against the pinned
// VGA objects. Keep the extra scanline used by win_EditChanged.
void prepare_session(Game& g, std::shared_ptr<const Content> content, const Array<i16, 64>& sine) {
    auto& view = g.view;
    view.display_mode = 8;
    view.edit_rect[0] = 64;
    view.edit_rect[1] = 41;
    view.edit_rect[2] = 416;
    view.edit_rect[3] = 362;
    view.alternate_edit_rect = view.edit_rect;
    view.alternate_edit_rect[2] += 13 * 16;
    view.alternate_edit_rect[3] += 6 * 16;
    view.knob_size[0] = 14;
    view.knob_size[1] = 14;
    for (std::size_t i = 0; i < sine.size(); ++i) g.sine[i] = sine[i];
    g.content = std::move(content);
    auto messages = [&](i16 id) {
        const auto count = content_lines(g, id).size();
        if (!count || count > 255)
            // stop: invalid
            throw Fault("Invalid message count for " + std::to_string(id.raw()));
        return MessageList{u32(id) << 16, i16::wrap(static_cast<int>(count))};
    };
    view.prompts = messages(1010);
    view.advice = messages(1020);
    auto& b = view.balloons;
    b.spider.messages = messages(1210);
    b.black.messages = messages(1220);
    b.red.messages = messages(1230);
    b.eggs.messages = messages(1240);
    b.queens.messages = messages(1250);
    b.resting.messages = messages(1260);
}

// recon: timer_input_interrupt (src/platform/input_timer.asm)
// oracle/logical_observer.inc::advance substitutes an ideal tick at each charged poll.
void LogicalClock::advance() {
    // stop: invalid
    if (++charged > 16384) throw Fault("logical-v2: per-pass wait budget exceeded");
    ++tick;
    bios = (u32{0xc0058} + tick) % 0x1800b0;
    if (!bios) midnight = true;
    if (countdown > 5) countdown -= 5;
    else countdown = 0;
}

// recon: WaitedEnough (src/window/alerts.c)
bool LogicalClock::waited_enough(i32& stamp, i16 interval) const {
    const i32 now = tick;
    if (now < stamp || stamp + interval <= now) {
        stamp = now;
        return true;
    }
    return false;
}

// recon: DialogWaitInit (src/ui/view_dialog_helpers.c)
// recon: DialogAbortOrCont (src/ui/view_dialog_helpers.c)
void LogicalClock::wait_dialog(i16 seconds, Game* g) {
    dialog_stamp = tick;
    dialog_delay = seconds * 18;
    for (;;) {
        advance(); // includes the terminal poll
        if (waited_enough(dialog_stamp, dialog_delay)) break;
        if (g) effect(*g, "snd_service_pending");
    }
}

// recon: myDelay (src/ui/view_dialog_helpers.c)
void LogicalClock::delay(u16 ticks, Game* g) {
    i32 stamp = tick;
    const i16 interval = ticks / 3;
    if (!interval) return;
    do {
        advance();
        if (waited_enough(stamp, interval)) break;
        if (g) effect(*g, "snd_service_pending");
    } while (!waited_enough(dialog_stamp, dialog_delay));
}

// recon: win_IsWinOpen (src/window/object_attributes.c)
bool Schedule::open(Window window) const {
    return std::find(windows.begin(), windows.end(), window) != windows.end();
}

namespace {

bool scenario_choice(Command::Kind kind) {
    return kind == Command::Kind::new_game || kind == Command::Kind::cancel_new_game;
}

}  // namespace

// recon: main (src/startup/main.c)
// Each caller shares the current clock. No keyboard modifiers or physical input.
ActionInput inputs(Game& g) {
    auto& s = g.schedule;
    ActionInput a{u8{0}, {s.open(Window::edit), {}, &s.clock}};
    if (!s.windows.empty()) a.front = s.windows.front();
    a.map_open = s.open(Window::map);
    a.edit_clip = a.edit.open;
    return a;
}

// recon: app_window_state_changed (src/startup/application_windows.c)
void window_changed(Game& g) {
    edit_changed(g);
    if (g.schedule.open(Window::map)) g.view.map_pending = 1;
}

// recon: win_DrawWindow (src/window/drawing.c)
void window_draw(Game& g, Window window) {
    auto action = inputs(g);
    window_draw(g, window, action, 3);
}

// recon: win_DrawWindow (src/window/drawing.c)
void window_draw(Game& g, Window window, ActionInput& action, i16 flags) {
    if (!flags) return;
    // stop: invalid
    if (flags != 2 && flags != 3) throw Fault("win_DrawWindow: invalid exposure flags");
    YardViewInput view{g.schedule.open(Window::yard), action.map_open, action.eating.narrow_display, action};
    if (window == Window::edit) {
        edit_changed(g);
        // effect: artifact view-commands
        edit_update_draw(g, action.edit);
        edit_changed(g);
    } else if (window == Window::map) {
        // recon: win_DrawMapWindow (src/ui/map_window.c)
        // A load can restore Yard mode before FullCount closes a picture
        // over Map. SetYardMode and MapToYard both swap and draw the raised
        // Yard. Preserve the live z-order walk in win_redraw_exposed_windows.
        auto& order = g.schedule.windows;
        auto map = std::find(order.begin(), order.end(), Window::map);
        if (!g.view.mode && map != order.end() && !view.yard_open) {
            *map = Window::yard;
            std::rotate(order.begin(), map, map + 1);
            window_changed(g);
            const i16 draws[] = {3, 3};
            view.window_draws = draws;
            return map_to_yard(g, view);
        }
        g.view.map_pending = 1;
        draw_transfer_map(g, view);
    } else if (window == Window::yard) {
        redraw_yard(g, view, flags);
    }
    // History and both controls only draw pixels.
}

// recon: win_Open (src/window/lifecycle.c)
// recon: win_ToTop (src/window/lifecycle.c)
void raise_window(Game& g, Window window) {
    auto& order = g.schedule.windows;
    if (!order.empty() && order.front() == window) return;
    window_changed(g);
    std::erase(order, window);
    order.insert(order.begin(), window);
    window_draw(g, window);
}

// recon: win_Close (src/window/lifecycle.c)
// recon: win_redraw_exposed_windows (src/window/drawing.c)
void close_window(Game& g, Window window) {
    auto& order = g.schedule.windows;
    // stop: invalid
    if (!std::erase(order, window)) throw Fault("win_Close: window is not open");
    window_changed(g);
    // The content hook still runs for a completely clipped window.
    // effect: artifact view-commands
    for (auto it = order.rbegin(); it != order.rend(); ++it) window_draw(g, *it);
}

namespace {

// recon: ProcMenu (src/ui/game_menu.c)
// recon: YardToMap (src/ui/view_dialog_helpers.c)
// recon: SetYardMode (src/ui/view_commands.c)
void open_window(Game& g, Window window, EditInput& edit) {
    auto& s = g.schedule;
    if (window == Window::yard) {
        // Opening Yard without a mode dispatches MENU_CMD_YARD even from House or Graph.
        auto action = inputs(g);
        view_command(g, {Command::Kind::yard_mode, 0}, action);
    } else if (window == Window::map) {
        // OBJ_YARD_PATCH dispatches YardToMap. With both windows closed,
        // mode zero needs the profile's preceding Surface command.
        if (s.open(Window::yard) || !g.view.mode) set_view_plane(g, 1, edit);
        if (std::erase(s.windows, Window::yard)) window_changed(g);
        raise_window(g, Window::map);
    } else if (window == Window::history) {
        raise_window(g, window);
    } else {
        // stop: invalid
        throw Fault("logical-v2: unsupported window");
    }
}

// recon: SetGoalsY (src/ui/yellow_commands.c)
void set_goals(Player& p, i16 plane, i16 x, i16 y) {
    constexpr i16 surface = 1;
    p.goal_plane = plane ? plane : surface;
    p.goal_x = x;
    p.goal_y = y;
    p.crazy_count = -2;
    if (plane >= 2 && y < 2) {
        if (x <= 0) p.goal_x = 1;
        else if (x >= 63) p.goal_x = 62;
    }
}

// recon: processEdit (src/ui/yellow_commands.c)
// Single or double selection on a visible tile with the normal tool.
void select_tile(Game& g, i16 x, i16 y, bool dig, ActionInput& action) {
    if (other_edit_selection(g, x, y, dig, action)) return;
    const auto& v = g.view;
    auto& p = g.player;
    // recon: MapAreaEvent (src/ui/minimap.c)
    // A forwarded Map selection is visible there even outside the Edit viewport.
    if (action.front == Window::map) {
        // stop: invalid
        if (!valid_location(v.plane, x, y)) throw Fault("MapAreaEvent: invalid tile");
    } else if (!action.edit.open || g.controls.tool != game_tool::normal || p.mode ||
        v.plane < (dig ? i16{2} : i16{1}) || !valid_location(v.plane, x, y) ||
        x < v.origin[0] || x >= v.origin[0] + v.columns ||
        y < v.origin[1] || y >= v.origin[1] + v.rows)
        // stop: invalid
        throw Fault("processEdit: invalid tile or tool context");
    if (!dig && action.front == Window::edit) {
        auto& clock = g.schedule.clock;
        // effect: artifact input-and-controls
        const i32 deadline = i32(clock.tick) + 6;
        while (i32(clock.tick) < deadline) clock.advance();
        // recon: myButton (src/ui/view_dialog_helpers.c)
        effect(g, "snd_service_pending");
    }
    p.died = 0;
    if (!dig) {
        if (is_player_at(g, p.plane, x, y) == 1) {
            if (get_life(g, p.plane, x, y) != 0xfe) {
                // effect: rule tutorial-observations
                g.lesson_temp = 1;
                if (p.plane != v.plane) set_view_plane(g, p.plane, action.edit);
                center_view(g, p.x, p.y, action.edit);
            }
            return;
        }
        p.command = 0;
    } else {
        const auto goal = tile_action(g, v.plane, x, y);
        if (goal.life >= 0) {
            p.target_index = goal.target;
            if (p.target_index < 0) return;
            p.command = goal.command;
            p.target_life = goal.life;
            p.target_plane = v.plane;
            p.target_x = x;
            p.target_y = y;
        } else p.command = goal.command;
    }
    set_goals(p, v.plane, x, y);
    p.move = 1;
}

}  // namespace

// recon: PictStrnDialog (src/ui/scenario_dialogs.c)
// Forced census, queen and yard notices have no ActionInput of their own.
void forced_picture(Game& g, i16 text) {
    // sink: native
    if (g.effects) return effect(g, "PictStrnDialog", {0, text, 1});
    if (!g.schedule.windows.empty()) run_picture_window(g, 15 * 18, 0, text);
}

// recon: DoLoadInitializations (src/ui/save_load.c)
// recon: SetDefaultWindows (src/startup/game_session.c)
// recon: YardToMap, MapToYard (src/ui/view_dialog_helpers.c)
void finish_load(Game& g) {
    auto action = inputs(g);
    full_count(g, action);
    raise_window(g, Window::caste);
    raise_window(g, Window::behavior);
    // SetEditWinTitle and SetMapTitle index STRS 1001 and 1000.
    // stop: invalid
    if (g.type < 0 || g.type > 3) throw Fault("SetEditWinTitle: CurGameType");
    auto& v = g.view;
    // stop: invalid
    if (v.plane < 0 || v.plane > 3) throw Fault("SetMapPlane: MapPlane");
    auto& s = g.schedule;
    if (v.plane == 0) {
        // stop: invalid
        if (v.yard_mode < 0 || v.yard_mode > 3) throw Fault("SetYardMode: YardMode");
        const i16 draws[] = {3};
        auto a = inputs(g);
        YardViewInput yard{s.open(Window::yard), a.map_open, false, a, draws};
        if (!yard.yard_open && yard.map_open) {
            std::erase(s.windows, Window::map);
            window_changed(g);
            s.windows.insert(s.windows.begin(), Window::yard);
        }
        select_yard_plane(g, yard);
    } else {
        set_view_plane(g, v.plane, action.edit);
        if (v.yard_mode + 9 < 0 || v.yard_mode + 9 >= 13)
            // stop: invalid
            throw Fault("SetMapTitle: YardMode");
    }
    if (!s.open(Window::map)) {
        if (s.open(Window::yard)) {
            open_window(g, Window::map, action.edit);
        } else {
            raise_window(g, Window::map);
        }
    }
    raise_window(g, Window::edit);
    auto open = inputs(g);
    center_view(g, g.player.x, g.player.y, open.edit);
    set_default_prompt(g, 1);
}

// recon: main (src/startup/main.c)
// recon: IBMInitStuff (src/startup/dos_config.c)
// recon: initStuff (src/resources/game_strings.c)
// recon: NewGame (src/startup/game_session.c)
// recon: SetDefaultWindows (src/startup/game_session.c)
void start_quick(Game& g, const SessionSeeds& seeds) {
    auto& s = g.schedule;
    if (!s.windows.empty() || s.clock.tick || g.clocks.iteration)
        // stop: invalid
        throw Fault("logical-v2: new_game requires a fresh session");
    // stop: invalid
    if (!seeds.simulation) throw Fault("logical-v2: zero first-step S seed");
    s.first_sim = seeds.simulation;
    s.first_runtime = seeds.runtime;
    s.first_step = true;
    // Game construction has already applied OverlayOutsideTiles and InitSimVars.
    seed_sim(g, seeds.startup_ticks[0]);
    seed_runtime(g, seeds.startup_ticks[1], seeds.startup_ticks[2]);
    i32 logo = s.clock.tick;
    do {
        s.clock.advance();
    } while (!s.clock.waited_enough(logo, 72));
    show_intro(g);
    window_changed(g); // DoScenario opens and closes the chooser
    prepare_new_game(g, game_type::quick);
    s.started = true;
    raise_window(g, Window::caste);
    raise_window(g, Window::behavior);
    auto closed = inputs(g);
    set_view_plane(g, g.view.plane, closed.edit);
    raise_window(g, Window::map);
    raise_window(g, Window::edit);
    auto a = inputs(g);
    set_view_plane(g, g.player.plane, a.edit);
    center_view(g, g.player.x, g.player.y, a.edit);
    edit_update_draw(g, a.edit);
    g.dirty = 0;
    s.phase = g.view.map_phase = 0;
    g.clocks.speed = 1;
    s.clock.charged = 0;
}

// recon: FileSelect, LoadGame (src/ui/save_load.c)
// recon: ui_prompt_save_discard_cancel (src/startup/game_session.c)
// The translated discard and file selections arrive at the first event.
// Each close exposes the underlying windows before the record transfer.
void select_file(Game& g, bool loading) {
    if (loading && g.dirty) {
        raise_window(g, Window::save_prompt);
        close_window(g, Window::save_prompt);
    }
    raise_window(g, Window::other);
    close_window(g, Window::other);
}

// recon: DoEvent (src/ui/game_events.c)
// recon: ProcMenu (src/ui/game_menu.c)
// recon: ProcMapEvent (src/ui/map_window.c)
// recon: SetMapModeAnt (src/ui/view_commands.c)
void apply_command(Game& g, Command c) {
    using Kind = Command::Kind;
    // stop: invalid
    if (g.schedule.cancelled) throw Fault("main: cancelled session");
    if (g.schedule.open(Window::end_game)) {
        if (c.kind == Kind::end_game_continue) continue_end_dialog(g, c.elapsed);
        return;
    }
    if (c.kind == Kind::load && (g.schedule.end_chooser || c.startup)) return choose_game(g, c);
    if (g.schedule.end_chooser && !scenario_choice(c.kind)) return;
    if (modal_window(g)) return dismiss_or_center(g, c);
    if (scenario_choice(c.kind)) return choose_game(g, c);
    // recon: LoadGame (src/ui/save_load.c), also available at startup.
    if (c.kind == Kind::load && !g.schedule.deadline) {
        // stop: invalid
        if (!c.buffer) throw Fault("session.load: missing input buffer");
        if (c.file_select) select_file(g, !c.prompt_answered);
        load(g, *c.buffer);
        return;
    }
    if (g.schedule.deadline || (g.schedule.windows.empty() && !g.schedule.started))
        // stop: invalid
        throw Fault("command outside pass head");
    auto a = inputs(g);
    if (g.schedule.relocating && c.kind != Kind::yard_relocate_after_death) return;
    if ((c.kind == Kind::walk || c.kind == Kind::dig || c.kind == Kind::interact) && c.plane && *c.plane != g.view.plane) return;
    switch (c.kind) {
    // recon: SaveGame (src/ui/save_load.c)
    case Kind::save:
        // stop: invalid
        if (!c.buffer) throw Fault("session.save: missing output buffer");
        if (c.file_select) select_file(g, false);
        *c.buffer = save(g);
        g.dirty = 0;
        if (c.file_select) {
            // recon: ui_show_alert (src/window/alerts.c)
            // The transient success alert uses its own stamp, not DialogWait.
            auto& clock = g.schedule.clock;
            i32 stamp = clock.tick;
            do {
                clock.advance();
            } while (!clock.waited_enough(stamp, 0x21c));
        }
        break;
    case Kind::cheat: return cheat_command(g, c, a);
    case Kind::dialog_choose: case Kind::dialog_save_decision: return;
    case Kind::end_game_continue: return;
    case Kind::history_toggle_series: case Kind::history_inspect:
    case Kind::info_follow_link: case Kind::info_back: case Kind::info_popup:
    case Kind::open_view: case Kind::score: case Kind::population: case Kind::about:
    case Kind::switch_primary: case Kind::yard_mode: case Kind::return_patch:
    case Kind::edit_scent: case Kind::center_tile: case Kind::scroll:
    case Kind::focus_player: case Kind::focus_spider: case Kind::focus_black_queen:
    case Kind::focus_red_queen: case Kind::minimap: case Kind::help: case Kind::map_traces_toggle:
    case Kind::window_move: case Kind::window_resize: case Kind::window_zoom: case Kind::window_close:
    case Kind::window_lower: case Kind::window_focus_step: case Kind::window_focus_or_dismiss:
    case Kind::dialog_continue: case Kind::cancel_popup: return view_command(g, c, a);
    case Kind::option_toggle: return toggle_option(g, c.value);
    case Kind::behavior_automatic:
    case Kind::behavior_preset:
    case Kind::behavior_weights:
    case Kind::behavior_display_toggle: return control_event(g, c, Window::behavior);
    case Kind::caste_automatic:
    case Kind::caste_preset:
    case Kind::caste_weights:
    case Kind::caste_display_toggle: return control_event(g, c, Window::caste);
    case Kind::speed:
        // stop: invalid
        if (c.value < 0 || c.value > 3) throw Fault("ProcMenu: invalid speed");
        g.clocks.speed = c.value;
        effect(g, "SetMenuEntries");
        break;
    case Kind::pause: pause_game(g, g.clocks.paused ^ 1); break;
    case Kind::silly: g.controls.silly = g.controls.silly ? i16{0} : i16{1}; break;
    case Kind::plane: set_view_plane(g, c.value, a.edit); break;
    case Kind::map_mode:
        if (!a.map_open) return;
        if (!a.map_open || c.value < 4 || c.value > 8)
            // stop: invalid
            throw Fault("ProcMapEvent: scent requires an open Map and mode 4..8");
        // effect: rule view-commands
        if (g.view.mode == c.value) g.view.mode = 1;
        else {
            if (g.view.plane != 1) set_view_plane(g, 1, a.edit);
            g.view.mode = c.value;
        }
        if (c.value == 4) raise_window(g, Window::map);
        break;
    case Kind::open: open_window(g, c.window, a.edit); break;
    case Kind::close:
        if (c.window != Window::map && c.window != Window::yard && c.window != Window::history)
            // stop: invalid
            throw Fault("logical-v2: unsupported window close");
        close_window(g, c.window);
        break;
    case Kind::walk:
    case Kind::dig:
    case Kind::interact: select_tile(g, c.value, c.y, c.kind != Kind::walk, a); break;
    case Kind::pick_up:
    case Kind::drop:
    case Kind::attack:
    case Kind::request_food:
        if ((!a.edit.open && a.front != Window::map) || g.type == game_type::experimental ||
            g.controls.tool != game_tool::normal ||
            g.player.mode || (c.plane && *c.plane != g.view.plane)) break;
        select_tile(g, c.value, c.y, true, a);
        g.schedule.retain_load = c.kind == Kind::drop && c.retain_load && g.player.command == 1;
        break;
    case Kind::stop: stop_player(g, a.edit); break;
    case Kind::center: center_ant(g, a.edit); break;
    case Kind::health_warning: if (a.front == Window::edit) set_health_warning(g, false, c.value, a.edit); break;
    case Kind::colony_health_warning: if (a.front == Window::edit) set_health_warning(g, true, c.value, a.edit); break;
    case Kind::exchange:
    case Kind::spider_walk:
    case Kind::spider_target:
    case Kind::recruit:
    case Kind::release:
    case Kind::alarm_toggle:
    case Kind::exchange_begin_or_cancel:
    case Kind::queen_drop_or_lift:
    case Kind::queen_become_worker:
    case Kind::spider_target_begin_or_cancel:
    case Kind::spider_hunt_toggle:
    case Kind::spider_laser_toggle: player_command(g, c, a); break;
    case Kind::yard_select_patch:
    case Kind::yard_transfer_patch:
    case Kind::yard_relocate_after_death:
    case Kind::yard_mating_flight:
    case Kind::yard_queen_placement_mode:
    case Kind::yard_place_queen: yard_command(g, c, a); break;
    case Kind::experiment_enter:
    case Kind::experiment_leave:
    case Kind::experiment_select_tool:
    case Kind::experiment_inspect:
    case Kind::experiment_wall:
    case Kind::experiment_dig:
    case Kind::experiment_add_ant:
    case Kind::experiment_add_food:
    case Kind::experiment_scent:
    case Kind::experiment_kill: experiment_command(g, c, a); break;
    // stop: invalid
    default: throw Fault("logical-v2: unsupported command");
    }
}

// recon: main (src/startup/main.c)
bool begin_pass(Game& g) {
    auto& s = g.schedule;
    // stop: invalid
    if (s.relocating) throw Fault("SpecialXfer: waiting for selection of a black colony");
    // stop: invalid
    if (s.deadline || (s.windows.empty() && !s.started)) throw Fault("main: expected pass head");
    // stop: invalid
    if (modal_window(g)) throw Fault("main: waiting for modal input");
    if (s.cancelled || s.end_chooser || s.open(Window::end_game))
        // stop: invalid
        throw Fault("main: waiting for scenario choice");
    effect(g, "snd_service_pending");
    ++g.clocks.iteration;
    // effect: artifact redraw-clock
    s.deadline = s.clock.mac();
    // effect: rule input-and-controls
    if (g.clocks.paused && !(g.player.move && g.controls.tool < 10)) return false;
    const i16 speed = g.clocks.speed;
    // stop: invalid
    if (speed < 0 || speed > 3) throw Fault("main: invalid GameSpeed");
    // game_speed_delay_table aliases the four little-endian words at GameSpeed+2.
    const auto& bytes = g.tables.speed_tail;
    *s.deadline += i16(bytes[2 * speed] | (bytes[2 * speed + 1] << 8));
    auto action = inputs(g);
    if (s.retain_load && g.player.move && g.player.command == 1) action.modifiers = u8{9};
    YardInput yard{action};
    if (s.first_step) {
        g.sim.seed(s.first_sim);
        g.runtime = RuntimeRng(s.first_runtime);
        s.first_step = false;
    }
    do_ant_sim(g, yard);
    s.relocation_choices.clear();
    if (!g.player.move || g.player.command != 1) s.retain_load = false;
    return true;
}

// recon: main (src/startup/main.c)
// recon: ui_pump_events_edge_scroll (src/ui/view_dialog_helpers.c)
bool finish_pass(Game& g) {
    auto& s = g.schedule;
    // stop: invalid
    if (!s.deadline) throw Fault("main: no pending pass");
    if (s.cancelled || s.end_chooser || s.open(Window::end_game))
        // stop: invalid
        throw Fault("main: incomplete EndGameDialog");
    // effect: artifact redraw-clock
    const bool redraw = g.clocks.speed != 3 || (s.phase & 3) == 0;
    if (redraw) {
        auto a = inputs(g);
        YardViewInput view{s.open(Window::yard), a.map_open, false, a};
        if (a.map_open) {
            if (g.view.map_phase >= 0 && a.front != Window::map && g.clocks.speed != 3) {
                if (!g.view.map_blocked) {
                    if (g.view.map_phase & 1) draw_transfer_map(g, view);
                    g.view.map_phase ^= 1;
                }
            } else {
                draw_transfer_map(g, view); // MakeDMap is empty
                g.view.map_phase = 0;
            }
        }
        if (view.yard_open) update_yard_window(g, view);
        edit_update_draw(g, a.edit);
        // No physical input or edge scrolling. Charge only recurring pumps.
        // effect: artifact redraw-clock
        do {
            s.clock.advance();
            // recon: win_translate_pending_event (src/window/events.c)
            effect(g, "snd_service_pending");
        } while (s.clock.mac() < *s.deadline);
    }
    // The final pump is free even on Ultra's skipped frames.
    effect(g, "snd_service_pending");
    // effect: artifact redraw-clock
    s.phase = (s.phase + 1) & 0x3f;
    s.deadline.reset();
    s.clock.charged = 0;
    return redraw;
}

void connect_session(Game& g, SessionInput& input, const AudioData* sound) {
    g.input = &input;
    g.audio.playback.data = sound;
}

std::vector<AudioRequest> take_audio_requests(Game& g) {
    std::vector<AudioRequest> requests;
    requests.swap(g.audio.requests);
    return requests;
}

}  // namespace simant
