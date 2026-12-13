#include "session_internal.hpp"
#include "session_view.hpp"
#include "simant/experiment_commands.hpp"

#include "simant/ant_lists.hpp"
#include "simant/creatures.hpp"
#include "simant/digging.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/player_commands.hpp"
#include "simant/spider.hpp"
#include "simant/surface_ants.hpp"
#include "simant/world_generation.hpp"
#include "simant/table.hpp"

namespace simant {
namespace experiment {

// recon: DoExpMenu (src/ui/experiment_menu.c)
// A missing submenu choice retains the previous signed byte.
i16 choose_tool(Game& g, i16 tool, std::optional<i16> subtype, const EditInput& edit) {
    // stop: invalid
    if (tool < -1 || tool > 7) throw Fault("DoExpMenu: invalid tool");
    if (subtype) {
        if (tool == 5 && (*subtype < 0 || *subtype > 4))
            // stop: excluded GetSM.invalid-scent
            throw Fault("GetSM.invalid-scent: expected scent subtype 0..4");
        if (tool < 1 || tool > 6 || (tool != 5 && (*subtype < 0 || *subtype > 1)))
            // stop: invalid
            throw Fault("DoExpMenu: invalid submenu choice");
        // logical-v2 sends one proximity event for the tool and one for
        // the submenu before accepting the item. Each reaches ButtonHeld
        // (src/window/menu_helpers.c), charged at its first TickCount.
        g.schedule.clock.advance();
        g.controls.experiment_subtypes[tool] = *subtype;
        g.schedule.clock.advance();
        close_popup(g, edit); // closing the submenu exposes Edit
    }
    close_popup(g, edit); // closing the tool menu exposes it again
    return tool;
}

// recon: SetExpTool (src/ui/editor_menus.c)
void set_tool(Game& g, i16 tool) {
    g.controls.experimental_tool = tool;
}

// recon: EditToolsMenu (src/ui/editor_menus.c)
// recon: MapToolsMenu (src/ui/minimap.c)
void tools_menu(Game& g, i16 selection, std::optional<i16> subtype, const EditInput& edit) {
    const auto& p = g.player;
    if (g.type == game_type::quick) {
        if (selection < 0) return;
        accept_proximity_menu(g, edit, 1);
        set_tool(g, g.controls.experimental_tool);
        g.type = game_type::experimental;
        clear_player_life(g, p.plane, p.x, p.y, p.type, p.direction);
        g.player.mode = 2;
        init_spider(g);
        effect(g, "SetEditWinTitle", {0, 0});
        effect(g, "myBeginSound", {2, 0, 0x7e});
    } else if (g.type == game_type::experimental) {
        const i16 item = choose_tool(g, selection, subtype, edit);
        if (item == -1) return;
        if (item == 7) {
            g.type = game_type::quick;
            init_yellow_ant(g);
            if (g.view.plane == 1) set_player_life(g, p.plane, p.x, p.y, p.type, p.direction, 0xff);
            effect(g, "SetEditWinTitle", {0, 0});
            effect(g, "myBeginSong", {0x2afb, 0x7e});
        }
        set_tool(g, item);
    }
}

// recon: MagnifyMenu (src/ui/editor_menus.c)
Inspection inspect(const Game& g, i16 x, i16 y, i16 plane) {
    const i16 life = plane <= 1 ? g.surface.life[x][y] :
                     plane == 2 ? g.black.nest.life[x][y] : g.red.nest.life[x][y];
    if (!life) return {-1, std::nullopt};
    // stop: invalid
    if (plane < 0 || plane > 3) throw Fault("MagnifyMenu: invalid plane");
    // MagnifyMenu.yard-plane: no list lookup sets the index on plane 0.
    // The resulting DOS pointer has no portable activity string.
    std::optional<i16> mode;
    if (plane == 1) {
        const i16 i = find_surface_ant(g, x, y);
        mode = i16{0};
        if (i >= 0) mode = g.surface.ants.mode[i];
    } else if (plane >= 2) {
        const auto& nest = plane == 2 ? g.black.nest : g.red.nest;
        const i16 i = find_nest_ant(nest, x, y, life);
        mode = i16{0};
        if (i >= 0) mode = nest.ants.mode[i];
    }
    return {life, mode};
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

// recon: IsItWall (src/ui/experiment_tools.c)
static i16 is_wall(i16 value) {
    return value >= 0x60 && value <= 0x67 ? i16{1} : i16{0};
}

// recon: WallNeighbors (src/ui/experiment_tools.c)
static i16 wall_neighbors(const Game& g, i16 x, i16 y, i16 plane) {
    i16 n = is_wall(get_map(g, plane, x - 1, y));
    n = (n << 1) + is_wall(get_map(g, plane, x, y + 1));
    n = (n << 1) + is_wall(get_map(g, plane, x + 1, y));
    return (n << 1) + is_wall(get_map(g, plane, x, y - 1));
}

// recon: ConnectWall (src/ui/experiment_tools.c)
void connect_wall(Game& g, i16 x, i16 y) {
    constexpr auto shape = table<u8>({0x60, 0x64, 0x65, 0x66, 0x62, 0x61, 0x62, 0x61,
                                      0x63, 0x63, 0x60, 0x60, 0x67, 0x67, 0x67, 0x67});
    auto& tile = g.surface.terrain[x][y];
    if (is_wall(tile)) tile = shape[wall_neighbors(g, x, y, 1)];
}

// recon: ConnectAll (src/ui/experiment_tools.c)
void connect_all(Game& g, i16 x, i16 y) {
    connect_wall(g, x, y);
    if (valid_surface(x, y - 1)) connect_wall(g, x, y - 1);
    if (valid_surface(x + 1, y)) connect_wall(g, x + 1, y);
    if (valid_surface(x, y + 1)) connect_wall(g, x, y + 1);
    if (valid_surface(x - 1, y)) connect_wall(g, x - 1, y);
}

// recon: DropWall (src/ui/experiment_tools.c)
void wall(Game& g, i16 x, i16 y, i16 tx, i16 ty, bool remove) {
    while (valid_surface(x, y)) {
        auto& tile = g.surface.terrain[x][y];
        if (remove) {
            if (tile > 0x50 && tile < 0x68) tile = g.sim.below(16);
            connect_all(g, x, y);
        } else if (!g.controls.experiment_subtypes[1]) {
            if (tile < 0x50 && !g.surface.life[x][y]) tile = 0x60;
            connect_all(g, x, y);
            effect(g, "myBeginSound", {0x28, 0, 0x7e});
        } else {
            if (tile < 0x50 && !g.surface.life[x][y]) tile = g.sim.below(3) + 0x51;
            // effect: artifact in-step-sound-rng
            effect(g, "myBeginSound", {10, g.sim.below(10000) + 2000, 0x7e});
        }
        const i16 dir = get_dir(x, y, tx, ty);
        if (g.tables.dx9[dir]) x += g.tables.dx9[dir];
        else y += g.tables.dy9[dir];
        if (!dir) break;
    }
}

// recon: ClearLifeB (src/ui/experiment_tools.c)
// recon: ClearLifeR (src/ui/experiment_tools.c)
void clear_life(Nest& nest, i16 x, i16 y) {
    auto& a = nest.ants;
    i16 i = a.end;
    while (i) {
        --i;
        if (a.type[i] && a.x[i] == x && a.y[i] == y) a.type[i] = 0;
    }
    nest.life[x][y] = 0;
}

// recon: FillDirtB (src/ui/experiment_tools.c)
// recon: FillDirtR (src/ui/experiment_tools.c)
void fill_dirt(Game& g, Nest& nest, i16 x, i16 y) {
    nest.terrain[x][y] = 0x2e;
    nest.life[x][y] = 0;
    if (nest.dug > 1) {
        nest.total_x -= x;
        if (nest.total_x < 0) nest.total_x = 0;
        nest.total_y -= y;
        if (nest.total_y < 0) nest.total_y = 0;
        --nest.dug;
    }
    smooth_edges(g, nest, x, y - 1);
    smooth_edges(g, nest, x + 1, y);
    smooth_edges(g, nest, x, y + 1);
    smooth_edges(g, nest, x - 1, y);
    nest.exits[x][y] = 0;
}

// recon: ExpDig (src/ui/experiment_tools.c)
void dig(Game& g, i16 x, i16 y, i16 tx, i16 ty, bool reverse, EditInput& edit) {
    i16 fill = g.controls.experiment_subtypes[2];
    if (reverse) fill ^= 1;
    const i16 plane = g.view.plane;
    i16 dir;
    do {
        if (plane == 1) {
            if (!fill && dig_my_new_hole(g, x, y)) effect(g, "myBeginSound", {0x13, 0, 0x7e});
            else {
                effect(g, "myBeginSound", {1, 0, 0x7e});
                timed_message(g, message_token(g.view.prompts, fill ? i16{21} : i16{22}),
                              fill ? i32{180} : i32{120}, 1, edit, Anchor{Anchor::Kind::cell, plane, x, y});
            }
        } else if (plane == 2 || plane == 3) {
            const Side side = plane == 2 ? Side::black : Side::red;
            auto& nest = plane == 2 ? g.black.nest : g.red.nest;
            const i16 diggable = is_diggable(g, plane, x, y);
            if (!fill && diggable && y) {
                dig_tile(g, side, x, y);
                if (y == 1) make_new_hole(g, side, x);
                effect(g, "myBeginSound", {0x13, 0, 0x7e});
            } else if (fill && !diggable && y) {
                if (nest.life[x][y]) clear_life(nest, x, y);
                fill_dirt(g, nest, x, y);
                effect(g, "myBeginSound", {0x12, 0, 0x7e});
            }
        }
        dir = get_dir(x, y, tx, ty);
        x += g.tables.dx9[dir];
        y += g.tables.dy9[dir];
    } while (dir);
}

// recon: ExpAddAnt (src/ui/experiment_tools.c)
void add_ant(Game& g, i16 x, i16 y) {
    i16 type = g.sim.below(8) + 16;
    if (g.controls.experiment_subtypes[3] == 1) type += 0x80;
    const i16 plane = g.view.plane;
    if (plane == 1) {
        if (!is_clear_tile(g, plane, x, y)) return;
        add_surface_ant(g, x, y, type, 2, 0);
    } else if (plane == 2 || plane == 3) {
        if (!y) return;
        auto& nest = plane == 2 ? g.black.nest : g.red.nest;
        if (nest.terrain[x][y] >= 0x1c)
            dig_tile(g, plane == 2 ? Side::black : Side::red, x, y);
        const bool enemy = (type > 0x80) != (plane == 3);
        add_nest_ant(nest, x, y, type, enemy ? i16{7} : i16{2}, 0);
    }
    effect(g, "myBeginSound", {28, 0, 0x7e});
}

// recon: IncFoodHere (src/ui/experiment_tools.c)
i16 change_food(Game& g, i16 x, i16 y, bool remove) {
    const i16 plane = g.view.plane;
    const i16 base = plane == 1 ? i16{0x48} : i16{0x10};
    i16 v = get_map(g, plane, x, y);
    if (remove) {
        if (base > v || base + 3 < v) return 0;
        v = g.sim.below(8);
        // Both unbraced else clauses belong to the inner counter tests.
        if (plane == 1) {
            if (g.surface.food > 0) --g.surface.food;
            else if (plane == 2) {
                if (g.black.food > 0) --g.black.food;
                else if (g.red.food > 0) --g.red.food;
            }
        }
    } else {
        if (base + 2 < v) return 0;
        if (base > v) {
            if (v < 0x18) v = base;
        } else ++v;
        if (plane == 1) ++g.surface.food;
        else if (plane == 2) ++g.black.food;
        else ++g.red.food;
    }
    set_map(g, plane, x, y, v);
    return 1;
}

// recon: ExpAddFood (src/ui/experiment_tools.c)
void add_food(Game& g, i16 x, i16 y, bool remove) {
    if (!g.controls.experiment_subtypes[4]) {
        if (change_food(g, x, y, remove)) effect(g, "myBeginSound", {0x1d, 0, 0x7e});
    } else {
        effect(g, "myBeginSound", {0x20, 0, 0x7e});
        for (i16 i = 0; i < 20; ++i) {
            const i16 fx = g.sim.below(9) + x - 4;
            const i16 fy = g.sim.below(9) + y - 4;
            if (valid_location(g.view.plane, fx, fy)) change_food(g, fx, fy, remove);
        }
    }
}

// recon: IsValidSLoc (src/ui/experiment_tools.c)
static bool scent_location(i16 x, i16 y) {
    return x >= 0 && x <= 63 && y >= 0 && y <= 31;
}

// recon: GetSM (src/ui/experiment_tools.c)
// recon: SetSM (src/ui/experiment_tools.c)
static ScentGrid* scent_map(Game& g) {
    switch (g.controls.experiment_subtypes[5].raw()) {
    case 0: return &g.black.home_scent;
    case 1: return &g.black.trail_scent;
    case 2: return &g.red.home_scent;
    case 3: return &g.red.trail_scent;
    case 4: return &g.surface.alarm;
    default: return nullptr;
    }
}

// recon: GetSM (src/ui/experiment_tools.c)
i16 get_sm(Game& g, i16 x, i16 y) {
    if (!scent_location(x, y)) return -1;
    auto* grid = scent_map(g);
    // stop: excluded GetSM.invalid-scent
    if (!grid) throw Fault("GetSM.invalid-scent: expected scent subtype 0..4");
    return (*grid)[x][y];
}

// recon: SetSM (src/ui/experiment_tools.c)
void set_sm(Game& g, i16 x, i16 y, i16 value) {
    if (!scent_location(x, y)) return;
    if (value > 255) value = 255;
    if (auto* grid = scent_map(g)) (*grid)[x][y] = value;
}

// recon: SmoothACell (src/ui/experiment_tools.c)
void smooth_cell(Game& g, i16 x, i16 y) {
    i16 v = get_sm(g, x, y - 1);
    v += get_sm(g, x + 1, y);
    v += get_sm(g, x, y + 1);
    v += get_sm(g, x - 1, y);
    set_sm(g, x, y, (v / 4 + get_sm(g, x, y)) / 2);
}

// recon: SmoothMany (src/ui/experiment_tools.c)
void smooth_many(Game& g, i16 x, i16 y) {
    smooth_cell(g, x, y);
    smooth_cell(g, x, y - 1);
    smooth_cell(g, x + 1, y);
    smooth_cell(g, x, y + 1);
    smooth_cell(g, x - 1, y);
    smooth_cell(g, x, y);
}

// recon: ExpIncSmell (src/ui/experiment_tools.c)
void scent(Game& g, i16 x, i16 y, bool decrease) {
    if (g.view.plane != 1) return;
    const i16 sx = x >> 1, sy = y >> 1;
    i16 v = get_sm(g, sx, sy);
    if (decrease) v -= 40;
    else v += 70;
    if (v < 0) v = 0;
    if (v > 255) v = 255;
    set_sm(g, sx, sy, v);
    smooth_many(g, sx, sy);
    effect(g, "myBeginSound", {0x1b, 0, 0x7e});
}

// recon: ExpKillAnts (src/ui/experiment_tools.c)
void kill(Game& g, i16 x, i16 y) {
    const bool scatter = g.controls.experiment_subtypes[6] == 0;
    auto& index = g.ant_index;
    for (i16 i = 0; i < 8; ++i) {
        i16 kx = x, ky = y;
        if (scatter) {
            kx = g.sim.below(9) + x - 4;
            ky = g.sim.below(9) + y - 4;
            // effect: artifact in-step-sound-rng
            effect(g, "myBeginSound", {9, g.sim.below(1000) + 0x278f, 0x7e});
        } else effect(g, "myBeginSound", {9, 0, 0x7e});
        const i16 plane = g.view.plane;
        if (!valid_location(plane, kx, ky)) continue;
        if (plane == 1) {
            auto& a = g.surface;
            if (a.life[kx][ky]) {
                index = find_surface_ant(g, kx, ky);
                if (index >= 0) {
                    dead_ant_here(g, kx, ky, a.ants.type[index] & 0x80);
                    a.ants.type[index] = 0;
                    a.life[kx][ky] = 0;
                }
            }
            const auto& s = g.creatures.spider;
            if ((s.x >> 4) == kx && (s.y >> 4) == ky) kill_spider(g);
            const i16 tile = a.terrain[kx][ky];
            if (tile >= 0x38 && tile <= 0x3e) kill_ant_lion(g, find_in_lion_list(g, kx, ky));
        } else if (plane == 2 || plane == 3) {
            auto& nest = plane == 2 ? g.black.nest : g.red.nest;
            auto& life = nest.life[kx][ky];
            if (life) {
                index = find_nest_ant(nest, kx, ky, life);
                if (index >= 0) {
                    nest.ants.type[index] = 0;
                    life = 0;
                }
            }
        }
    }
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

// recon: DoTool (src/ui/experiment_tools.c)
void do_tool(Game& g, i16 x, i16 y, bool reverse, ActionInput& input) {
    const auto& last = g.controls.experiment_last;
    switch (g.controls.experimental_tool.raw()) {
    case 0:
        if (get_life(g, g.view.plane, x, y)) magnify(g, x, y, g.view.plane, input.edit);
        break;
    case 1:
        if (g.view.plane == 1) wall(g, last[0], last[1], x, y, reverse);
        break;
    case 2: dig(g, last[0], last[1], x, y, reverse, input.edit); break;
    case 3: add_ant(g, x, y); break;
    case 4: add_food(g, x, y, reverse); break;
    case 5: scent(g, x, y, reverse); break;
    case 6: kill(g, x, y); break;
    }
}

// recon: processExp (src/ui/experiment_tools.c)
void process(Game& g, i16 x, i16 y, std::span<const Point> held, bool reverse, ActionInput& input) {
    if (!g.view.plane) return;
    i16 count = 0;
    auto& last = g.controls.experiment_last;
    last[0] = x;
    last[1] = y;
    if (valid_location(g.view.plane, x, y)) do_tool(g, x, y, reverse, input);
    redraw(g, count, input);
    // recon: myButton (src/ui/view_dialog_helpers.c)
    trace_audio(g, "snd_service_pending");
    // effect: rule input-and-controls
    for (const Point& next : held) {
        ++g.schedule.phase;
        if (next[0] != x || next[1] != y) {
            last[0] = x;
            last[1] = y;
            x = next[0];
            y = next[1];
            if (valid_location(g.view.plane, x, y)) do_tool(g, x, y, reverse, input);
        }
        if (g.controls.experimental_tool >= 5 && valid_location(g.view.plane, x, y)) {
            do_tool(g, x, y, reverse, input);
            g.controls.experiment_repeat ^= 1;
        }
        // effect: artifact redraw-clock
        count = (count + 1) & 0x3f;
        redraw(g, count, input);
        trace_audio(g, "snd_service_pending");
    }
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
