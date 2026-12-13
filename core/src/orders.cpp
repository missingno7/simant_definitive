#include "simant/orders.hpp"
#include "simant/life_tiles.hpp"
#include "simant/strategy.hpp"
#include "simant/surface_ants.hpp"

namespace simant {

// recon: YellowCommandKey (src/ui/yellow_commands.c)
bool stop_player(Simulation& g) {
    identity::Watch record{g, identity::player, 0, Cause::none};
    const auto& p = g.player;
    auto& s = g.creatures.spider;
    if (p.mode == 0) {
        if (!p.move) return true;
        reset_yellow_vars(g, p.plane, p.x, p.y);
    } else if (p.mode == 1) {
        if (s.user_x != p.x || s.user_y != p.y) {
            s.user_x = p.x;
            s.user_y = p.y;
            s.mode = 0;
        } else return true;
    }
    return false;
}

// recon: DoHealthSetY (src/ui/editor_menus.c)
// recon: DoWarnSetB (src/ui/editor_menus.c)
void set_health_warning(Simulation& g, bool colony, i16 percent) {
    (colony ? g.warn_black_health : g.player.warn_health) = percent;
}

// recon: processSpider (src/ui/yellow_commands.c)
void process_spider(Simulation& g, i16 x, i16 y, i16 mode) {
    identity::Watch record{g, identity::spider, 0, Cause::none};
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
TileAction tile_action(const Simulation& g, i16 plane, i16 x, i16 y) {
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

// recon: SetGoalsY (src/ui/yellow_commands.c)
static void set_goals(Player& p, i16 plane, i16 x, i16 y) {
    constexpr i16 surface = 1;
    p.goal_plane = plane ? plane : surface;
    p.goal_x = x;
    p.goal_y = y;
    p.crazy_count = -2;
    if (plane >= 2 && y < 2) {
        if (x <= 0) p.goal_x = 1;
        else if (x >= 63) p.goal_x = 62;
    }
}

// recon: processEdit (src/ui/yellow_commands.c)
bool order_player(Simulation& g, i16 plane, i16 x, i16 y, bool action, StepInput input) {
    identity::Watch record{g, identity::player, 0, Cause::none};
    auto& p = g.player;
    p.died = 0;
    constexpr i16 surface = 1;
    if (g.controls.tool == game_tool::life_transfer) {
        exchange_lives(g, plane ? plane : surface, x, y, input);
        return false;
    }
    if (g.controls.tool == game_tool::spider_target) {
        if (plane <= 1 && p.mode == 1) process_spider(g, x, y, action ? i16{1} : i16{0});
        return false;
    }
    if (g.controls.tool != game_tool::normal) return false;
    if (!action && is_player_at(g, p.plane, x, y) == 1)
        return get_life(g, p.plane, x, y) != 0xfe;
    if (plane > 1 && p.mode) return false;
    if (p.mode == 1) {
        process_spider(g, x, y, action ? i16{1} : i16{0});
        return false;
    }
    TileAction goal{0};
    if (action && !p.mode) goal = tile_action(g, plane, x, y);
    else if (action) goal.command = 1;
    if (goal.life >= 0) {
        p.target_index = goal.target;
        if (p.target_index < 0) return false;
        p.command = goal.command;
        p.target_life = goal.life;
        p.target_plane = plane ? plane : surface;
        p.target_x = x;
        p.target_y = y;
    } else p.command = goal.command;
    set_goals(p, plane, x, y);
    p.move = 1;
    return false;
}

// recon: YellowCommand (src/ui/yellow_commands.c)
void order_recruit(Simulation& g, i16 count) {
    if (g.reject_yellow_command()) return;
    if (count != 5 && count != 10 && count != 1000)
        // stop: invalid
        throw Fault("YellowCommand: recruit count must be 5, 10 or 1000");
    effect(g, "myBeginSong", {count == 5 ? 0x2b05 : count == 10 ? 0x2b06 : 0x2b07, 0x7e});
    recruit(g, count);
}

// recon: YellowCommand (src/ui/yellow_commands.c)
void order_release(Simulation& g, i16 all) {
    if (g.reject_yellow_command()) return;
    effect(g, "myBeginSong", {all ? 0x2b09 : 0x2b08, 0x7e});
    unrecruit(g, all);
}

// recon: YellowCommand (src/ui/yellow_commands.c)
void queen_drop_or_lift(Simulation& g, StepInput input) {
    if (g.reject_yellow_command()) return;
    const auto& p = g.player;
    if (p.plane != 1 || try_player_drop_or_lift(g, p.plane, p.x, p.y, input) == -1)
        effect(g, "myBeginSound", {1, 0, 0x7e});
}

// recon: YellowCommand (src/ui/yellow_commands.c)
void queen_become_worker(Simulation& g, StepInput input) {
    if (g.reject_yellow_command()) return;
    const auto& p = g.player;
    if (p.plane == 2 && p.y >= 3) {
        g.on_body_transition(true);
        yellow_birth(g, p.plane, p.x + g.tables.dx[p.direction ^ 4] * 2,
                     p.y + g.tables.dy[p.direction ^ 4] * 2, 0x10, 1, input);
    } else effect(g, "myBeginSound", {1, 0, 0x7e});
}

// recon: YellowCommand (src/ui/yellow_commands.c)
void toggle_spider(Simulation& g, bool hunt) {
    if (g.reject_yellow_command()) return;
    auto& s = g.creatures.spider;
    const i16 command = hunt ? i16{7} : i16{8};
    if (s.command == command) {
        s.command = 0;
        effect(g, "myBeginSound", {2, 0x56ee, 0x7e});
    } else {
        s.command = command;
        if (command == 7) effect(g, "myBeginSound", {2, 0x2b77, 0x7e});
        else effect(g, "myBeginSound", {0x29, 0, 0x7e});
    }
}

}  // namespace simant
