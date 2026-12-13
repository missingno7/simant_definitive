#include "session_internal.hpp"
#include "simant/session.hpp"

#include <string>
#include "simant/life_tiles.hpp"
#include "simant/player_commands.hpp"
#include "simant/view_commands2.hpp"

namespace simant {
namespace {
using Kind = Command::Kind;

bool patch(i16 x, i16 y) {
    return x >= 0 && x < 12 && y >= 0 && y < 16;
}

// recon: processEdit, processSpider (src/ui/yellow_commands.c)
// recon: processExp (src/ui/experiment_tools.c)
// logical_observer.inc::boundary admits Edit targets in the logical viewport.
Availability cell(const Game& g, const Command& c, TargetView visibility) {
    const auto& v = g.view;
    const auto& p = g.player;
    const i16 plane = v.plane;
    if (plane < 0 || plane > 3 || (c.plane && plane != *c.plane)) return {"Select the target plane"};
    if (!valid_location(plane, c.value, c.y)) return {"Cell outside this plane"};
    // recon: MapAreaEvent (src/ui/minimap.c)
    const bool forwarded = !g.schedule.windows.empty() && g.schedule.windows.front() == Window::map;
    if (!forwarded && !g.schedule.open(Window::edit)) return {"Open the local view"};
    if (!forwarded && visibility == TargetView::current && (c.value < v.origin[0] ||
        c.value >= v.origin[0] + v.columns || c.y < v.origin[1] || c.y >= v.origin[1] + v.rows))
        return {"Reveal the cell in the logical view"};
    const auto& a = g.controls;
    // processEdit delegates to processExp before checking CurGameTool.
    if (g.type == game_type::experimental) {
        if (c.kind < Kind::experiment_inspect || c.kind > Kind::experiment_kill) return {"Requires a player"};
        if (!plane) return {"Experimental tools require a local plane"};
        if (a.experimental_tool != i16::wrap(static_cast<int>(c.kind) - static_cast<int>(Kind::experiment_inspect)))
            return {"Select the corresponding tool first"};
        if ((c.kind == Kind::experiment_wall || c.kind == Kind::experiment_scent) && plane != 1)
            return {"Requires the surface"};
        for (const auto& next : c.held_tiles)
            if (!valid_location(plane, next[0], next[1])) return {"Stroke outside this plane"};
        return {};
    }
    if (c.kind > Kind::experiment_inspect && c.kind <= Kind::experiment_kill) return {"Requires Experimental"};
    const bool targeting = c.kind == Kind::spider_target && a.tool == game_tool::spider_target;
    if (!targeting && a.tool != (c.kind == Kind::exchange ? game_tool::life_transfer : game_tool::normal))
        return {"Wrong exchange or targeting state"};
    // processEdit probes MePlane with the surface click coordinates.
    const bool across = plane == 1 && (p.plane == 2 || p.plane == 3);
    if (c.kind == Kind::experiment_inspect) {
        if (!across && !valid_location(p.plane, c.value, c.y)) return {"Outside the controlled ant's plane"};
        if (is_player_at(g, p.plane, c.value, c.y)) return {"This opens the player menu"};
        // An empty held click falls through to the ordinary single click.
        return {};
    }
    if (c.kind == Kind::spider_walk || c.kind == Kind::spider_target) {
        if (p.mode != 1 || plane > 1) return {"Requires spider control on the surface"};
        if (c.kind == Kind::spider_target) {
            const i16 life = g.surface.life[c.value][c.y];
            if (!life || find_ant_index(g, 1, c.value, c.y, life) < 0) return {"Select an ant", true};
        }
        return {};
    }
    // AntMenu includes exchange in spiderCmds as well as nestCmds.
    if (c.kind == Kind::exchange && p.mode == 1) return {};
    if (p.mode) return {"Requires ant control"};
    if (c.kind == Kind::walk) {
        if (!across && !valid_location(p.plane, c.value, c.y)) return {"Outside the controlled ant's plane"};
        return {};
    }
    if (c.kind == Kind::exchange || c.kind == Kind::interact) return {};
    const auto goal = tile_action(g, plane, c.value, c.y);
    if (goal.life >= 0 && goal.target < 0) return {"No target ant at the selected cell"};
    if (c.kind == Kind::dig && goal.command != 2) return {"Choose a dig target in a nest"};
    if (c.kind == Kind::attack && goal.command != 3) return {"Choose an enemy ant"};
    if (c.kind == Kind::request_food && goal.command != 4) return {"Choose a friendly ant"};
    if ((c.kind == Kind::pick_up || c.kind == Kind::drop) && goal.command != 1)
        return {"This cell selects a different action"};
    // recon: TryMyDropOrLift (src/simulation/life_tiles.c)
    if (c.kind == Kind::pick_up && (p.type & 8)) return {"Already carrying an object"};
    if (c.kind == Kind::drop && !(p.type & 8)) return {"Nothing to drop"};
    return {};
}

// recon: ProcYardEvent, YardArea (src/ui/yard_window.c)
// recon: PlaceQueenInYard, XferPatch (src/ui/view_commands.c)
Availability yard(const Game& g, const Command& c, Window front) {
    if (front != Window::yard) return {"Focus the yard overview"};
    if (c.kind == Kind::yard_mating_flight) {
        if (g.type != game_type::full) return {"Requires Full Game", true};
        i16 n = g.black.castes[3] + g.black.castes[4];
        if (g.player.type == 0x40 || g.player.type == 0x20) --n;
        if (n <= 0) return {"Produce males or new queens first", true};
        return {};
    }
    if (c.kind == Kind::yard_queen_placement_mode) {
        if (c.value < 0 || c.value > 1) return {"Queen placement mode must be 0 or 1"};
        return {};
    }
    const auto x = c.value, y = c.y;
    const auto& here = g.yard.patch;
    if (c.kind == Kind::yard_place_queen) {
        if (g.black.stored_queens <= 0) return {"No stored queen", true};
        // The handler validates subsequent held positions as it reaches them,
        // stopping as soon as the stock runs out.
        if (!patch(x, y) || x < here[0]-3 || x > here[0]+3 || y < here[1]-3 || y > here[1]+3)
            return {"Queen placement is limited to three patches on each axis", true};
    }
    if (!patch(x, y)) return {"Patch outside the yard"};
    if (c.kind == Kind::yard_transfer_patch || c.kind == Kind::yard_relocate_after_death) {
        if (x == here[0] && y == here[1]) return {"Select another patch", c.kind == Kind::yard_transfer_patch};
        if (g.type != game_type::full) return {"Requires Full Game", c.kind == Kind::yard_transfer_patch};
        if (c.kind == Kind::yard_relocate_after_death) {
            if (!g.schedule.relocating) return {"No relocation pending"};
            if (!g.yard.black[x][y]) return {"Select a black colony"};
        } else {
            if (g.yard.black_colonies <= 1 && g.black.adults <= 1) return {"Colony too small to transfer", true};
            if (!g.yard.black[x][y] && (g.player.type != 0x40 || g.player.nest_started))
                return {"Requires a black colony or a founding queen", true};
        }
    }
    return {};
}
}  // namespace

// recon: SpecialXfer (src/ui/yellow_commands.c)
// The population is tested during the step, after the yard update.
void queue_relocation(Game& g, const Command& c) {
    if (c.kind != Kind::yard_relocate_after_death || g.type != game_type::full ||
        g.clocks.paused || g.schedule.deadline || !patch(c.value, c.y) ||
        (g.yard.patch[0] == c.value && g.yard.patch[1] == c.y))
        // stop: invalid
        throw Fault("relocation requires a running Full Game and a different patch");
    auto& target = g.schedule.relocation_choices.emplace_back();
    target[0] = c.value;
    target[1] = c.y;
}

// recon: DoEvent (src/ui/game_events.c), ProcMenu (src/ui/game_menu.c)
// recon: YellowCommand, AntMenu (src/ui/yellow_commands.c)
// recon: NewGame (src/startup/game_session.c)
// Includes the logical-v2 command admission contract from oracle/logical_observer.inc.
Availability availability(const Game& g, const Command& c, TargetView visibility) {
    const auto& s = g.schedule;
    const auto& p = g.player;
    const auto k = c.kind;
    const i16 n = c.value;
    const Window front = s.windows.empty() ? Window::other : s.windows.front();
    auto range = [&](i16 low, i16 high) -> Availability {
        if (n < low || n > high) return {"Parameter outside the command range"};
        return {};
    };
    if (s.cancelled) return {"Session cancelled"};
    if (s.open(Window::end_game)) {
        if (k == Kind::end_game_continue) return {};
        return {"Acknowledge the result first"};
    }
    if (s.relocating) {
        if (k != Kind::yard_relocate_after_death) return {"Select a populated black patch"};
        return yard(g, c, front);
    }
    if (s.prompt) {
        const bool save = *s.prompt == Prompt::save_decision;
        if (k != (save ? Kind::dialog_save_decision : Kind::dialog_choose)) return {"Answer the pending prompt"};
        return range(0, save || *s.prompt == Prompt::yes_no_cancel ? i16{2} : i16{1});
    }
    if (modal_window(g)) {
        if (k == Kind::dialog_continue || k == Kind::window_close) return {};
        if (front != Window::minimap) return {"Dismiss the current notice"};
        if (k == Kind::window_focus_or_dismiss || (k == Kind::open_view && c.window == Window::map)) return {};
        if (k != Kind::center_tile) return {"Select a cell or dismiss the overview"};
    }
    if (s.deadline && !s.end_chooser) return {"Finish the current pass"};
    if (k == Kind::new_game || k == Kind::cancel_new_game || k == Kind::load) {
        if (s.started && c.startup) return {"Cannot reseed a running session"};
        if (!s.started && (!c.startup || !c.startup->simulation)) return {"Supply startup seeds"};
        if (k == Kind::load && (!c.buffer || c.buffer->empty())) return {"Missing input buffer"};
        if (k == Kind::new_game) return range(0, 3);
        return {};
    }
    if (s.end_chooser || (!s.started && s.windows.empty())) return {"Choose a game first"};
    const bool queen = !p.mode && p.type == 0x40 && !p.nest_started;
    switch (k) {
    case Kind::dialog_choose: case Kind::dialog_save_decision: case Kind::end_game_continue:
    case Kind::dialog_continue: return {"No matching request"};
    case Kind::save: if (!c.buffer) return {"Missing output buffer"}; break;
    case Kind::speed: return range(0, 3);
    case Kind::option_toggle: return range(0, 5);
    case Kind::plane: return range(1, 3);
    case Kind::map_mode:
        if (!s.open(Window::map)) return {"Open the map"};
        return range(4, 8);
    case Kind::yard_mode:
        if (c.window == Window::yard && front != Window::yard) return {"Focus the yard overview"};
        return range(0, 3);
    case Kind::open_view:
        if (c.window != Window::edit && c.window != Window::map && c.window != Window::history &&
            c.window != Window::info && c.window != Window::behavior && c.window != Window::caste)
            return {"Unknown logical view"};
        break;
    case Kind::close: case Kind::open:
        if (c.window != Window::history && c.window != Window::map && c.window != Window::yard)
            return {"Unsupported view"};
        if (k == Kind::close && !s.open(c.window)) return {"View already closed"};
        break;
    case Kind::interact: case Kind::walk: case Kind::dig: case Kind::pick_up: case Kind::drop: case Kind::attack:
    case Kind::request_food: case Kind::exchange: case Kind::spider_walk: case Kind::spider_target:
    case Kind::experiment_inspect: case Kind::experiment_wall: case Kind::experiment_dig:
    case Kind::experiment_add_ant: case Kind::experiment_add_food: case Kind::experiment_scent:
    case Kind::experiment_kill: return cell(g, c, visibility);
    case Kind::cheat:
        if (c.cheat >= Cheat::add_ants && front != Window::map) return {"Focus the map"};
        if (c.cheat == Cheat::add_ants || c.cheat == Cheat::remove_ants) return range(0, 1);
        break;
    case Kind::spider_target_begin_or_cancel: case Kind::spider_hunt_toggle: case Kind::spider_laser_toggle:
        if (g.type == game_type::experimental || p.mode != 1) return {"Requires spider control"};
        break;
    case Kind::queen_become_worker:
        if (!queen || g.type != game_type::full || p.plane != 2 || p.y < 3)
            return {"Requires a founding queen inside the black nest at row 3 or deeper", queen};
        break;
    case Kind::queen_drop_or_lift:
        // YellowCommand also admits the attempt below ground and sounds a warning.
        if (!queen) return {"Requires a founding queen"};
        break;
    case Kind::recruit:
        if (n != 1000 && (queen || (n != 5 && n != 10))) return {"Choose an available recruitment count"};
        if (p.mode > 1 || (p.mode == 1 && n != 1000)) return {"Requires ant control"};
        break;
    case Kind::exchange_begin_or_cancel: if (p.mode > 1) return {"Requires a player"}; break;
    case Kind::release: case Kind::alarm_toggle: case Kind::center: case Kind::stop:
        if (p.mode > 1) return {"Requires a player"};
        if (k == Kind::release) return range(0, 1);
        break;
    case Kind::yard_mating_flight: case Kind::yard_place_queen: case Kind::yard_transfer_patch:
    case Kind::yard_queen_placement_mode: case Kind::yard_select_patch: case Kind::yard_relocate_after_death:
        return yard(g, c, front);
    case Kind::experiment_enter: case Kind::experiment_leave: case Kind::experiment_select_tool:
        if (front != Window::edit && (front != Window::map || k == Kind::experiment_select_tool))
            return {"Focus the local view"};
        if (k == Kind::experiment_enter) {
            if (g.type != game_type::quick) return {"Requires Quick Game"};
            break;
        }
        if (g.type != game_type::experimental) return {"Requires Experimental"};
        if (k == Kind::experiment_leave) break;
        if (c.subtype && (!n || *c.subtype < 0 || *c.subtype > (n == 5 ? i16{4} : i16{1})))
            return {"Invalid subtype for this tool"};
        return range(0, 6);
    // recon: GotoSpider, GotoMyAnt (src/ui/view_commands.c)
    // YellowCommandKey also reaches GotoMyAnt without focusing Edit.
    case Kind::focus_spider:
        if (!g.creatures.spider.enabled) return {"No spider to focus", true};
        break;
    case Kind::focus_player:
        if (g.type == game_type::experimental) return {"Requires a player", true};
        break;
    case Kind::minimap: case Kind::edit_scent: case Kind::window_zoom:
    case Kind::window_resize: case Kind::health_warning: case Kind::colony_health_warning:
        if (front != Window::edit) return {"Focus the local view"};
        if (k == Kind::edit_scent) return range(-1, 4);
        if (k == Kind::health_warning || k == Kind::colony_health_warning) return range(1, 100);
        break;
    case Kind::behavior_preset: case Kind::behavior_automatic: case Kind::behavior_weights:
    case Kind::behavior_display_toggle: case Kind::caste_preset: case Kind::caste_automatic:
    case Kind::caste_weights: case Kind::caste_display_toggle:
        if (k <= Kind::behavior_display_toggle && front != Window::behavior) return {"Focus behaviour allocation"};
        if (k >= Kind::caste_automatic && front != Window::caste) return {"Focus caste allocation"};
        if (k == Kind::behavior_preset || k == Kind::caste_preset) return range(0, 2);
        if (k == Kind::behavior_automatic || k == Kind::caste_automatic) return range(0, 1);
        if ((k == Kind::behavior_weights || k == Kind::caste_weights) &&
            u32(c.weights[0]) + c.weights[1] + c.weights[2] != 65535) return {"Shares must sum to 65535"};
        break;
    case Kind::center_tile:
        if (front != Window::map && front != Window::minimap) return {"Focus the map"};
        if (!c.plane || *c.plane != g.view.plane || *c.plane < 1 || *c.plane > 3 ||
            !valid_location(*c.plane, n, c.y)) return {"Select a cell on the current plane"};
        break;
    case Kind::population: case Kind::map_traces_toggle:
        if (front != Window::map) return {"Focus the map"};
        break;
    case Kind::help:
        if (c.window == Window::player_help) {
            if (p.mode > 1) return {"Requires a player"};
        } else if (c.window != front || front == Window::other) return {"Focus the requested view"};
        break;
    case Kind::history_toggle_series: case Kind::history_inspect:
        if (front != Window::history) return {"Focus history"};
        if (k == Kind::history_toggle_series) return range(0, 9);
        break;
    case Kind::info_follow_link: case Kind::info_back: case Kind::info_popup:
        if (front != Window::info) return {"Focus the encyclopedia"};
        if (k == Kind::info_follow_link && n < 2) return {"Invalid card link"};
        if (k == Kind::info_follow_link && (!g.content || !g.content->articles.contains(n)))
            return {"Missing encyclopedia card"};
        if (k == Kind::info_popup && (!g.content || !g.content->paragraphs.contains(n)))
            return {"Missing encyclopedia definition"};
        // ProcInfoEvent accepts Back even when there is no earlier card.
        break;
    case Kind::window_focus_or_dismiss: if (!s.open(c.window)) return {"View is closed"}; break;
    default: break;
    }
    return {};
}

// recon: DoEvent (src/ui/game_events.c)
void submit(Game& g, const Command& command) {
    const auto admission = availability(g, command);
    if (!admission.allowed()) {
        if (admission.feedback) apply_command(g, command);
        // stop: invalid
        throw Fault(std::string(admission.reason));
    }
    apply_command(g, command);
}

// recon: ProcMenu (src/ui/game_menu.c), processEdit (src/ui/yellow_commands.c)
Availability dispatch(Game& g, std::span<const Command> queue) {
    for (auto cmd : queue) {
        if (g.schedule.prompt || g.schedule.relocating || g.schedule.deadline ||
            g.schedule.cancelled || !g.schedule.started || modal_window(g)) {
            const auto admission = availability(g, cmd);
            if (!admission.allowed()) return admission;
            apply_command(g, cmd);
            continue;
        }
        if (cmd.kind == Kind::window_close && !g.schedule.windows.empty()) {
            if (g.schedule.windows.front() == Window::edit)
                return {"Edit is the main view. Use Quit to leave the game."};
            if (g.schedule.windows.front() == Window::yard) cmd.kind = Kind::return_patch;
        }
        const bool focus = (cmd.kind == Kind::plane && cmd.window != Window::map) ||
            (cmd.kind >= Kind::focus_player && cmd.kind <= Kind::focus_red_queen);
        if (g.schedule.open(Window::yard) && cmd.kind == Kind::switch_primary) {
            apply_command(g,{Kind::return_patch});
            apply_command(g,cmd);
            continue;
        }
        if (cmd.kind == Kind::cheat && cmd.cheat >= Cheat::add_ants) {
            if (g.schedule.open(Window::yard)) apply_command(g, {Kind::return_patch});
            apply_command(g, {Kind::open_view, 0, 0, Window::map});
        }
        if (cmd.kind == Kind::yard_mating_flight || cmd.kind == Kind::yard_queen_placement_mode ||
            cmd.kind == Kind::yard_select_patch || cmd.kind == Kind::yard_transfer_patch ||
            cmd.kind == Kind::yard_place_queen || (cmd.kind == Kind::yard_mode && cmd.window == Window::yard)) {
            if (!g.schedule.open(Window::yard)) apply_command(g, {Kind::yard_mode});
            else if (g.schedule.windows.front() != Window::yard)
                apply_command(g, {Kind::open_view, 0, 0, Window::map});
        }
        const bool edit = focus || cmd.kind == Kind::minimap || cmd.kind == Kind::edit_scent ||
            cmd.kind == Kind::experiment_enter || cmd.kind == Kind::experiment_leave ||
            cmd.kind == Kind::experiment_select_tool;
        if (g.schedule.open(Window::yard) &&
            (edit || (cmd.kind == Kind::open_view && cmd.window != Window::map)))
            apply_command(g, {Kind::return_patch});
        if (cmd.kind == Kind::map_traces_toggle || cmd.kind == Kind::population || cmd.kind == Kind::map_mode) {
            if (g.schedule.open(Window::yard)) apply_command(g, {Kind::return_patch});
            apply_command(g, {Kind::open_view, 0, 0, Window::map});
        }
        if (edit)
            apply_command(g, {Kind::open_view, 0, 0, Window::edit});
        // processEdit admits only visible targets. Reveal extra tiles using
        // normal scroll commands, accounting for earlier input in this batch.
        const auto& v = g.view;
        if (cmd.kind != Kind::center_tile && cmd.plane == v.plane &&
            (g.schedule.windows.empty() || g.schedule.windows.front() != Window::map)) {
            const i16 dx = cmd.value - v.origin[0], dy = cmd.y - v.origin[1];
            if (dx < 0 || dx >= v.columns) apply_command(g, {Kind::scroll, dx-v.columns/2});
            if (dy < 0 || dy >= v.rows) apply_command(g, {Kind::scroll, 0, dy-v.rows/2});
        }
        // Preserve the original feedback for unsuccessful attempts. These
        // handlers can sound a warning, redraw or post a timed explanation.
        const auto admission = availability(g, cmd);
        if (!admission.allowed() && !admission.feedback) return admission;
        apply_command(g, cmd);
        if (cmd.kind == Kind::return_patch) apply_command(g, {Kind::open_view, 0, 0, Window::edit});
    }
    return {};
}

}  // namespace simant
