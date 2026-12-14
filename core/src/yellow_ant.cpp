#include "simant/table.hpp"
#include "simant/world.hpp"
#include "simant/yard.hpp"
#include "simant/yellow_ant.hpp"
#include "simant/strategy.hpp"
#include "simant/world_generation.hpp"
#include "simant/black_nest.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/pheromones.hpp"
#include "simant/red_nest.hpp"
#include "simant/surface_ants.hpp"

namespace simant {

// recon: DoAntMoveY (src/simulation/yellow_ant.c)
void do_ant_move_y(Simulation& g) {
    identity::Watch record{g, identity::player, 0, Cause::none};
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
    auto outcome = OrderOutcome::completed;
    result = 0;
    // The target matches on the high nibble, including colony, only.
    if (p.command >= 3) {
        if (get_ant_index(g, p.target_plane, p.target_index, tx, ty, tattr, tstate, tdir) == 0 || !tattr ||
            ((p.target_life ^ tattr) & 0xf0) != 0) {
            outcome = OrderOutcome::target_gone;
            result = -2;
            goto done;
        }
        if (p.plane == p.target_plane) {
            dx = absolute(p.x - tx);
            dy = absolute(p.y - ty);
            if (dx <= 1 && dy <= 1) {
                d = get_dir(p.x, p.y, tx, ty) - 1;
                if (d >= 0) p.direction = d;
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
            if ((result = try_player_drop_or_lift(g, p.plane, x, y)) != 0) {
                if (result != 1) outcome = OrderOutcome::refused;
                result = (result == 1) ? i16{-1} : i16{-2};
                goto done;
            }
            // An empty entrance can still complete the crossing below.
            outcome = OrderOutcome::target_gone;
        }
    }
    d = get_my_dir(g, p.plane, p.x, p.y, p.goal_plane, p.goal_x, p.goal_y);
    if (d < 0) {
        if (d == -2) outcome = OrderOutcome::blocked;
        else if (p.command == 1) outcome = OrderOutcome::target_gone;
        result = d;
        goto done;
    }
    x = g.tables.dx[d] + p.x;
    y = g.tables.dy[d] + p.y;
    p.last_x = p.x;
    p.last_y = p.y;
    move_player_life(g, p.plane, x, y, p.type, d);
    identity::refresh(g, identity::player);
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
            oldplane = p.plane;
            enter_nest(g);
            // Crossing completes an order to this entrance on the departing plane.
            if (p.goal_plane != oldplane || p.goal_x != x || p.goal_y != y) goto done;
            goto moved;
        }
        goto done;
    }
    if (p.y == 0) {
        oldplane = p.plane;
        exit_nest(g);
        // Crossing completes an order to this entrance on the departing plane.
        if (p.goal_plane != oldplane || p.goal_x != x || p.goal_y != y) goto done;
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
    play_sound(g, AudioCue::reject);
    if (p.plane == 3) {
        notify(g, Prompt{PromptKey::entered_red_nest, 360}, subject(g, identity::player), player_at(g));
    }
moved:
    result = -1;
done:
    if (result == 0 && p.goal_plane == p.plane && p.goal_x == p.x && p.goal_y == p.y &&
        p.command == 0)
        result = -1;
    if (result == 0) return;
    if (result == -2) {
        play_sound(g, AudioCue::reject);
    } else if (p.command == 3) {
        p.started_fight = 1;
        yellow_fight(g, p.target_plane, p.target_index);
        if (g.pending) return;
        p.started_fight = 0;
    } else if (p.command == 4) {
        d = get_dir(tx, ty, p.x, p.y) - 1;
        if (d >= 0 && (tattr & 0x70) != 0x60) {
            tattr = (tattr & 0xf8) | d;
            set_ant_index(g, p.plane, p.target_index, tx, ty, tattr, tstate, tdir);
            set_life(g, p.plane, tx, ty, tattr);
        }
        eat_player_food(g, 1);
    }
    report_order_end(g, outcome);
    reset_yellow_vars(g, p.plane, p.x, p.y);
    if (g.surface.terrain_set != 0 && p.plane == 1) {
        tile = g.surface.terrain[p.x][p.y];
        if (tile == 0x76 || tile == 0x78) yellow_death(g, 10);
    }
}

// recon: DoAntSimY (src/simulation/yellow_ant.c)
void do_ant_sim_y(Simulation& g) {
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
                yellow_death(g, 7);
            else
                yellow_death(g, 8);
        }
    }
}

