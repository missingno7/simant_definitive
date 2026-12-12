#include "simant/world_generation.hpp"
#include "simant/presentation.hpp"
#include "simant/life_tiles.hpp"
#include "simant/food_water_counts.hpp"
#include "session_view.hpp"
#include "simant/view_commands2.hpp"

namespace simant {
namespace {

// recon: BoundEditPosition (src/ui/edit_view.c)
void bound_edit_position(View& view) {
    const i16 limit = view.plane <= 1 ? i16{128} : i16{64};
    auto& p = view.origin;
    if (p[0] < 0)
        p[0] = 0;
    else if (p[0] + view.columns > limit)
        p[0] = limit - view.columns;
    if (p[1] < 0)
        p[1] = 0;
    else if (p[1] + view.rows > 64)
        p[1] = 64 - view.rows;
}

// recon: edit_scroll_and_redraw (src/ui/edit_view.c)
// The logical origin affects visibility tests. Keep the fractional error:
// the shorter axis can fall one tile short on a single call.
void scroll(View& view, i16 dx, i16 dy) {
    if (!dx && !dy) return;
    i16 x_step = 1, y_step = 1;
    if (dx < 0) {
        dx = -dx;
        x_step = -1;
    }
    if (dy < 0) {
        dy = -dy;
        y_step = -1;
    }
    u32 error = 0;
    if (dy >= dx) {
        const u32 fraction = (u32(dx) << 16) / dy;
        for (i16 i = 0; i < dy; ++i) {
            view.origin[1] += y_step;
            error += fraction;
            if ((error >> 16) & 1) {
                view.origin[0] += x_step;
                error ^= 0x10000;
            }
        }
    } else {
        const u32 fraction = (u32(dy) << 16) / dx;
        for (i16 i = 0; i < dx; ++i) {
            view.origin[0] += x_step;
            error += fraction;
            if ((error >> 16) & 1) {
                view.origin[1] += y_step;
                error ^= 0x10000;
            }
        }
    }
    bound_edit_position(view);
}

// recon: CenterEdit (src/ui/edit_view.c)
void center_edit(View& view, i16 x, i16 y) {
    scroll(view, x - view.columns / 2 - view.origin[0], y - view.rows / 2 - view.origin[1]);
    bound_edit_position(view);
}

}  // namespace

// recon: edit_scroll_and_redraw (src/ui/edit_view.c)
i16 scroll_view(Game& g, i16 dx, i16 dy, EditInput& input) {
    if (!dx && !dy) return 0;
    scroll(g.view, dx, dy);
    if (input.open) edit_update_draw(g, input);
    return 1;
}

// recon: CenterEdit (src/ui/edit_view.c)
void center_view(Game& g, i16 x, i16 y, EditInput& input) {
    auto& v = g.view;
    // effect: rule view-commands
    const bool scrolls = x - v.columns / 2 != v.origin[0] || y - v.rows / 2 != v.origin[1];
    center_edit(v, x, y);
    if (scrolls && input.open) edit_update_draw(g, input);
}

// recon: SetMapPlane (src/ui/view_commands.c)
// recon: SetMapPlaneLocation (src/ui/view_commands.c)
// recon: SetMapModeAnt (src/ui/view_commands.c)
// recon: SetEditMode (src/ui/view_commands.c)
// Yard has its own synchronous swap and redraw path (select_yard_plane).
// With an effect sink the window services are reported at the original's call boundary;
// otherwise the Edit redraws run through the logical input.
void set_view_plane(Game& g, i16 plane, EditInput& input) {
    // stop: invalid
    if (plane < 1 || plane > 3) throw Fault("SetMapPlane: expected surface or nest");
    // effect: rule view-commands
    auto& view = g.view;
    effect(g, "InvalEuMap", {0, 0, view.edit_columns, view.edit_rows});
    view.plane = plane;
    view.scroll_max_x = (view.plane == 1 ? i16{128} : i16{64}) - view.edit_columns;
    view.edit_mode = g.tables.edit_modes[view.plane];
    const Point p = plane == 1 ? view.surface : plane == 2 ? view.black : view.red;
    auto center = [&] {
        // sink: native
        if (g.effects) effect(g, "CenterEdit", {p[0], p[1]});
        else center_view(g, p[0], p[1], input);
    };
    auto update = [&] {
        // sink: native
        if (g.effects) effect(g, "UpdateEdit");
        else if (input.open) edit_update_draw(g, input);
    };
    auto select_mode = [&] {
        view.mode = view.plane;
        effect(g, "SetMapTitle");
        effect(g, "win_MakeGroupUnselected", {0x100, 2});
    };
    effect(g, "InvalEuMap", {0, 0, view.edit_columns, view.edit_rows});
    center();
    update();
    effect(g, "edit_post_update_noop");
    select_mode();
    effect(g, "clip_SetWin", {0});
    effect(g, "win_MakeObjSelected", {view.plane + 7});
    effect(g, "clip_Off");
    effect(g, "clip_SetWin", {0x100});
    effect(g, "win_MakeObjSelected", {view.plane + 0x105});
    effect(g, "win_MakeGroupUnselected", {0x100, 2});
    effect(g, "clip_Off");
    center();
    select_mode();
    update();
}

// recon: GotoMyAnt (src/ui/view_commands.c)
// recon: GotoMapPoint (src/ui/view_commands.c)
// Only the non-yard player planes. Reuse CenterEdit's exact fractional scroll.
void goto_my_ant(Game& g, EditInput& input) {
    // sink: native
    if (g.effects) return effect(g, "GotoMyAnt");
    // effect: rule tutorial-observations
    g.lesson_temp = 1;
    if (g.type == game_type::experimental) return effect(g, "myBeginSound", {1, 0, 0x7e});
    const auto& p = g.player;
    // stop: invalid
    if (p.plane < 1 || p.plane > 3) throw Fault("GotoMyAnt: unsupported player plane");
    goto_point(g, p.plane, p.x, p.y, input);
}

// recon: GotoMapPoint (src/ui/view_commands.c)
void goto_point(Game& g, i16 plane, i16 x, i16 y, EditInput& input) {
    auto& v = g.view;
    const bool same = v.plane == plane;
    if (!same) {
        // InvalEuMap for the old view.
        v.plane = plane;
        v.scroll_max_x = (plane == 1 ? i16{128} : i16{64}) - v.edit_columns;
    }
    center_view(g, x, y, input);
    if (same)
        v.map_phase = 0;
    else {
        edit_update_draw(g, input);
        v.mode = v.plane; // SetMapModeAnt for planes 1..3
        // SetMapTitle, clip_SetWin, win_MakeObjSelected, win_MakeGroupUnselected, clip_Off.
    }
}

// recon: win_EditChanged (src/ui/edit_view.c)
void edit_changed(Game& g) {
    auto& v = g.view;
    // win_GetObjRect supplies the logical Edit object, in pixels.
    if (v.edit_rect[2] <= v.edit_rect[0] || v.edit_rect[3] <= v.edit_rect[1])
        // stop: invalid
        throw Fault("win_EditChanged: missing Edit object extent");
    v.columns = (v.edit_rect[2] - v.edit_rect[0]) / v.tile_width;
    v.rows = (v.edit_rect[3] - v.edit_rect[1]) / v.tile_height + 1;
    // edit_invalidate_life_cache
    v.edit_dirty = 1;
    bound_edit_position(v);
}

// recon: GenerateTutorial (src/simulation/world_generation.c)
void generate_tutorial(Game& g, ActionInput& action) {
    g.type = game_type::quick;
    rand_yard(g);
    add_black_ants(g, 32);
    add_red_ants(g, 32);
    full_count(g, action);
    g.type = game_type::full;
    EditInput closed{false, {}};
    set_view_plane(g, g.player.plane, closed);
    for (i16 i = 0; i < 30; ++i) {
        const i16 x = g.tables.tutorial_x[i], y = g.tables.tutorial_y[i];
        g.yard.black[x][y] = g.tables.tutorial_black[i] << 5;
        g.yard.red[x][y] = g.tables.tutorial_red[i] << 5;
    }
}

// recon: NewGame (src/startup/game_session.c)
void prepare_new_game(Game& g, i16 type) {
    if (type < game_type::tutorial || type > game_type::experimental)
        // stop: invalid
        throw Fault("NewGame: unsupported scenario");

    g.dirty = 0;
    g.type = type;
    if (g.controls.tool == game_tool::life_transfer)
        end_life_transfer_mode(g);
    else if (g.controls.tool == game_tool::spider_target)
        end_target_mode(g);
    set_default_prompt(g);
    g.just_transferred = 1;
    g.black.stored_queens = 0;
    rand_yard(g);
    EditInput edit{g.schedule.open(Window::edit), {}, &g.schedule.clock};
    set_view_plane(g, g.player.plane, edit);
    if (g.type == game_type::tutorial) {
        g.lesson = 1;
        g.lesson_given = 0;
    }
}

// recon: NewGame (src/startup/game_session.c)
// Standalone function comparison with window operations external.
void new_game(Game& g, i16 type) {
    prepare_new_game(g, type);
    EditInput closed{false, {}};
    set_view_plane(g, g.view.plane, closed);  // SetDefaultWindows
    set_view_plane(g, g.player.plane, closed);
    center_edit(g.view, g.player.x, g.player.y);
    g.dirty = 0;
}

}  // namespace simant
