#include "simant/player_commands.hpp"

#include "session_view.hpp"
#include "simant/life_tiles.hpp"
#include "simant/strategy.hpp"
#include "simant/surface_ants.hpp"

namespace simant {

// recon: CenterAnt (src/ui/view_commands.c)
void center_ant(Game& g, EditInput& edit) {
    // effect: rule tutorial-observations
    g.lesson_temp = 1;
    const auto& p = g.player;
    if (p.plane != g.view.plane) set_view_plane(g, p.plane, edit);
    center_view(g, p.x, p.y, edit);
}

// recon: YellowCommandKey (src/ui/yellow_commands.c)
i16 stop_player(Game& g, EditInput& edit) {
    const auto& p = g.player;
    auto& s = g.creatures.spider;
    if (p.mode == 0) {
        if (p.move) {
            reset_yellow_vars(g, p.plane, p.x, p.y);
            g.schedule.retain_load = false;
        }
        else center_ant(g, edit);
    } else if (p.mode == 1) {
        if (s.user_x != p.x || s.user_y != p.y) {
            s.user_x = p.x;
            s.user_y = p.y;
            s.mode = 0;
        } else center_ant(g, edit);
    }
    return 1;
}

// recon: DoHealthSetY (src/ui/editor_menus.c)
// recon: DoWarnSetB (src/ui/editor_menus.c)
void set_health_warning(Game& g, bool colony, i16 percent, EditInput& edit) {
    (colony ? g.warn_black_health : g.player.warn_health) = percent;
    // sink: native
    if (g.effects) effect(g, "UpdateEdit");
    else edit_update_draw(g, edit);
}

// recon: processSpider (src/ui/yellow_commands.c)
void process_spider(Game& g, i16 x, i16 y, i16 mode) {
    auto& s = g.creatures.spider;
    const bool targeting = g.controls.tool == game_tool::spider_target;
    if (mode >= 1 || targeting) {
        const i16 life = g.surface.life[x][y];
        if (life) {
            const i16 index = find_ant_index(g, 1, x, y, life);
            if (index >= 0) {
                s.target_life = life;
                s.target = index;
                s.mode = 2;
                if (targeting) {
                    effect(g, "myBeginSound", {15, 0, 0x7e});
                    s.command = 6;
                    end_target_mode(g);
                }
                return;
            }
        }
        if (targeting) return effect(g, "myBeginSound", {1, 0, 0x7e});
    }
    s.target = -2;
    s.target_life = -1;
    s.mode = 0;
    s.user_x = x;
    s.user_y = y;
    g.player.command = mode;
}

// recon: processEdit (src/ui/yellow_commands.c)
// Semantic single click with no later double click in the six-tick window.
void wait_for_click(ActionInput& input) {
    if (input.front != Window::edit) return;
    auto& edit = input.edit;
    const i32 deadline = next_tick(edit) + 6;
    while (next_tick(edit) < deadline) {
        if (edit.clock) edit.clock->advance();
    }
}

// recon: processEdit (src/ui/yellow_commands.c)
TileAction tile_action(const Game& g, i16 plane, i16 x, i16 y) {
    const auto& p = g.player;
    const i16 life = get_life(g, plane, x, y);
    if (life >= 0 && (life & 0x7f) >= 8 && !is_yellow_ant(life))
        return {((p.color ^ life) & 0x80) ? i16{3} : i16{4}, life, find_ant_index(g, plane, x, y, life)};
    if (plane <= 1) return {1};
    if (is_diggable(g, plane, x, y) == 1 ||
        (p.plane >= 2 && y <= 0 && is_this_grass(plane, get_map(g, plane, x, y)) == 1))
        return {2};
    if ((p.type & 8) || is_liftable(g, plane, x, y)) return {1};
    return {2};
}

// recon: processEdit (src/ui/yellow_commands.c)
// recon: SetGoalsY (src/ui/yellow_commands.c)
// Additional paths outside the local single-click and nest action in select_tile.
bool other_edit_selection(Game& g, i16 x, i16 y, bool action, ActionInput& input) {
    if ((!input.edit.open && input.front != Window::map) || g.type == game_type::experimental)
        return true;
    const i16 plane = g.view.plane;
    auto& p = g.player;
    g.schedule.retain_load = false;
    if (!p.mode && g.controls.tool == game_tool::normal && plane >= (action ? i16{2} : i16{1}))
        return false;
    if (!action) wait_for_click(input);
    p.died = 0;
    constexpr i16 surface = 1;
    if (g.controls.tool == game_tool::life_transfer) {
        exchange_lives(g, plane ? plane : surface, x, y, input);
        return true;
    }
    if (g.controls.tool == game_tool::spider_target) {
        if (plane <= 1 && p.mode == 1) process_spider(g, x, y, action ? i16{1} : i16{0});
        return true;
    }
    if (g.controls.tool != game_tool::normal) return true;
    if (!action && is_player_at(g, p.plane, x, y) == 1) {
        if (get_life(g, p.plane, x, y) != 0xfe) center_ant(g, input.edit);
        return true;
    }
    if (plane > 1) return true; // nest and non-ant mode
    if (p.mode == 1) {
        process_spider(g, x, y, action ? i16{1} : i16{0});
        return true;
    }
    TileAction goal{0};
    if (action && !p.mode) goal = tile_action(g, plane, x, y);
    else if (action) goal.command = 1;
    if (goal.life >= 0) {
        p.target_index = goal.target;
        if (p.target_index < 0) return true;
        p.command = goal.command;
        p.target_life = goal.life;
        p.target_plane = plane ? plane : surface;
        p.target_x = x;
        p.target_y = y;
    } else p.command = goal.command;
    p.goal_plane = plane ? plane : surface;
    p.goal_x = x;
    p.goal_y = y;
    p.crazy_count = -2;
    p.move = 1;
    return true;
}

// recon: AntMenu (src/ui/editor_menus.c)
// recon: YellowCommandKey (src/ui/yellow_commands.c)
// recon: processEdit (src/ui/yellow_commands.c)
void player_command(Game& g, const Command& c, ActionInput& input) {
    using Kind = Command::Kind;
    const auto& p = g.player;
    if (c.kind == Kind::exchange || c.kind == Kind::spider_walk || c.kind == Kind::spider_target) {
        if ((!input.edit.open && input.front != Window::map) || g.type == game_type::experimental ||
            (c.plane && *c.plane != g.view.plane)) return;
        if (c.kind == Kind::exchange) {
            if (g.controls.tool != game_tool::life_transfer) return;
            input.modifiers = c.allow_special_exchange ? u8{9} : u8{0};
        } else if (p.mode != 1 || g.view.plane > 1 ||
                   (g.controls.tool != game_tool::normal &&
                    g.controls.tool != game_tool::spider_target)) return;
        other_edit_selection(g, c.value, c.y, c.kind == Kind::spider_target &&
                             g.controls.tool == game_tool::normal, input);
        return;
    }
    const bool queen = p.mode == 0 && p.type == 0x40 && !p.nest_started;
    if ((c.kind == Kind::queen_drop_or_lift || c.kind == Kind::queen_become_worker) && !queen)
        return;
    if ((c.kind == Kind::spider_target_begin_or_cancel || c.kind == Kind::spider_hunt_toggle ||
         c.kind == Kind::spider_laser_toggle) && p.mode != 1) return;
    if (c.kind == Kind::recruit && c.value != 1000 && (p.mode || queen)) return;
    yellow_command(g, c, input);
}

// recon: YellowCommand (src/ui/yellow_commands.c)
void yellow_command(Game& g, const Command& c, ActionInput& input) {
    using Kind = Command::Kind;
    const auto& p = g.player;
    auto& s = g.creatures.spider;
    if (p.mode > 1) return;
    switch (c.kind) {
    case Kind::recruit:
        if (c.value != 5 && c.value != 10 && c.value != 1000)
            // stop: invalid
            throw Fault("YellowCommand: recruit count must be 5, 10 or 1000");
        effect(g, "myBeginSong", {c.value == 5 ? 0x2b05 : c.value == 10 ? 0x2b06 : 0x2b07, 0x7e});
        recruit(g, c.value);
        break;
    case Kind::release:
        effect(g, "myBeginSong", {c.value ? 0x2b09 : 0x2b08, 0x7e});
        unrecruit(g, c.value);
        break;
    case Kind::exchange_begin_or_cancel: start_life_transfer(g); break;
    case Kind::alarm_toggle: set_alarm_drop_state(g, p.drop_alarm ? i16{0} : i16{1}, 0); break;
    case Kind::queen_drop_or_lift:
        if (p.plane != 1 || try_player_drop_or_lift(g, p.plane, p.x, p.y, input) == -1)
            effect(g, "myBeginSound", {1, 0, 0x7e});
        break;
    case Kind::queen_become_worker:
        if (p.plane == 2 && p.y >= 3) {
            effect(g, "SetSimCursor", {6});
            yellow_birth(g, p.plane, p.x + g.tables.dx[p.direction ^ 4] * 2,
                         p.y + g.tables.dy[p.direction ^ 4] * 2, 0x10, 1, input);
        } else effect(g, "myBeginSound", {1, 0, 0x7e});
        break;
    case Kind::spider_target_begin_or_cancel: target_ant(g); break;
    case Kind::spider_hunt_toggle:
    case Kind::spider_laser_toggle: {
        const i16 command = c.kind == Kind::spider_hunt_toggle ? i16{7} : i16{8};
        if (s.command == command) {
            s.command = 0;
            effect(g, "myBeginSound", {2, 0x56ee, 0x7e});
        } else {
            s.command = command;
            if (command == 7) effect(g, "myBeginSound", {2, 0x2b77, 0x7e});
            else effect(g, "myBeginSound", {0x29, 0, 0x7e});
        }
        break;
    }
    // stop: invalid
    default: throw Fault("YellowCommand: unknown operation");
    }
}

}  // namespace simant
