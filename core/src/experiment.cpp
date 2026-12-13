#include "simant/experiment.hpp"
#include "simant/ant_lists.hpp"
#include "simant/creatures.hpp"
#include "simant/digging.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/spider.hpp"
#include "simant/surface_ants.hpp"
#include "simant/world_generation.hpp"
#include "simant/table.hpp"

namespace simant::experiment {

// recon: SetExpTool (src/ui/editor_menus.c)
void set_tool(Simulation& g, i16 tool) {
    g.controls.experimental_tool = tool;
}

// recon: EditToolsMenu (src/ui/editor_menus.c)
// recon: MapToolsMenu (src/ui/minimap.c)
void enter(Simulation& g) {
    const auto& p = g.player;
    set_tool(g, g.controls.experimental_tool);
    g.type = game_type::experimental;
    clear_player_life(g, p.plane, p.x, p.y, p.type, p.direction);
    if (g.rules().reset_experiment_body) init_yellow_ant(g);
    g.player.mode = 2;
    identity::remove(g, identity::player, 0, Cause::edit);
    init_spider(g);
    g.on_experiment();
    effect(g, "myBeginSound", {2, 0, 0x7e});
}

// recon: EditToolsMenu (src/ui/editor_menus.c)
// recon: MapToolsMenu (src/ui/minimap.c)
void leave(Simulation& g, i16 plane) {
    const auto& p = g.player;
    g.type = game_type::quick;
    init_yellow_ant(g);
    if (plane == 1) set_player_life(g, p.plane, p.x, p.y, p.type, p.direction, 0xff);
    g.on_experiment();
    effect(g, "myBeginSong", {0x2afb, 0x7e});
    set_tool(g, 7);
}

// recon: MagnifyMenu (src/ui/editor_menus.c)
Inspection inspect(const Simulation& g, i16 x, i16 y, i16 plane) {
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

// recon: IsItWall (src/ui/experiment_tools.c)
static i16 is_wall(i16 value) {
    return value >= 0x60 && value <= 0x67 ? i16{1} : i16{0};
}

// recon: WallNeighbors (src/ui/experiment_tools.c)
static i16 wall_neighbors(const Simulation& g, i16 x, i16 y, i16 plane) {
    i16 n = is_wall(get_map(g, plane, x - 1, y));
    n = (n << 1) + is_wall(get_map(g, plane, x, y + 1));
    n = (n << 1) + is_wall(get_map(g, plane, x + 1, y));
    return (n << 1) + is_wall(get_map(g, plane, x, y - 1));
}

// recon: ConnectWall (src/ui/experiment_tools.c)
void connect_wall(Simulation& g, i16 x, i16 y) {
    constexpr auto shape = table<u8>({0x60, 0x64, 0x65, 0x66, 0x62, 0x61, 0x62, 0x61,
                                      0x63, 0x63, 0x60, 0x60, 0x67, 0x67, 0x67, 0x67});
    auto& tile = g.surface.terrain[x][y];
    if (is_wall(tile)) tile = shape[wall_neighbors(g, x, y, 1)];
}

// recon: ConnectAll (src/ui/experiment_tools.c)
void connect_all(Simulation& g, i16 x, i16 y) {
    connect_wall(g, x, y);
    if (valid_surface(x, y - 1)) connect_wall(g, x, y - 1);
    if (valid_surface(x + 1, y)) connect_wall(g, x + 1, y);
    if (valid_surface(x, y + 1)) connect_wall(g, x, y + 1);
    if (valid_surface(x - 1, y)) connect_wall(g, x - 1, y);
}

// recon: DropWall (src/ui/experiment_tools.c)
void wall(Simulation& g, i16 x, i16 y, i16 tx, i16 ty, bool remove) {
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
            effect(g, "myBeginSound", {10, g.rules().omit_tool_pitch ? 0 : (g.sim.below(10000) + 2000).raw(), 0x7e});
        }
        const i16 dir = get_dir(x, y, tx, ty);
        if (g.tables.dx9[dir]) x += g.tables.dx9[dir];
        else y += g.tables.dy9[dir];
        if (!dir) break;
    }
}

// recon: ClearLifeB (src/ui/experiment_tools.c)
// recon: ClearLifeR (src/ui/experiment_tools.c)
void clear_life(Simulation& game, Nest& nest, i16 x, i16 y) {
    auto& a = nest.ants;
    i16 i = a.end;
    while (i) {
        --i;
        if (a.type[i] && a.x[i] == x && a.y[i] == y) {
            a.type[i] = 0;
            identity::remove(game, identity::plane(game, nest), i, Cause::edit);
        }
    }
    life_destination(game, nest.life[x][y]) = 0;
}

