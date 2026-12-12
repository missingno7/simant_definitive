#include "simant/world_generation.hpp"
#include "simant/presentation.hpp"
#include "simant/life_tiles.hpp"
#include "simant/food_water_counts.hpp"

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

// recon: SetMapPlane (src/ui/view_commands.c)
// recon: SetMapPlaneLocation (src/ui/view_commands.c)
// recon: SetMapModeAnt (src/ui/view_commands.c)
// recon: SetEditMode (src/ui/view_commands.c)
// Only surface and black nest are reachable from NewGame and GenerateTutorial.
void set_start_plane(Game& g) {
    auto& view = g.view;
    effect(g, "InvalEuMap", {0, 0, view.edit_columns, view.edit_rows});
    view.plane = g.player.plane;
    view.scroll_max_x = (view.plane == 1 ? i16{128} : i16{64}) - view.edit_columns;
    view.edit_mode = g.tables.edit_modes[view.plane];
    const Point& p = view.plane == 1 ? view.surface : view.black;
    auto center = [&] {
        if (g.effects) effect(g, "CenterEdit", {p[0], p[1]});
        else center_edit(view, p[0], p[1]);
    };
    auto select_mode = [&] {
        view.mode = view.plane;
        effect(g, "SetMapTitle");
        effect(g, "win_MakeGroupUnselected", {0x100, 2});
    };
    effect(g, "InvalEuMap", {0, 0, view.edit_columns, view.edit_rows});
    center();
    effect(g, "UpdateEdit");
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
    effect(g, "UpdateEdit");
}

}  // namespace

// recon: GotoMyAnt (src/ui/view_commands.c)
// recon: GotoMapPoint (src/ui/view_commands.c)
// Only the non-yard player planes. Reuse CenterEdit's exact fractional scroll.
void goto_my_ant(Game& g, EditInput& input) {
    if (g.effects) return effect(g, "GotoMyAnt");
    g.lesson_temp = 1;
    if (g.type == game_type::experimental) return; // myBeginSound(SND_REJECT)
    const auto& p = g.player;
    auto& v = g.view;
    if (p.plane < 1 || p.plane > 3) throw Fault("GotoMyAnt: unsupported player plane");
    const bool same = v.plane == p.plane;
    if (!same) {
        // InvalEuMap for the old view.
        v.plane = p.plane;
        v.scroll_max_x = (p.plane == 1 ? i16{128} : i16{64}) - v.edit_columns;
    }
    const bool scrolls = p.x - v.columns / 2 != v.origin[0] || p.y - v.rows / 2 != v.origin[1];
    center_edit(v, p.x, p.y);
    if (scrolls) edit_update_draw(g, input);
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
    set_start_plane(g);
    for (i16 i = 0; i < 30; ++i) {
        const i16 x = g.tables.tutorial_x[i], y = g.tables.tutorial_y[i];
        g.yard.black[x][y] = g.tables.tutorial_black[i] << 5;
        g.yard.red[x][y] = g.tables.tutorial_red[i] << 5;
    }
}

// recon: NewGame (src/startup/game_session.c)
// Fresh scenario choice only. Window operations and pixels are external.
void new_game(Game& g, i16 type) {
    if (type < game_type::tutorial || type > game_type::experimental)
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
    set_start_plane(g);
    if (g.type == game_type::tutorial) {
        g.lesson = 1;
        g.lesson_given = 0;
    }
    set_start_plane(g);  // SetDefaultWindows
    set_start_plane(g);
    center_edit(g.view, g.player.x, g.player.y);
    g.dirty = 0;
}

}  // namespace simant
