#include "simant/yard_commands.hpp"

#include <algorithm>

#include "simant/view_commands.hpp"

namespace simant {
namespace {

// recon: YardArea (src/ui/yard_window.c)
bool on_board(i16 x, i16 y) {
    return x >= 0 && x < 12 && y >= 0 && y < 16;
}

// recon: EditMessage (src/ui/ribbon_messages.c)
void prompt(Game& g, i16 index, i32 duration, YardViewInput& view) {
    timed_message(g, message_token(g.view.prompts, index), duration, 1, view.action.edit,
                  Anchor{Anchor::Kind::yard, 0, g.yard.patch[0], g.yard.patch[1]});
}

// recon: ProcYardEvent (src/ui/yard_window.c)
void mating_flight(Game& g, YardViewInput& view) {
    if (g.type != game_type::full) {
        effect(g, "myBeginSound", {1, 0, 0x7e});
        return prompt(g, 15, 180, view);
    }
    i16 n = g.black.castes[3] + g.black.castes[4];
    if (g.player.type == 0x40 || g.player.type == 0x20) --n;
    if (n <= 0) {
        effect(g, "myBeginSound", {1, 0, 0x7e});
        return prompt(g, 5, 180, view);
    }
    g.black.fly_away = 200;
    prompt(g, 6, 180, view);
}

}  // namespace

// recon: PlaceQueenInYard (src/ui/view_commands.c)
void place_queen_in_yard(Game& g, i16 x, i16 y, YardViewInput& view,
                         std::span<const Point> repeated) {
    if (g.black.stored_queens < 1) {
        effect(g, "myBeginSound", {1, 0, 0x7e});
        return prompt(g, g.type != game_type::full ? i16{16} : i16{7}, 180, view);
    }
    if (g.controls.lay_down_queen == 1) g.controls.lay_down_queen = 0;
    const auto& patch = g.yard.patch;
    auto bound = [](i16 i, i16 limit) { return std::clamp(i, i16{0}, limit); };
    const i16 left = bound(patch[0] - 3, 11), right = bound(patch[0] + 3, 11);
    const i16 top = bound(patch[1] - 3, 15), bottom = bound(patch[1] + 3, 15);
    for (;;) {
        prompt(g, 8, -2, view);
        // effect: rule input-and-controls
        if (view.action.front != Window::yard) return edit_message(g, 0, -2, 1, 0, 0);
        if (left <= x && x <= right && top <= y && y <= bottom) {
            g.view.yard[0] = x;
            g.view.yard[1] = y;
            effect(g, "myBeginSong", {0x2afb, 0x7e});
            --g.black.stored_queens;
            ++g.yard.black[x][y];
            ++g.black.colonies_started;
            g.yard.colony_update = 1;
            draw_transfer_map(g, view);
            prompt(g, 9, 120, view);
            if (g.black.stored_queens <= 0) return;
            redraw_yard(g, view);
        } else {
            prompt(g, 10, 120, view);
            effect(g, "myBeginSound", {1, 0, 0x7e});
            if (!repeated.empty()) {
                // effect: artifact input-and-controls
                effect(g, "myDelay", {30});
                if (view.action.edit.clock) view.action.edit.clock->delay(30, &g);
            }
        }
        if (repeated.empty()) return;
        x = repeated.front()[0];
        y = repeated.front()[1];
        repeated = repeated.subspan(1);
    }
}

// recon: SpecialXfer (src/ui/yellow_commands.c)
// recon: MapToYard (src/ui/view_dialog_helpers.c)
// recon: SetYardMode (src/ui/view_commands.c)
void begin_relocation(Game& g, YardViewInput& view) {
    const auto& patch = g.yard.patch;
    g.yard.black[patch[0]][patch[1]] = 0;
    if (view.action.front != Window::yard) {
        if (!view.yard_open) map_to_yard(g, view);
        else {
            // stop: invalid
            if (view.window_draws.empty()) throw Fault("SpecialXfer: missing Yard window draw");
            redraw_yard(g, view, view.window_draws.front());
            view.window_draws = view.window_draws.subspan(1);
        }
        auto& windows = g.schedule.windows;
        if (!view.map_open) std::erase(windows, Window::map);
        std::erase(windows, Window::yard);
        windows.insert(windows.begin(), Window::yard);
        view.action.front = Window::yard;
        view.action.map_open = view.map_open;
    }
    g.view.yard_mode = 2;
    redraw_yard(g, view);
    g.yard.colony_update = 1;
    select_yard_plane(g, view);
    prompt(g, 20, -2, view);
    g.schedule.relocating = true;
}

// recon: SpecialXfer (src/ui/yellow_commands.c)
// YellowDeath enters the modal prompt. There is no cancel event in its loop.
void special_transfer(Game& g) {
    auto& s = g.schedule;
    // stop: invalid
    if (s.windows.empty()) throw Fault("SpecialXfer: missing window state");
    ActionInput action{u8{0}, {s.open(Window::edit), {}, &s.clock}, s.windows.front()};
    action.map_open = s.open(Window::map);
    special_transfer(g, action);
}

// recon: SpecialXfer (src/ui/yellow_commands.c)
// At a pass boundary the next command can answer the prompt. Inside DoAntSim
// the caller supplies the same selections up front, before simulation resumes.
void special_transfer(Game& g, ActionInput& action) {
    auto& s = g.schedule;
    const i16 draws[] = {3, 3};
    YardViewInput view{s.open(Window::yard), action.map_open, false, action, draws};
    begin_relocation(g, view);
    for (const Point& patch : s.relocation_choices) {
        select_relocation(g, patch[0], patch[1], view);
        if (!s.relocating) break;
    }
    s.relocation_choices.clear();
    while (s.relocating && g.input) {
        const auto choice = g.input->relocate(g, pending_request(g).value());
        if (choice.kind != Command::Kind::yard_relocate_after_death)
            // stop: invalid
            throw Fault("SpecialXfer: expected a relocation command");
        select_relocation(g, choice.value, choice.y, view);
    }
    if (s.relocating && s.deadline)
        // stop: invalid
        throw Fault("SpecialXfer: missing populated patch selection during simulation step");
}

// recon: SpecialXfer (src/ui/yellow_commands.c)
void select_relocation(Game& g, i16 x, i16 y, YardViewInput& view) {
    if (!g.schedule.relocating) return;
    if (!on_board(x, y) || !g.yard.black[x][y]) {
        effect(g, "myBeginSound", {1, 0, 0x7e});
        return prompt(g, on_board(x, y) ? i16{19} : i16{10}, 120, view);
    }
    effect(g, "myBeginSong", {0x2afb, 0x7e});
    g.view.yard[0] = x;
    g.view.yard[1] = y;
    xfer_patch(g, view);
    edit_message(g, 0, -2, 1, 0, 0);
    g.schedule.relocating = false;
}

// recon: ProcYardEvent (src/ui/yard_window.c)
// recon: YardArea (src/ui/yard_window.c)
void yard_command(Game& g, const Command& c, ActionInput& input) {
    using Kind = Command::Kind;
    // effect: rule input-and-controls
    if (input.front != Window::yard) return;
    YardViewInput view{true, input.map_open, false, input};
    const i16 x = c.value, y = c.y;
    switch (c.kind) {
    case Kind::yard_select_patch:
    case Kind::yard_transfer_patch:
        if (!on_board(x, y)) return;
        effect(g, "EraseYardCursor");
        g.view.yard[0] = x;
        g.view.yard[1] = y;
        if (c.kind == Kind::yard_transfer_patch) xfer_patch(g, view);
        effect(g, "DrawYardCursor");
        break;
    case Kind::yard_relocate_after_death: select_relocation(g, x, y, view); break;
    case Kind::yard_mating_flight: mating_flight(g, view); break;
    case Kind::yard_queen_placement_mode:
        // stop: invalid
        if (c.value != 0 && c.value != 1) throw Fault("ProcYardEvent: invalid queen mode");
        g.controls.lay_down_queen = c.value;
        break;
    case Kind::yard_place_queen:
        effect(g, "win_MakeObjSelected", {0x190e});
        effect(g, "win_MakeObjSelected", {0x1910});
        place_queen_in_yard(g, x, y, view, c.held_tiles);
        redraw_yard(g, view);
        effect(g, "win_MakeObjUnselected", {0x1910});
        break;
    // stop: invalid
    default: throw Fault("ProcYardEvent: unknown command");
    }
}

}  // namespace simant