// recon: FillDirtB (src/ui/experiment_tools.c)
// recon: FillDirtR (src/ui/experiment_tools.c)
void fill_dirt(Simulation& g, Nest& nest, i16 x, i16 y) {
    nest.terrain[x][y] = 0x2e;
    life_destination(g, nest.life[x][y]) = 0;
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
void dig(Simulation& g, i16 plane, i16 x, i16 y, i16 tx, i16 ty, bool reverse, StepTime time) {
    i16 fill = g.controls.experiment_subtypes[2];
    if (reverse) fill ^= 1;
    i16 dir;
    do {
        if (plane == 1) {
            if (!fill && dig_my_new_hole(g, x, y)) effect(g, "myBeginSound", {0x13, 0, 0x7e});
            else {
                effect(g, "myBeginSound", {1, 0, 0x7e});
                g.on_dig_refused(time, x, y, fill);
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
                if (nest.life[x][y]) clear_life(g, nest, x, y);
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
void add_ant(Simulation& g, i16 plane, i16 x, i16 y) {
    i16 type = g.sim.below(8) + 16;
    if (g.controls.experiment_subtypes[3] == 1) type += 0x80;
    if (plane == 1) {
        if (!is_clear_tile(g, plane, x, y)) return;
        add_surface_ant(g, x, y, type, 2, 0);
    } else if (plane == 2 || plane == 3) {
        if (!y) return;
        auto& nest = plane == 2 ? g.black.nest : g.red.nest;
        if (nest.terrain[x][y] >= 0x1c)
            dig_tile(g, plane == 2 ? Side::black : Side::red, x, y);
        const bool enemy = (type > 0x80) != (plane == 3);
        add_nest_ant(g, nest, x, y, type, enemy ? i16{7} : i16{2}, 0);
    }
    effect(g, "myBeginSound", {28, 0, 0x7e});
}

// recon: IncFoodHere (src/ui/experiment_tools.c)
i16 change_food(Simulation& g, i16 plane, i16 x, i16 y, bool remove) {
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
void add_food(Simulation& g, i16 plane, i16 x, i16 y, bool remove) {
    if (!g.controls.experiment_subtypes[4]) {
        if (change_food(g, plane, x, y, remove)) effect(g, "myBeginSound", {0x1d, 0, 0x7e});
    } else {
        effect(g, "myBeginSound", {0x20, 0, 0x7e});
        for (i16 i = 0; i < 20; ++i) {
            const i16 fx = g.sim.below(9) + x - 4;
            const i16 fy = g.sim.below(9) + y - 4;
            if (valid_location(plane, fx, fy)) change_food(g, plane, fx, fy, remove);
        }
    }
}

// recon: IsValidSLoc (src/ui/experiment_tools.c)
static bool scent_location(i16 x, i16 y) {
    return x >= 0 && x <= 63 && y >= 0 && y <= 31;
}

// recon: GetSM (src/ui/experiment_tools.c)
// recon: SetSM (src/ui/experiment_tools.c)
static ScentGrid* scent_map(Simulation& g) {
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
i16 get_sm(Simulation& g, i16 x, i16 y) {
    if (!scent_location(x, y)) return -1;
    auto* grid = scent_map(g);
    // stop: excluded GetSM.invalid-scent
    if (!grid) throw Fault("GetSM.invalid-scent: expected scent subtype 0..4");
    return (*grid)[x][y];
}

// recon: SetSM (src/ui/experiment_tools.c)
void set_sm(Simulation& g, i16 x, i16 y, i16 value) {
    if (!scent_location(x, y)) return;
    if (value > 255) value = 255;
    if (auto* grid = scent_map(g)) (*grid)[x][y] = value;
}

// recon: SmoothACell (src/ui/experiment_tools.c)
void smooth_cell(Simulation& g, i16 x, i16 y) {
    i16 v = get_sm(g, x, y - 1);
    v += get_sm(g, x + 1, y);
    v += get_sm(g, x, y + 1);
    v += get_sm(g, x - 1, y);
    set_sm(g, x, y, (v / 4 + get_sm(g, x, y)) / 2);
}

// recon: SmoothMany (src/ui/experiment_tools.c)
void smooth_many(Simulation& g, i16 x, i16 y) {
    smooth_cell(g, x, y);
    smooth_cell(g, x, y - 1);
    smooth_cell(g, x + 1, y);
    smooth_cell(g, x, y + 1);
    smooth_cell(g, x - 1, y);
    smooth_cell(g, x, y);
}

// recon: ExpIncSmell (src/ui/experiment_tools.c)
void scent(Simulation& g, i16 plane, i16 x, i16 y, bool decrease) {
    if (plane != 1) return;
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
void kill(Simulation& g, i16 plane, i16 x, i16 y) {
    const bool scatter = g.controls.experiment_subtypes[6] == 0;
    auto& index = g.ant_index;
    for (i16 i = 0; i < 8; ++i) {
        i16 kx = x, ky = y;
        if (scatter) {
            kx = g.sim.below(9) + x - 4;
            ky = g.sim.below(9) + y - 4;
            // effect: artifact in-step-sound-rng
            effect(g, "myBeginSound", {9, g.rules().omit_tool_pitch ? 0 : (g.sim.below(1000) + 0x278f).raw(), 0x7e});
        } else effect(g, "myBeginSound", {9, 0, 0x7e});
        if (!valid_location(plane, kx, ky)) continue;
        if (plane == 1) {
            auto& a = g.surface;
            if (a.life[kx][ky]) {
                index = find_surface_ant(g, kx, ky);
                if (index >= 0) {
                    dead_ant_here(g, kx, ky, a.ants.type[index] & 0x80);
                    a.ants.type[index] = 0;
                    identity::remove(g, plane, index, Cause::edit);
                    life_destination(g, a.life[kx][ky]) = 0;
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
                    identity::remove(g, plane, index, Cause::edit);
                    life_destination(g, life) = 0;
                }
            }
        }
    }
}

// recon: DoTool (src/ui/experiment_tools.c)
void do_tool(Simulation& g, i16 plane, i16 x, i16 y, bool reverse, StepInput input) {
    const auto& last = g.controls.experiment_last;
    switch (g.controls.experimental_tool.raw()) {
    case 0:
        if (get_life(g, plane, x, y)) g.on_inspect(input, plane, x, y);
        break;
    case 1:
        if (plane == 1) wall(g, last[0], last[1], x, y, reverse);
        break;
    case 2: dig(g, plane, last[0], last[1], x, y, reverse, input.time); break;
    case 3: add_ant(g, plane, x, y); break;
    case 4: add_food(g, plane, x, y, reverse); break;
    case 5: scent(g, plane, x, y, reverse); break;
    case 6: kill(g, plane, x, y); break;
    }
}

// recon: processExp (src/ui/experiment_tools.c)
void process(Simulation& g, i16 plane, i16 x, i16 y, std::span<const Point> held, bool reverse, StepInput input) {
    if (!plane) return;
    i16 count = 0;
    auto& last = g.controls.experiment_last;
    last[0] = x;
    last[1] = y;
    if (valid_location(plane, x, y)) do_tool(g, plane, x, y, reverse, input);
    g.on_tool_applied(input, count);
    // effect: rule input-and-controls
    for (const Point& next : held) {
        g.on_tool_sample();
        if (next[0] != x || next[1] != y) {
            last[0] = x;
            last[1] = y;
            x = next[0];
            y = next[1];
            if (valid_location(plane, x, y)) do_tool(g, plane, x, y, reverse, input);
        }
        if (g.controls.experimental_tool >= 5 && valid_location(plane, x, y)) {
            do_tool(g, plane, x, y, reverse, input);
            g.controls.experiment_repeat ^= 1;
        }
        // effect: artifact redraw-clock
        count = (count + 1) & 0x3f;
        g.on_tool_applied(input, count);
    }
}

// recon: DoExpMenu (src/ui/experiment_menu.c)
static void validate_subtype(i16 tool, i16 subtype) {
    if (tool == 5 && (subtype < 0 || subtype > 4))
        // stop: excluded GetSM.invalid-scent
        throw Fault("GetSM.invalid-scent: expected scent subtype 0..4");
    if (tool < 1 || tool > 6 || (tool != 5 && (subtype < 0 || subtype > 1)))
        // stop: invalid
        throw Fault("DoExpMenu: invalid submenu choice");
}

// recon: DoExpMenu (src/ui/experiment_menu.c)
void set_subtype(Simulation& g, i16 tool, i16 subtype) {
    validate_subtype(tool, subtype);
    g.on_tool_choice();
    g.controls.experiment_subtypes[tool] = subtype;
}

}  // namespace simant::experiment
