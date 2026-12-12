#include "simant/game_commands.hpp"

#include <algorithm>

#include "session_view.hpp"
#include "simant/random.hpp"

namespace simant {

// recon: win_redraw_exposed_windows (src/window/drawing.c)
void redraw_windows(Game& g) {
    const auto& order = g.schedule.windows;
    for (auto it = order.rbegin(); it != order.rend(); ++it) window_draw(g, *it);
}

namespace {

// recon: main (src/startup/main.c)
// recon: initStuff (src/resources/game_strings.c)
void intro(Game& g, const SessionSeeds& seeds) {
    auto& s = g.schedule;
    // stop: invalid
    if (!seeds.simulation) throw Fault("logical-v2: zero first-step S seed");
    s.first_sim = seeds.simulation;
    s.first_runtime = seeds.runtime;
    s.first_step = true;
    seed_sim(g, seeds.startup_ticks[0]);
    seed_runtime(g, seeds.startup_ticks[1], seeds.startup_ticks[2]);
    i32 logo = s.clock.tick;
    do {
        s.clock.advance();
    } while (!s.clock.waited_enough(logo, 72));
    show_intro(g);
}

}  // namespace

// recon: main (src/startup/main.c)
// recon: ShowIntro (src/ui/intro_credits.c)
void show_intro(Game& g) {
    auto& clock = g.schedule.clock;
    effect(g, "snd_init_driver_once");
    effect(g, "myBeginSong", {10001, 0x7e});
    clock.wait_dialog(40, &g);
    // ShowIntro polls win_Events even on dismissal. The registration
    // PictureDialog checks DialogAbortOrCont before polling instead.
    effect(g, "snd_service_pending");
    clock.wait_dialog(15, &g);
}

// recon: PictureDialog (src/ui/scenario_dialogs.c)
// recon: DialogWaitInit (src/ui/view_dialog_helpers.c)
// The dismissal sample counts charged polls. With no input the timer expires.
void run_picture_window(Game& g, u16 elapsed, i16 bitmap, i16 strings) {
    auto& clock = g.schedule.clock;
    raise_window(g, Window::other);
    clock.dialog_stamp = clock.tick;
    clock.dialog_delay = 15 * 18;
    u16 completed = 0;
    bool timed_out = false;
    auto advance = [&](u16 target) {
        while (completed < target && !timed_out) {
            ++completed;
            clock.advance();
            timed_out = clock.waited_enough(clock.dialog_stamp, clock.dialog_delay);
            if (!timed_out) effect(g, "snd_service_pending");
        }
    };
    if (g.input) elapsed = g.input->animation(
        notice_request(g, bitmap, strings, -1, clock.dialog_delay), advance);
    // PictureDialog checks DialogAbortOrCont before the first event.
    advance(std::max(elapsed, u16{1}));
    close_window(g, Window::other);
}

// recon: EndGameDialog (src/ui/scenario_dialogs.c)
void open_end_dialog(Game& g) {
    if (g.controls.music) effect(g, "myBeginSong", {g.black_won ? 0x2718 : 0x271a, 0x7e});
    raise_window(g, Window::end_game);
    auto& clock = g.schedule.clock;
    clock.dialog_stamp = clock.tick;
    clock.dialog_delay = 100 * 18;
}

// recon: EndGameDialog (src/ui/scenario_dialogs.c)
// logical-v2 spends S(2) at the first (mode-zero) poll, even on dismissal.
// Hold that choice for presentation until the driver reports completion.
void continue_end_dialog(Game& g, u16 elapsed) {
    auto& s = g.schedule;
    auto& clock = s.clock;
    i16 theme = 0;
    bool played = false;
    auto poll = [&] {
        effect(g, "mySongIsDone");
        // effect: artifact modal-rng
        if (!theme) theme = g.sim.rand2() + 0x2713;
        if (!played && (!g.controls.music || g.audio.playback.done())) {
            effect(g, "myBeginSong", {theme, 0x7e});
            played = true;
        }
    };
    bool timed_out = false;
    u16 completed = 0;
    auto advance = [&](u16 target) {
        while (completed < target && !timed_out) {
            ++completed;
            clock.advance();
            effect(g, "snd_service_pending");
            timed_out = clock.waited_enough(clock.dialog_stamp, clock.dialog_delay);
            if (!timed_out) poll();
        }
    };
    if (g.input) elapsed = g.input->end_dialog(pending_request(g).value(), elapsed, advance);
    advance(elapsed);
    // An immediate dismissal or timeout exposes windows before the final
    // poll. Those draws can consume S before the first theme selection.
    close_window(g, Window::end_game);
    if (!elapsed || timed_out) poll();
    // effect: rule outcome-commands
    s.end_chooser = true;
}

// recon: win_toggle_zoom (src/window/move_resize.c)
// Swap between the two reference extents after win_constrain_drag_rect.
void zoom_edit(Game& g) {
    auto& v = g.view;
    auto& rect = v.alternate_edit_rect;
    if (rect[2] <= rect[0] || rect[3] <= rect[1])
        // stop: invalid
        throw Fault("win_toggle_zoom: missing alternate Edit extent");
    // effect: rule view-commands
    std::swap(v.edit_rect, rect);
    v.edit_zoomed = !v.edit_zoomed;
    window_changed(g);
    redraw_windows(g);
}

// recon: YardToMap (src/ui/view_dialog_helpers.c)
void return_patch(Game& g, EditInput& edit) {
    auto& s = g.schedule;
    if (s.open(Window::map)) return;
    if (s.open(Window::yard)) {
        set_view_plane(g, 1, edit);
        // effect: rule view-commands
        std::erase(s.windows, Window::yard);
        window_changed(g);
    } else if (g.view.mode == 0) {
        // recon: win_DrawMapWindow (src/ui/map_window.c)
        // Reopening a closed Yard first opens Map. Its draw hook immediately
        // redirects to Yard, including both synchronous win_Swap draws.
        window_changed(g);
        s.windows.insert(s.windows.begin(), Window::map);
        auto action = inputs(g);
        window_changed(g);
        s.windows.front() = Window::yard;
        const i16 draws[] = {3};
        YardViewInput view{false, true, false, action, draws};
        select_yard_plane(g, view);
        window_changed(g);
        return redraw_yard(g, view, 3);
    }
    raise_window(g, Window::map);
}

// recon: ProcMenu (src/ui/game_menu.c)
// recon: DoScenario (src/ui/scenario_dialogs.c)
// recon: NewGame (src/startup/game_session.c)
// recon: SetDefaultWindows (src/startup/game_session.c)
// recon: main (src/startup/main.c)
void choose_game(Game& g, const Command& c) {
    auto& s = g.schedule;
    const bool after_end = s.end_chooser;
    // stop: invalid
    if ((s.deadline && !after_end) || s.cancelled) throw Fault("NewGame: outside pass head");
    const bool fresh = !s.started;
    const bool cancel = c.kind == Command::Kind::cancel_new_game;
    const bool loading = c.kind == Command::Kind::load;
    // stop: invalid
    if (!loading && !cancel && (c.value < 0 || c.value > 3)) throw Fault("NewGame: unsupported scenario");
    if (fresh) {
        // stop: invalid
        if (!c.startup) throw Fault("NewGame: missing startup seeds");
        intro(g, *c.startup);
    } else {
        // stop: invalid
        if (c.startup) throw Fault("NewGame: cannot reseed a running session");
        if (!after_end) effect(g, "myBeginSong", {0x2711, 0x7e});
    }
    s.end_chooser = false;
    g.dirty = 0;
    window_changed(g); // chooser opens
    window_changed(g); // chooser closes
    redraw_windows(g);
    // effect: rule outcome-commands
    if (cancel) {
        s.cancelled = fresh || after_end; // MenuQuit sees a clean game
        if (fresh) s.first_step = false;
        return;
    }
    if (loading) {
        // stop: invalid
        if (!c.buffer) throw Fault("LoadGame: missing chooser input");
        if (c.file_select) select_file(g, true);
        load(g, *c.buffer);
    } else {
        // effect: rule outcome-commands
        prepare_new_game(g, c.value);
    }
    s.started = true;
    if (!loading && !fresh && g.type == game_type::tutorial) raise_window(g, Window::edit);
    raise_window(g, Window::caste);
    raise_window(g, Window::behavior);
    auto a = inputs(g);
    set_view_plane(g, g.view.plane, a.edit);
    return_patch(g, a.edit);
    raise_window(g, Window::edit);
    a = inputs(g);
    set_view_plane(g, g.player.plane, a.edit);
    if (!loading && g.type == game_type::tutorial && !g.view.edit_zoomed) zoom_edit(g);
    center_view(g, g.player.x, g.player.y, a.edit);
    edit_update_draw(g, a.edit);
    g.dirty = after_end && s.deadline ? i16{1} : i16{0}; // DoAntSim's final write
    if (fresh) {
        s.phase = g.view.map_phase = 0;
        g.clocks.speed = 1;
        s.clock.charged = 0;
    }
}

}  // namespace simant
