#include "session_internal.hpp"
#include "session_view.hpp"
#include "simant/experiment_commands.hpp"

#include "simant/life_tiles.hpp"
#include "simant/table.hpp"
#include "simant/player_commands.hpp"

namespace simant {
namespace experiment {

// recon: DoExpMenu (src/ui/experiment_menu.c)
// A missing submenu choice retains the previous signed byte.
i16 choose_tool(Game& g, i16 tool, std::optional<i16> subtype, const EditInput& edit) {
    // stop: invalid
    if (tool < -1 || tool > 7) throw Fault("DoExpMenu: invalid tool");
    if (subtype) {
        set_subtype(g, tool, *subtype);
        g.schedule.clock.advance();
        close_popup(g, edit); // closing the submenu exposes Edit
    }
    close_popup(g, edit); // closing the tool menu exposes it again
    return tool;
}

// recon: EditToolsMenu (src/ui/editor_menus.c)
// recon: MapToolsMenu (src/ui/minimap.c)
void tools_menu(Game& g, i16 selection, std::optional<i16> subtype, const EditInput& edit) {
    if (g.type == game_type::quick) {
        if (selection < 0) return;
        accept_proximity_menu(g, edit, 1);
        enter(g);
    } else if (g.type == game_type::experimental) {
        const i16 item = choose_tool(g, selection, subtype, edit);
        if (item == -1) return;
        if (item == 7) return leave(g, g.view.plane);
        set_tool(g, item);
    }
}

// recon: MagnifyMenu (src/ui/editor_menus.c)
Inspection magnify(Game& g, i16 x, i16 y, i16 plane, const EditInput& edit) {
    const auto [life, mode] = inspect(static_cast<const Game&>(g), x, y, plane);
    if (life < 0) return {life, mode};
    const i16 caste = (life & 0x78) >> 3;
    g.schedule.inspection = Schedule::Inspection{caste ? i16{1101} : i16{1100},
                                                  caste ? caste : life & 7, mode, caste};
    effect(g, "win_Open", {0x1d00});
    effect(g, "win_PrintfAtObj", {0x1d02, caste ? EffectArg{"CasteStr", caste}
                                               : EffectArg{"EggStr", life & 7}});
    if (mode) effect(g, "win_PrintfAtObj", {0x1d03, EffectArg{"ModeStr", *mode}});
    effect(g, "win_PrintfAtObj", {0x1d04, EffectArg{"LoadStr", caste}});
    effect(g, "win_Close", {0x1d00});
    close_popup(g, edit);
    return {life, mode};
}

// recon: ReDrawMapEdit (src/ui/experiment_tools.c)
void redraw(Game& g, i16 phase, ActionInput& input) {
    YardViewInput view{g.schedule.open(Window::yard), input.map_open, false, input};
    if (input.front == Window::edit) {
        edit_update_draw(g, input.edit);
        if (input.map_open && !(phase & 3)) draw_transfer_map(g, view);
    } else {
        draw_transfer_map(g, view);
        if (input.edit.open && !(phase & 3)) edit_update_draw(g, input.edit);
    }
}

// recon: ExpDig (src/ui/experiment_tools.c)
void dig(Game& g, i16 x, i16 y, i16 tx, i16 ty, bool reverse, EditInput& edit) {
    return dig(g, g.view.plane, x, y, tx, ty, reverse, edit);
}

// recon: ExpAddAnt (src/ui/experiment_tools.c)
void add_ant(Game& g, i16 x, i16 y) {
    return add_ant(g, g.view.plane, x, y);
}

// recon: ExpAddFood (src/ui/experiment_tools.c)
void add_food(Game& g, i16 x, i16 y, bool remove) {
    return add_food(g, g.view.plane, x, y, remove);
}

// recon: ExpIncSmell (src/ui/experiment_tools.c)
void scent(Game& g, i16 x, i16 y, bool decrease) {
    return scent(g, g.view.plane, x, y, decrease);
}

// recon: ExpKillAnts (src/ui/experiment_tools.c)
void kill(Game& g, i16 x, i16 y) {
    return kill(g, g.view.plane, x, y);
}

// recon: IncFoodHere (src/ui/experiment_tools.c)
i16 change_food(Game& g, i16 x, i16 y, bool remove) {
    return change_food(g, g.view.plane, x, y, remove);
}

// recon: processExp (src/ui/experiment_tools.c)
void process(Game& g, i16 x, i16 y, std::span<const Point> held, bool reverse, ActionInput& input) {
    return process(g, g.view.plane, x, y, held, reverse, input);
}

// recon: DoTool (src/ui/experiment_tools.c)
void do_tool(Game& g, i16 x, i16 y, bool reverse, ActionInput& input) {
    return do_tool(g, g.view.plane, x, y, reverse, input);
}

}  // namespace experiment

// recon: EditToolsMenu (src/ui/editor_menus.c)
// recon: MapToolsMenu (src/ui/minimap.c)
// recon: processEdit (src/ui/yellow_commands.c)
void experiment_command(Game& g, Command c, ActionInput& input) {
    using Kind = Command::Kind;
    // MapAreaEvent forwards processEdit even with Edit closed. An open Edit
    // can also receive a click behind another view. Only the wait needs focus.
    const bool tile = c.kind >= Kind::experiment_inspect && c.kind <= Kind::experiment_kill;
    if (tile && !input.edit.open && input.front != Window::map) return;
    if (c.kind == Kind::experiment_inspect) g.schedule.inspection.reset();
    if (c.kind == Kind::experiment_inspect && g.type != game_type::experimental) {
        // A held click on the player belongs to AntMenu.
        if (g.controls.tool != game_tool::normal ||
            (c.plane && *c.plane != g.view.plane) ||
            is_player_at(g, g.player.plane, c.value, c.y) == 1) return;
        // On an empty tile MagnifyMenu returns -1 and the single click proceeds.
        if (valid_location(g.view.plane, c.value, c.y) && get_life(g, g.view.plane, c.value, c.y) < 0) {
            if (other_edit_selection(g, c.value, c.y, false, input)) return;
            return apply_command(g, {Kind::walk, c.value, c.y});
        }
        wait_for_click(input);
        g.player.died = 0;
        experiment::magnify(g, c.value, c.y, g.view.plane, input.edit);
        return;
    }
    if (!tile && input.front != Window::edit && input.front != Window::map) return;
    if (c.kind == Kind::experiment_enter) {
        if (g.type == game_type::quick) experiment::tools_menu(g, 0, {}, input.edit);
        return;
    }
    if (g.type != game_type::experimental) return;
    if (c.kind == Kind::experiment_leave) return experiment::tools_menu(g, 7, {}, input.edit);
    if (c.kind == Kind::experiment_select_tool) {
        // stop: invalid
        if (c.value == 7) throw Fault("DoExpMenu: use experiment_leave for return to ant");
        return experiment::tools_menu(g, c.value, c.subtype, input.edit);
    }
    if (c.plane && *c.plane != g.view.plane) return;
    const i16 tool = g.controls.experimental_tool;
    constexpr auto operations = table<Kind>({Kind::experiment_inspect, Kind::experiment_wall,
        Kind::experiment_dig, Kind::experiment_add_ant, Kind::experiment_add_food,
        Kind::experiment_scent, Kind::experiment_kill});
    if (tool < 0 || tool > 6 || operations[tool] != c.kind) return;
    wait_for_click(input);
    // MagnifyMenu holds until release before the first exposure redraw.
    if (c.kind == Kind::experiment_inspect && c.elapsed && get_life(g, g.view.plane, c.value, c.y) > 0)
        for (u16 i = 0; i < c.elapsed; ++i) g.schedule.clock.advance();
    experiment::process(g, c.value, c.y, c.held_tiles, c.reverse, input);
}

}  // namespace simant
