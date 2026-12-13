#include "simant/yellow_ant.hpp"
#include "simant/black_nest.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/pheromones.hpp"
#include "simant/red_nest.hpp"
#include "simant/surface_ants.hpp"

namespace simant {

// recon: DoAntMoveY (src/simulation/yellow_ant.c)
void do_ant_move_y(Game& g, ActionInput& input) {
    auto& p = g.player;
    i16 x;
    i16 result;
    i16 ty;
    i16 tattr;
    i16 tx;
    i16 tdir;
    i16 tstate;
    i16 y;
    i16 d;
    i16 dx;
    i16 dy;
    i16 tile;
    i16 oldplane;
    if (p.move == 0) return;
    result = 0;
    // The target matches on the high nibble, including colony, only.
    if (p.command >= 3) {
        if (get_ant_index(g, p.target_plane, p.target_index, tx, ty, tattr, tstate, tdir) == 0 ||
            ((p.target_life ^ tattr) & 0xf0) != 0) {
            result = -2;
            goto done;
        }
        if (p.plane == p.target_plane) {
            dx = absolute(p.x - tx);
            dy = absolute(p.y - ty);
            if (dx <= 1 && dy <= 1) {
                d = get_dir(p.x, p.y, tx, ty) - 1;
                if (d >= 0) p.direction = d;
                edit_update_draw(g, input.edit);
                goto moved;
            }
        }
        p.target_x = tx;
        p.goal_x = p.target_x;
        p.target_y = ty;
        p.goal_y = p.target_y;
    }
    if (p.command == 1 && p.goal_plane == p.plane) {
        d = get_dir(p.x, p.y, p.goal_x, p.goal_y);
        x = g.tables.dx9[d] + p.x;
        y = g.tables.dy9[d] + p.y;
        if (x < 0 || x > 0x7f) x = p.x;
        if (y < 0 || y > 0x3f) y = p.y;
        if (p.goal_x == x && p.goal_y == y) {
            if ((result = try_player_drop_or_lift(g, p.plane, x, y, input)) != 0) {
                result = (result == 1) ? i16{-1} : i16{-2};
                goto done;
            }
        }
    }
    d = get_my_dir(g, p.plane, p.x, p.y, p.goal_plane, p.goal_x, p.goal_y);
    if (d < 0) {
        result = d;
        goto done;
    }
    x = g.tables.dx[d] + p.x;
    y = g.tables.dy[d] + p.y;
    p.last_x = p.x;
    p.last_y = p.y;
    move_player_life(g, p.plane, x, y, p.type, d);
    p.steps++;
    if (p.plane == 1) {
        if (p.scent > 0 && (p.type == 0x18 || p.type == 0x38)) {
            if (p.color == 0)
                jam_scent(g, Scent::black_trail, p.x, p.y, p.scent);
            else
                jam_scent(g, Scent::red_trail, p.x, p.y, p.scent);
            if (p.scent > 10) p.scent--;
        }
        if (p.drop_alarm != 0) alarm_here(g, p.x, p.y, 50);
    } else if (p.plane == 2)
        fix_exit_map(g, g.black.nest, p.x, p.y);
    else
        fix_exit_map(g, g.red.nest, p.x, p.y);
    if (p.steps & 1) {
        if (p.type == 0x40 && p.nest_started == 0 && g.black.health > 0 &&
            g.controls.always_healthy == 0)
            g.black.health--;
        set_player_health(g, p.health - 1);
    }
    if (p.plane == 1) {
        if (is_surface_hole(g, p.x, p.y) == 0) goto done;
        if (p.goal_plane > 1 || (p.goal_plane == p.plane && p.goal_x == p.x && p.goal_y == p.y)) {
            edit_and_map_update_draw(g, input.edit);
            oldplane = p.plane;
            enter_nest(g, input.edit);
            if (p.goal_plane != oldplane || p.goal_x != x || p.goal_y != y ||
                p.plane == g.view.plane)
                goto done;
            if (g.controls.autotrack == 0) goto_my_ant(g, input.edit);
            goto moved;
        }
        goto done;
    }
    if (p.y == 0) {
        edit_and_map_update_draw(g, input.edit);
        oldplane = p.plane;
        exit_nest(g, input.edit);
        if (p.goal_plane != oldplane || p.goal_x != x || p.goal_y != y || p.plane == g.view.plane)
            goto done;
        if (g.controls.autotrack == 0) goto_my_ant(g, input.edit);
        goto moved;
    }
    if (get_map(g, p.plane, p.goal_x, p.goal_y) != 0x14) goto done;
    if (p.type == 0x60 || p.goal_x != p.x || p.goal_y != p.y) goto done;
    clear_player_life(g, p.plane, p.x, p.y, p.type, p.direction);
    if (p.plane == 2)
        p.plane = 3;
    else
        p.plane = 2;
    set_player_life(g, p.plane, p.x, p.y, p.type, p.direction, 0xff);
    effect(g, "myBeginSound", {1, 0, 0x7e});
    goto_my_ant(g, input.edit);
    if (p.plane == 3) {
        // sink: native
        if (g.effects) effect(g, "EditMessage", {EffectArg("WindPromptStrs", 4), 360, 0});
        else timed_message(g, message_token(g.view.prompts, 4), 360, 0, input.edit);
    }
moved:
    result = -1;
done:
    if (g.controls.autotrack != 0) goto_my_ant(g, input.edit);
    if (result == 0 && p.goal_plane == p.plane && p.goal_x == p.x && p.goal_y == p.y &&
        p.command == 0)
        result = -1;
    if (result == 0) return;
    if (result == -2) {
        effect(g, "myBeginSound", {1, 0, 0x7e});
        goto_my_ant(g, input.edit);
    } else if (p.command == 3) {
        p.started_fight = 1;
        yellow_fight(g, p.target_plane, p.target_index, input);
        p.started_fight = 0;
    } else if (p.command == 4) {
        d = get_dir(tx, ty, p.x, p.y) - 1;
        if (d >= 0 && (tattr & 0x70) != 0x60) {
            tattr = (tattr & 0xf8) | d;
            set_ant_index(g, p.plane, p.target_index, tx, ty, tattr, tstate, tdir);
            set_life(g, p.plane, tx, ty, tattr);
            edit_update_draw(g, input.edit);
        }
        eat_player_food(g, 1, input);
    }
    reset_yellow_vars(g, p.plane, p.x, p.y);
    if (g.surface.terrain_set != 0 && p.plane == 1) {
        tile = g.surface.terrain[p.x][p.y];
        if (tile == 0x76 || tile == 0x78) yellow_death(g, 10, input);
    }
}

// recon: DoAntSimY (src/simulation/yellow_ant.c)
void do_ant_sim_y(Game& g, ActionInput& input) {
    auto& p = g.player;
    i16 newy, newx;
    i16 mapval;
    i16 bx;
    if (p.mode != 0) return;
    set_player_life(g, p.plane, p.x, p.y, p.type, p.direction, 0xff);
    if (!(u8(g.clocks.cycle) & 0x3f)) set_player_health(g, p.health - 1);
    if (p.plane >= 2) {
        mapval = get_map(g, p.plane, p.x, p.y);
        if (mapval >= 0x4e) set_player_health(g, p.health - 1);
    }
    if (p.type == 0x60 && p.plane > 1 && !(u8(g.clocks.cycle) & 0xf)) {
        bx = p.direction ^ 4;
        newx = p.x + 2 * g.tables.dx[bx];
        newy = p.y + 2 * g.tables.dy[bx];
        if (in_nest_bounds(newx, newy)) {
            if (g.sim.rand128() <= p.health) {
                if (p.color == 0) {
                    place_egg(g, Side::black, newx, newy, 1);
                    dec_eat_b(g);
                } else {
                    place_egg(g, Side::red, newx, newy, 1);
                    dec_eat_r(g);
                }
                set_player_health(g, p.health - 5);
            }
        }
    }
    if (p.health <= 0) {
        if (++p.health_countdown >= 100) {
            if (p.plane >= 2 && mapval >= 0x4e)
                yellow_death(g, 7, input);
            else
                yellow_death(g, 8, input);
        }
    }
}

// recon: EnterNest (src/simulation/yellow_ant.c)
void enter_nest(Game& g, EditInput& edit) {
    auto& p = g.player;
    try_ant_theme(g, edit);
    if (p.drop_alarm != 0) set_alarm_drop_state(g, 0, 1);
    clear_player_life(g, p.plane, p.x, p.y, p.type, p.direction);
    if (p.x > 0x40)
        p.plane = 3;
    else
        p.plane = 2;
    p.x = p.y;
    if (p.type == 0x60)
        p.y = 2;
    else
        p.y = 1;
    p.direction = 4;
    dig_my_tile(g, p.plane, p.x, p.y);
    set_player_life(g, p.plane, p.x, p.y, p.type, p.direction, 0xff);
}

// recon: ExitNest (src/simulation/yellow_ant.c)
void exit_nest(Game& g, EditInput& edit) {
    auto& p = g.player;
    i16 step;
    i16 nx;
    i16 ny;
    i16 dir;
    i16 i;
    i16 d;
    try_ant_theme(g, edit);
    set_player_life(g, p.plane, p.x, p.y, p.type, p.direction, 0);
    p.y = p.x & 0x3f;
    if (p.plane == 2) {
        if (g.black.nest.holes[p.y] == 0) make_new_hole(g, Side::black, p.x);
        p.x = g.black.nest.holes[p.y];
    } else {
        if (g.red.nest.holes[p.y] == 0) make_new_hole(g, Side::red, p.x);
        p.x = g.red.nest.holes[p.y];
    }
    step = (p.type == 0x60) ? i16{2} : i16{1};
    if (p.goal_plane == 1) {
        d = get_dir(p.x, p.y, p.goal_x, p.goal_y);
        if (d > 0) d--;
    } else if (p.plane == p.goal_plane) {
        if (p.x < 0x40)
            d = 2;
        else
            d = 6;
    } else {
        d = get_my_dir(g, 1, p.x, p.y, p.goal_plane, p.goal_x, p.goal_y);
        if (d < 0) d = g.sim.rand8();
    }
    i = 0;
    dir = d;
    for (; i < 8; i++) {
        d = (g.tables.search_dirs[i] + dir) & 7;
        nx = g.tables.dx[d] * step + p.x;
        ny = g.tables.dy[d] * step + p.y;
        if (is_not_obstacle(g, 1, nx, ny)) {
            p.x = nx;
            p.y = ny;
            p.direction = d;
            break;
        }
    }
    if (i == 8) {
        p.direction = dir;
        p.x = (p.x + step) & 0x7f;
    }
    p.plane = 1;
    set_player_life(g, p.plane, p.x, p.y, p.type, p.direction, 0xff);
}

// recon: GetMyDis (src/simulation/yellow_ant.c)
i16 get_my_dis(const Game& g, i16 p1, i16 x1, i16 y1, i16 p2, i16 x2, i16 y2) {
    auto& black = g.black.nest;
    auto& red = g.red.nest;
    // Surface to red uses the black exit in DOS.
    if (p2 == p1) return get_dis(x1, y1, x2, y2);
    if (p1 == 1 && p2 > p1) {
        if (p2 == 2)
            return get_dis(x1, y1, black.last_hole[0], black.last_hole[1]) +
                   get_dis(black.last_exit[0], black.last_exit[1], x2, y2);
        return get_dis(x1, y1, red.last_hole[0], red.last_hole[1]) +
               get_dis(black.last_exit[0], black.last_exit[1], x2, y2);
    }
    if (p2 == 1) {
        if (p1 == 2)
            return get_dis(x1, y1, black.last_exit[0], black.last_exit[1]) +
                   get_dis(black.last_hole[0], black.last_hole[1], x2, y2);
        return get_dis(x1, y1, red.last_exit[0], red.last_exit[1]) +
               get_dis(red.last_hole[0], red.last_hole[1], x2, y2);
    }
    if (p1 == 2)
        return get_dis(x1, y1, black.last_exit[0], black.last_exit[1]) +
               get_dis(black.last_hole[0], black.last_hole[1], red.last_hole[0], red.last_hole[1]) +
               get_dis(red.last_exit[0], red.last_exit[1], x2, y2);
    return get_dis(x1, y1, red.last_exit[0], red.last_exit[1]) +
           get_dis(red.last_hole[0], red.last_hole[1], black.last_hole[0], black.last_hole[1]) +
           get_dis(black.last_exit[0], black.last_exit[1], x2, y2);
}

// recon: GetMyBestDirs (src/simulation/yellow_ant.c)
i16 get_my_best_dirs(const Game& g, i16 plane, i16 x, i16 y, i16 a, i16 b) {
    auto& p = g.player;
    i16 best;
    i16 fallback;
    i16 flag;
    i16 threshold;
    i16 dir;
    i16 nx;
    i16 ny;
    i16 dis;
    best = -1;
    threshold = get_dis(x, y, a, b);
    if (threshold > 0) {
        fallback = -2;
        flag = (p.command == 2) ? i16{1} : i16{0};
        for (dir = 0; dir < 8; dir++) {
            nx = g.tables.dx[dir] + x;
            ny = g.tables.dy[dir] + y;
            if (tile_can_be_moved_on(g, plane, nx, ny, p.goal_plane, p.goal_x, p.goal_y, flag) !=
                0) {
                dis = get_dis(nx, ny, a, b);
                if (dis < threshold) {
                    if (get_life(g, plane, nx, ny) > 0 || is_clear_tile(g, plane, nx, ny) == 0)
                        fallback = dir;
                    else
                        best = dir;
                    threshold = dis;
                }
            }
        }
        if (best < 0) best = fallback;
    }
    return best;
}

// recon: GetMyRandDirs (src/simulation/yellow_ant.c)
i16 get_my_rand_dirs(const Game& g, i16& rot, i16& dir, i16 plane, i16 x, i16 y, i16 a, i16 b) {
    auto& p = g.player;
    i16 flag;
    i16 right;
    i16 left;
    i16 result;
    i16 threshold;
    Array<i8, 8> ok;
    i16 i;
    i16 nx;
    i16 ny;
    result = -1;
    threshold = get_dis(x, y, a, b);
    if (threshold > 0) {
        result = -2;
        flag = (p.command == 2) ? i16{1} : i16{0};
        for (right = 0; right < 8; right++) {
            nx = g.tables.dx[right] + x;
            ny = g.tables.dy[right] + y;
            if ((nx != p.last_x || ny != p.last_y) &&
                tile_can_be_moved_on(g, plane, nx, ny, p.goal_plane, p.goal_x, p.goal_y, flag)) {
                result = right;
                ok[right] = 1;
            } else
                ok[right] = 0;
        }
        if (result >= 0) {
            result = -1;
            left = right = dir;
            if (rot == 0) {
                for (i = 0; i < 8; i++) {
                    if (ok[right]) {
                        result = right;
                        dir = get_dir(x, y, a, b) - 1;
                        rot = 1;
                        break;
                    }
                    if (ok[left]) {
                        result = left;
                        dir = get_dir(x, y, a, b) - 1;
                        rot = -1;
                        break;
                    }
                    right = (right + 1) & 7;
                    left = (left - 1) & 7;
                }
            } else {
                for (i = 0; i < 8; i++) {
                    if (rot > 0) {
                        if (ok[right]) {
                            result = right;
                            if (i16(get_dis(g.tables.dx[right] + x, g.tables.dy[right] + y, a, b)) <=
                                threshold) {
                                dir = get_dir(x, y, a, b) - 1;
                                rot = 0;
                            }
                            break;
                        }
                    } else if (ok[left]) {
                        result = left;
                        if (i16(get_dis(g.tables.dx[left] + x, g.tables.dy[left] + y, a, b)) <=
                            threshold) {
                            dir = get_dir(x, y, a, b) - 1;
                            rot = 0;
                        }
                        break;
                    }
                    right = (right + 1) & 7;
                    left = (left - 1) & 7;
                }
            }
        }
    }
    return result;
}

// recon: CheckMyBestDirs (src/simulation/yellow_ant.c)
i16 check_my_best_dirs(const Game& g, i16& steps, i16 plane, i16 x, i16 y, i16 a, i16 b) {
    i16 nx;
    i16 ny;
    i16 count;
    i16 dir;
    count = 0;
    dir = get_my_best_dirs(g, plane, x, y, a, b);
    if (dir >= 0) {
        nx = g.tables.dx[dir] + x;
        ny = g.tables.dy[dir] + y;
        while (dir >= 0 && count < 0x40) {
            dir = get_my_best_dirs(g, plane, nx, ny, a, b);
            if (dir >= 0) {
                nx += g.tables.dx[dir];
                ny += g.tables.dy[dir];
            }
            count++;
        }
    }
    steps = count;
    if (dir >= 0) dir = -1;
    return dir;
}

// recon: GetMyNextRandDirs (src/simulation/yellow_ant.c)
i16 get_my_next_rand_dirs(Game& g, i16 plane, i16 x, i16 y, i16 a, i16 b) {
    auto& p = g.player;
    i16 dir;
    i16 steps;
    if (check_my_best_dirs(g, steps, plane, x, y, a, b) == -2)
        dir = get_my_rand_dirs(g, p.crazy_rotation, p.crazy_direction, plane, x, y, a, b);
    else {
        p.crazy_count = -1;
        dir = get_my_best_dirs(g, plane, x, y, a, b);
    }
    return dir;
}

// recon: GetMyInitialRandDir (src/simulation/yellow_ant.c)
i16 get_my_initial_rand_dir(Game& g, i16&, i16&, i16 plane, i16 x, i16 y, i16 a, i16 b) {
    auto& p = g.player;
    p.crazy_direction = get_dir(x, y, a, b) - 1;
    p.crazy_count = 0x10;
    p.crazy_rotation = 0;
    // The DOS epilogue leaves this result in AX. Both input pointers are unused.
    return get_my_rand_dirs(g, p.crazy_rotation, p.crazy_direction, plane, x, y, a, b);
}

// recon: GetMyBestDir (src/simulation/yellow_ant.c)
i16 get_my_best_dir(Game& g, i16 plane, i16 x, i16 y, i16 a, i16 b) {
    auto& p = g.player;
    i16 dir;
    if (p.crazy_count < 0) {
        dir = get_my_best_dirs(g, plane, x, y, a, b);
        if (dir == -2 && p.crazy_count == -2)
            dir =
                get_my_initial_rand_dir(g, p.crazy_rotation, p.crazy_direction, plane, x, y, a, b);
    } else {
        dir = get_my_next_rand_dirs(g, plane, x, y, a, b);
        p.crazy_count--;
    }
    return dir;
}

// recon: GetMyDir (src/simulation/yellow_ant.c)
i16 get_my_dir(Game& g, i16 p1, i16 x1, i16 y1, i16 p2, i16 x2, i16 y2) {
    auto& black = g.black.nest;
    auto& red = g.red.nest;
    i16 r;
    if (p1 <= 1) {
        if (p2 <= 1)
            r = get_my_best_dir(g, p1, x1, y1, x2, y2);
        else if (p2 == 2)
            r = get_my_best_dir(g, p1, x1, y1, black.last_hole[0], black.last_hole[1]);
        else
            r = get_my_best_dir(g, p1, x1, y1, red.last_hole[0], red.last_hole[1]);
    } else if (p2 == p1)
        r = get_my_best_dir(g, p1, x1, y1, x2, y2);
    else if (p1 == 2)
        r = get_my_best_dir(g, p1, x1, y1, black.last_exit[0], black.last_exit[1]);
    else
        r = get_my_best_dir(g, p1, x1, y1, red.last_exit[0], red.last_exit[1]);
    return r;
}

// recon: AnimYellowFight (src/simulation/yellow_ant.c)
void anim_yellow_fight(Game& g, i16 plane, i16 x, i16 y, i16 dir, i16 type, i16 kind,
                       ActionInput& input) {
    // sink: native
    if (g.effects) return effect(g, "AnimYellowFight", {plane, x, y, dir, type, kind});
    auto& p = g.player;
    set_player_life(g, p.plane, p.x, p.y, p.type, p.direction, 0xff);
    edit_update_draw(g, input.edit);
    const i16 saved_type = p.type;
    // A session always uses the reference launch's first-frame cut for
    // predator deaths. Isolated DOS probes also exercise the longer path.
    // effect: artifact yellow-fight-animation
    const bool cut = input.edit.clock || g.controls.music;
    i16 count;
    if (kind == 0)
        count = 6;
    else if (input.front == Window::edit)
        count = cut ? i16{64} : i16{32};
    else
        count = 8;
    i16 tile;
    if (kind == 10) {
        tile = g.surface.terrain[x][y];
        count = 32;
    }
    i16 n = 3;
    i32 t = mac_tick(input.edit);
    for (i16 i = 0; i < count; ++i) {
        while (mac_tick(input.edit) <= t) {
            if (input.edit.clock) input.edit.clock->advance();
        } // myDelay(1)
        t = mac_tick(input.edit) + 6;
        effect(g, "snd_yellow_ant_hook_noop");
        // effect: artifact yellow-fight-animation
        if (!kind && g.sim.rand2()) effect(g, "myBeginSound", {37, 0x32c8, 0x7e});
        if (kind == 10) {
            effect(g, "myBeginSound", {49, 0x55f0, 0x7f});
            // effect: artifact yellow-fight-animation
            g.surface.terrain[x][y] = g.sim.rand2() ? tile - 3 : tile;
        }
        if (kind != 0 && kind < 10 && cut) {
            if (input.edit.clock) {
                trace_audio(g, "mySongIsDone");
                break;
            }
            if (isolated_song_done(g, input)) break;
        }
        if (kind == 2) {
            // effect: rule yellow-fight-animation
            set_map(g, plane, x, y, n + 0x38);
            if (n < 5)
                ++n;
            else if (n > 3)
                --n;
        }
        // effect: rule yellow-fight-animation
        // effect: artifact yellow-fight-animation
        move_player_life(g, plane, x, y, type, g.sim.rand8());
        edit_update_draw(g, input.edit);
    }
    if (kind == 10) g.surface.terrain[x][y] = tile;
    clear_player_life(g, plane, x, y, type, p.direction);
    p.plane = plane;
    p.x = x;
    p.y = y;
    p.type = saved_type;
    p.direction = dir;
}

// recon: AnimYellowInsane (src/simulation/yellow_ant.c)
void anim_yellow_insane(Game& g, i16 plane, i16 x, i16 y, i16 dir, i16 type, ActionInput& input) {
    // sink: native
    if (g.effects) return effect(g, "AnimYellowInsane", {plane, x, y, dir, type});
    auto& p = g.player;
    // WinPrintf
    set_player_life(g, p.plane, p.x, p.y, p.type, p.direction, 0xff);
    edit_update_draw(g, input.edit);
    const i16 sx = x, sy = y, saved_type = p.type;
    const i16 count = input.front == Window::edit ? i16{32} : i16{8};
    i32 t = mac_tick(input.edit);
    for (i16 i = 0; i < count; ++i) {
        while (mac_tick(input.edit) <= t) {
            if (input.edit.clock) input.edit.clock->advance();
        } // myDelay(1)
        t = mac_tick(input.edit) + 3;
        effect(g, "snd_yellow_ant_hook_noop");
        i16 d;
        if (i16(get_dis(x, y, sx, sy)) == 0 && count - i - 1 != 0) {
            // effect: artifact yellow-insane-animation
            const i16 gy = g.runtime.below(7) + y - 3; // DOS evaluates y first.
            d = get_best_dir(g, plane, x, y, g.runtime.below(7) + x - 3, gy);
        } else {
            d = get_best_dir(g, plane, x, y, sx, sy);
        }
        if (d >= 0) {
            x += g.tables.dx[d];
            y += g.tables.dy[d];
        } else {
            // effect: artifact yellow-insane-animation
            d = g.sim.rand8();
        }
        // effect: rule yellow-insane-animation
        move_player_life(g, plane, x, y, type, d);
        // WinPrintf
        edit_update_draw(g, input.edit);
    }
    clear_player_life(g, plane, x, y, type, p.direction);
    p.plane = plane;
    p.x = sx;
    p.y = sy;
    p.type = saved_type;
    p.direction = dir;
    // WinPrintf
}

// recon: YellowFight (src/simulation/yellow_ant.c)
void yellow_fight(Game& g, i16 list, i16 index, ActionInput& input) {
    auto& p = g.player;
    auto fight = [&](auto& ants) {
        const auto& x = ants.x[index];
        const auto& y = ants.y[index];
        auto& life = ants.type[index];
        clear_life(g, list, x, y, life);
        const i16 type = get_winner(g, p.type, life);
        if (p.type != type) goto_my_ant(g, input.edit);
        anim_yellow_fight(g, p.plane, p.x, p.y, p.direction, 0x70, 0, input);
        if (p.type == type) {
            set_player_life(g, p.plane, p.x, p.y, p.type, p.direction, 0xff);
            if (list <= 1) dead_ant_here(g, x, y, life & 0x80);
            life = 0;
            if (list <= 1) g.surface.displaced[index] = {};
            if (p.command == 3 && p.plane == p.target_plane && p.target_index == index)
                reset_yellow_vars(g, p.plane, p.x, p.y);
        } else {
            set_life(g, list, x, y, life);
            if (list <= 1) dead_ant_here(g, p.x, p.y, p.color);
            yellow_death(g, 0, input);
        }
    };
    if (list <= 1)
        fight(g.surface.ants);
    else if (list == 2)
        fight(g.black.nest.ants);
    else
        fight(g.red.nest.ants);
}

}  // namespace simant