// recon: EnterNest (src/simulation/yellow_ant.c)
void enter_nest(Simulation& g) {
    identity::Watch record{g, identity::player, 0, Cause::none};
    auto& p = g.player;
    try_theme(g);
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
void exit_nest(Simulation& g) {
    identity::Watch record{g, identity::player, 0, Cause::none};
    auto& p = g.player;
    i16 step;
    i16 nx;
    i16 ny;
    i16 dir;
    i16 i;
    i16 d;
    try_theme(g);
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

// recon: GetMyBestDirs (src/simulation/yellow_ant.c)
i16 get_my_best_dirs(const Simulation& g, i16 plane, i16 x, i16 y, i16 a, i16 b) {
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
i16 get_my_rand_dirs(const Simulation& g, i16& rot, i16& dir, i16 plane, i16 x, i16 y, i16 a, i16 b) {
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
i16 check_my_best_dirs(const Simulation& g, i16& steps, i16 plane, i16 x, i16 y, i16 a, i16 b) {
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
i16 get_my_next_rand_dirs(Simulation& g, i16 plane, i16 x, i16 y, i16 a, i16 b) {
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
i16 get_my_initial_rand_dir(Simulation& g, i16 plane, i16 x, i16 y, i16 a, i16 b) {
    auto& p = g.player;
    p.crazy_direction = get_dir(x, y, a, b) - 1;
    p.crazy_count = 0x10;
    p.crazy_rotation = 0;
    return get_my_rand_dirs(g, p.crazy_rotation, p.crazy_direction, plane, x, y, a, b);
}

// recon: GetMyBestDir (src/simulation/yellow_ant.c)
i16 get_my_best_dir(Simulation& g, i16 plane, i16 x, i16 y, i16 a, i16 b) {
    auto& p = g.player;
    i16 dir;
    if (p.crazy_count < 0) {
        dir = get_my_best_dirs(g, plane, x, y, a, b);
        if (dir == -2 && p.crazy_count == -2)
            dir = get_my_initial_rand_dir(g, plane, x, y, a, b);
    } else {
        dir = get_my_next_rand_dirs(g, plane, x, y, a, b);
        p.crazy_count--;
    }
    return dir;
}

// recon: GetMyDir (src/simulation/yellow_ant.c)
i16 get_my_dir(Simulation& g, i16 p1, i16 x1, i16 y1, i16 p2, i16 x2, i16 y2) {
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

// recon: YellowFight (src/simulation/yellow_ant.c)
void yellow_fight(Simulation& g, i16 list, i16 index) {
    auto& p = g.player;
    auto fight = [&](auto& ants) {
        const auto& x = ants.x[index];
        const auto& y = ants.y[index];
        auto& life = ants.type[index];
        clear_life(g, list, x, y, life);
        const auto rival = scene::ant(g, life & 0x7f, {});
        Opponent opponent{subject(g, list, index), (life & 0x80) ? Side::red : Side::black,
                          rival.caste, rival.load, {}};
        if (rival.facing >= 0) opponent.heading = static_cast<Heading>(rival.facing.raw());
        notify(g, Fight{opponent}, subject(g, identity::player), player_at(g));
        const i16 type = choose_winner(g, p.type, life, nullptr);
        // The winner alone determines occupancy. Fight frames never write tiles.
        if (p.type == type) {
            set_player_life(g, p.plane, p.x, p.y, p.type, p.direction, 0xff);
            if (list <= 1) dead_ant_here(g, x, y, life & 0x80);
            life = 0;
            identity::remove(g, list <= 1 ? identity::surface : list, index, Cause::combat);
            if (p.command == 3 && p.plane == p.target_plane && p.target_index == index) {
                report_order_end(g, OrderOutcome::completed);
                reset_yellow_vars(g, p.plane, p.x, p.y);
            }
        } else {
            set_life(g, list, x, y, life);
            if (list <= 1) dead_ant_here(g, p.x, p.y, p.color);
            yellow_death(g, 0);
        }
    };
    if (list <= 1)
        fight(g.surface.ants);
    else if (list == 2)
        fight(g.black.nest.ants);
    else
        fight(g.red.nest.ants);
}

// recon: YellowDeath (src/ui/yellow_commands.c)
void release_cargo(Simulation& g) {
    auto& p = g.player;
    if (!p.mode && (p.type & 8)) {
        const i16 save = g.controls.effects;
        g.controls.effects = 0;
        if (!drop_player_object(g, p.plane, p.x, p.y, p.x, p.y))
            p.type = (p.type & 0x80) | (g.tables.uncarry[(p.type & 0x78) >> 3] << 3);
        g.controls.effects = save;
    }
}

// recon: YellowDeath (src/ui/yellow_commands.c)
i16 find_replacement(Simulation& g, i16& life) {
    auto& p = g.player;
    i16 found = 0;
    // Each search includes the extra slot at the exclusive list end.
    auto find = [&](auto& list, i16 plane, bool egg) {
        for (i16 i = list.end; i >= 0; --i) {
            const i16 t = list.type[i];
            if (t != 0 && (egg ? t < 8 : (t > 7 && t < 0x68))) {
                if (!egg) life = t;
                identity::prepare(g, identity::take(g, plane, i), Cause::replacement);
                list.type[i] = 0;
                p.reborn_y = list.y[i];
                p.reborn_x = list.x[i];
                // T < 0x68 includes a black queen head across the right edge.
                if (plane == 1) {
                    surface_destination(g, p.reborn_x, p.reborn_y) = 0;
                }
                else life_destination(g, nest_life_byte(g, plane == 2 ? Side::black : Side::red,
                                                         p.reborn_x, p.reborn_y)) = 0;
                found = egg ? i16{1} : i16{2};
                p.plane = plane;
                break;
            }
        }
    };
    find(g.black.nest.ants, 2, true);
    if (!found) find(g.black.nest.ants, 2, false);
    if (!found) find(g.surface.ants, 1, false);
    if (!found) find(g.red.nest.ants, 3, false);
    return found;
}

// recon: YellowBirth (src/ui/yellow_commands.c)
void finish_birth(Simulation& g, i16 x, i16 y, i16 type, i16 mode) {
    auto& p = g.player;
    if (!mode) {
        set_player_life(g, p.plane, p.x, p.y, type, p.direction, 0xff);
    } else {
        clear_player_life(g, p.plane, p.x, p.y, p.type, p.direction);
        const auto side = p.plane == 2 ? Side::black : Side::red;
        identity::prepare(g, identity::take(g, identity::player, 0), Cause::development);
        make_queen(g, side, p.x, p.y, p.direction);
        identity::cancel(g, Cause::capacity);
        ++(p.plane == 2 ? g.black : g.red).castes[5];
        set_player_life(g, p.plane, x, y, type, p.direction ^ 4, 0xff);
        auto& colony = !p.color ? g.black : g.red;
        ++colony.castes[1];
        --colony.castes[4];
        ++colony.adults;
    }
}

// recon: SetAlarmDropState (src/ui/yellow_commands.c)
void set_alarm_drop_state(Simulation& g, i16 state, i16 quiet) {
    if (!quiet && g.reject_yellow_command()) return;
    if (state) {
        if (g.player.plane == 1 && g.player.mode == 0) {
            notify(g, Alarm{true}, subject(g, identity::player), player_at(g));
            g.player.drop_alarm = 1;
            if (!quiet) play_sound(g, AudioCue::command_ack);
        } else if (!quiet) play_sound(g, AudioCue::reject);
    } else {
        g.player.drop_alarm = 0;
        notify(g, Alarm{false}, subject(g, identity::player), player_at(g));
        if (!quiet) play_sound(g, AudioCue::command_ack);
    }
}

// recon: YellowBirth (src/ui/yellow_commands.c)
void yellow_birth(Simulation& g, i16 plane, i16 x, i16 y, i16 type, i16 mode) {
    auto& p = g.player;
    const i16 save = g.controls.effects;
    if (mode) report_order_end(g, OrderOutcome::founding);
    const i16 old_type = p.type;
    identity::Tag child;
    g.controls.effects = 0;
    p.mode = 0;
    if (mode == 0) {
        p.egg = 1;
        set_player_life(g, plane, x, y, 0, p.direction, 0xff);
        identity::replacement(g);
    } else {
        clear_player_life(g, p.plane, p.x, p.y, p.type, p.direction);
        set_player_life(g, p.plane, p.x, p.y, 0x60, p.direction, 0xff);
    }
    if (mode) {
        play_song(g, AudioCue::initial_birth);
        notify(g, BirthSong{BirthStage::founding}, subject(g, identity::player), player_at(g));
        set_life(g, plane, x, y, 1);
        child = identity::found(g, plane, x, y);
    }
    g.controls.effects = save;
    play_sound(g, AudioCue::egg_action);
    reset_yellow_vars(g, p.plane, p.x, p.y);
    p.nest_started = 1;
    set_player_health(g, 100);
    if (!mode) p.direction = old_type == 0x60 ? i16{2} : i16{6};
    for (i16 i = 2; i <= 7; ++i) {
        if (!mode) {
            p.egg = i;
            set_player_life(g, p.plane, p.x, p.y, 0, p.direction, 0xff);
        } else {
            set_life(g, p.plane, x, y, i);
        }
        notify(g, BroodDevelopment{i.raw()}, mode ? child.body.id : subject(g, identity::player), cell_at(plane, x, y));
    }
    if (mode) notify(g, BirthSong{BirthStage::hatching}, child.body.id, cell_at(plane, x, y));
    play_sound(g, AudioCue::birth_or_fight);
    finish_birth(g, x, y, type, mode);
    if (mode) identity::control(g, child, Cause::development);
    else identity::refresh(g, identity::player, 0, Cause::development);
    play_song(g, mode ? AudioCue::replacement_birth : AudioCue::yellow_birth);
    notify(g, Birth{scene::ant(g, type, {}).caste, mode != 0}, subject(g, identity::player), player_at(g));
    notify(g, Notice{mode ? PlayerNotice::founding : PlayerNotice::replacement, PictureKey::yellow_birth}, subject(g, identity::player), player_at(g));
}

// recon: YellowDeath (src/ui/yellow_commands.c)
void yellow_death(Simulation& g, i16 cause) {
    const bool spider = cause == 3 || cause == 4 || g.player.mode == 1;
    const auto victim = subject(g, spider ? identity::spider : identity::player);
    const auto place = spider ? cell_at(1, g.creatures.spider.x >> 4, g.creatures.spider.y >> 4)
                              : player_at(g);
    report_order_end(g, OrderOutcome::death);
    // Cancel targeting and restore the saved pause before releasing cargo.
    if (g.controls.tool == game_tool::life_transfer || g.controls.tool == game_tool::spider_target)
        end_selection(g);
    auto& p = g.player;
    release_cargo(g);
    Death death{static_cast<DeathCause>(cause.raw())};
    // recon: AnimYellowInsane, GetBestDir (src/simulation/yellow_ant.c, src/simulation/black_nest.c)
    // After leaving the origin each step reduces squared distance back
    // to it. Only these nine squares can be candidates.
    if (cause >= 7 && cause <= 9) {
        auto& around = death.surroundings.emplace();
        using Passage = Death::Passage;
        for (i16 n = 0; n < 9; ++n) {
            const i16 x = p.x + n % 3 - 1;
            const i16 y = p.y + n / 3 - 1;
            auto& cell = around.at(static_cast<std::size_t>(n.raw()));
            if (!is_not_obstacle(g, p.plane, x, y) ||
                is_this_pebble(p.plane, get_map(g, p.plane, x, y)))
                cell = Passage::blocked;
            else if (n != 4 && get_life(g, p.plane, x, y) > 0)
                cell = Passage::occupied;
            else
                cell = is_clear_tile(g, p.plane, x, y) ? Passage::clear : Passage::rough;
        }
    }
    Cause loss = Cause::death;
    if (cause == 0) loss = Cause::combat;
    if (cause == 1 || cause == 2) loss = Cause::predation;
    if (cause == 5 || cause == 6 || cause == 9) loss = Cause::impact;
    if (cause == 7) loss = Cause::drowning;
    if (cause == 8) loss = Cause::starvation;
    identity::remove(g, identity::player, 0, loss);
    identity::refresh(g, identity::spider);
    // The death animation leaves terrain and bystanders alone.
    auto song = [&] {
        constexpr auto variations = table<AudioCue>({AudioCue::death_one, AudioCue::death_two,
            AudioCue::death_three, AudioCue::death_four, AudioCue::death_five});
        play_song(g, variations[g.sim.below(5)]);
    };
    auto dialog = [&](PictureKey picture, TextKey text) {
        if (g.controls.picture_dialogs) notify(g, Picture{text, picture, true}, victim, place);
    };
    switch (cause.raw()) {
    case 0:
        song();
        dialog(PictureKey::death_fight_or_electrocution, p.started_fight ? TextKey::death_attack_failed : TextKey::death_enemy_attack);
        break;
    case 1:
    case 2:
        if (g.controls.picture_dialogs) notify(g, Predator{static_cast<DeathCause>(cause.raw())}, victim, place);
        ++g.black.eaten;
        song();
        // Predation leaves the underlying tile intact.
        break;
    case 3:
    case 4:
        play_sound(g, AudioCue::reject);
        dialog(PictureKey::none, cause == 3 ? TextKey::death_ants : TextKey::death_madness);
        ++g.black.killed;
        break;
    case 5:
        song();
        dialog(PictureKey::death_foot, TextKey::death_foot);
        ++g.black.killed;
        break;
    case 6:
        song();
        dialog(PictureKey::death_mower, TextKey::death_mower);
        ++g.black.killed;
        break;
    case 7:
        song();
        dialog(PictureKey::death_drowned, TextKey::death_drowned);
        ++g.black.killed;
        break;
    case 8:
        song();
        dialog(PictureKey::death_starved, TextKey::death_starved);
        ++g.black.expired;
        break;
    case 9:
        song();
        dialog(PictureKey::death_insecticide, TextKey::death_insecticide);
        ++g.black.killed;
        break;
    case 10:
        ++g.black.killed;
        // The final fight has no terrain effects.
        dialog(PictureKey::death_fight_or_electrocution, TextKey::death_electrocuted);
        break;
    }
    if (cause >= 1 && cause <= 2) notify(g, Notice{PlayerNotice::predation, PictureKey::yellow_death}, victim, place);
    notify(g, death, victim, place);
    if (!p.mode) clear_player_life(g, p.plane, p.x, p.y, p.type, p.direction);
    unrecruit(g, 1);
    if (p.drop_alarm) set_alarm_drop_state(g, 0, 1);
    i16 life;
    const i16 found = find_replacement(g, life);
    if (!found) {
        if (g.type <= game_type::quick) {
            g.over = 1;
            g.black_won = 0;
            return;
        }
        if (g.type == game_type::full) {
            if (g.yard.black_colonies < 2 || !can_relocate(g.yard)) {
                g.over = 1;
                g.black_won = 0;
                notify(g, Picture{TextKey::no_black_breeders, PictureKey::none, true}, victim, place);
            } else {
                notify(g, Picture{TextKey::select_another_colony, PictureKey::none, true}, victim, place);
                begin_relocation(g);
                g.pending = Pending{{Decision::Kind::relocation, ++g.decisions, victim, patch_at(g), static_cast<DeathCause>(cause.raw())}};
            }
            return;
        }
        // Without a replacement the experiment continues in editor mode.
        p.mode = 2;
        reset_yellow_vars(g, p.plane, p.x, p.y);
        return;
    }
    if (found == 1) {
        if (p.type == 0x60) p.type = 0x10;
        yellow_birth(g, p.plane, p.reborn_x, p.reborn_y, p.type, 0);
    } else {
        p.mode = 0;
        set_player_life(g, p.plane, p.reborn_x, p.reborn_y, life & 0xf8, p.direction,
                        (life & 0xf8) + p.direction);
        reset_yellow_vars(g, p.plane, p.reborn_x, p.reborn_y);
        identity::replacement(g);
        set_player_health(g, 100);
        notify(g, Picture{TextKey::transferred_to_existing_ant, PictureKey::none, true}, victim, place);
    }
}
}  // namespace simant
