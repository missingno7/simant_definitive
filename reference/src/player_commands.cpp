#include "simant/player_commands.hpp"

#include "session_view.hpp"
#include "simant/life_tiles.hpp"
#include "simant/strategy.hpp"
#include "simant/surface_ants.hpp"

namespace simant {

// recon: CenterAnt (src/ui/view_commands.c)
void center_ant(Game& g, EditInput& edit) {
    // effect: rule tutorial-observations
    record_lesson_action(g);
    const auto& p = g.player;
    if (p.plane != g.view.plane) set_view_plane(g, p.plane, edit);
    center_view(g, p.x, p.y, edit);
}

// recon: YellowCommandKey (src/ui/yellow_commands.c)
i16 stop_player(Game& g, EditInput& edit) {
    if (!g.player.mode && g.player.move) g.schedule.retain_load = false;
    if (stop_player(g)) center_ant(g, edit);
    return 1;
}

// recon: DoHealthSetY (src/ui/editor_menus.c)
// recon: DoWarnSetB (src/ui/editor_menus.c)
void set_health_warning(Game& g, bool colony, i16 percent, EditInput& edit) {
    set_health_warning(g, colony, percent);
    // sink: native
    if (g.effects) effect(g, "UpdateEdit");
    else edit_update_draw(g, edit);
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
    if (order_player(g, plane, x, y, action, input)) center_ant(g, input.edit);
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
    if (p.mode > 1) return;
    switch (c.kind) {
    case Kind::recruit: order_recruit(g, c.value); break;
    case Kind::release: order_release(g, c.value); break;
    case Kind::exchange_begin_or_cancel: start_life_transfer(g); break;
    case Kind::alarm_toggle: set_alarm_drop_state(g, p.drop_alarm ? i16{0} : i16{1}, 0); break;
    case Kind::queen_drop_or_lift: queen_drop_or_lift(g, input); break;
    case Kind::queen_become_worker: queen_become_worker(g, input); break;
    case Kind::spider_target_begin_or_cancel: target_ant(g); break;
    case Kind::spider_hunt_toggle:
    case Kind::spider_laser_toggle: toggle_spider(g, c.kind == Kind::spider_hunt_toggle); break;
    // stop: invalid
    default: throw Fault("YellowCommand: unknown operation");
    }
}

}  // namespace simant
