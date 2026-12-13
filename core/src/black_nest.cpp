#include "simant/ant_lists.hpp"
#include "simant/black_nest.hpp"
#include "simant/digging.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/step.hpp"
#include "simant/strategy.hpp"
#include "simant/surface_ants.hpp"
#include "simant/yellow_ant.hpp"

namespace simant {

// recon: DoAntSimB (src/simulation/black_nest.c)
void do_ant_sim_b(Simulation& g, StepInput action) {
    auto& ants = g.black.nest.ants;
    i16 x;
    i16 y;
    i16 attr;

    g.ant_index = ants.end;
    while (g.ant_index > 0) {
        --g.ant_index;
#ifdef SIMANT_TEST_VISITS
        identity::visit(identity::black, g.ant_index);
#endif
        x = ants.x[g.ant_index];
        y = ants.y[g.ant_index] & 0xff;
        attr = ants.type[g.ant_index];
        if (attr != 0)
            do_nest_ant_b(g, x, y, attr, action);
    }
}

// recon: DoNestAntB (src/simulation/black_nest.c)
void do_nest_ant_b(Simulation& g, i16 x, i16 y, i16 attr, StepInput action) {
    identity::Watch record{g, identity::black, g.ant_index, Cause::none};
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    i16 caste;
    i16 task;
    i16 i;
    i16 t;

    caste = (attr & 0x78) >> 3;
    if (!(attr & 0x80)) {
        t = ants.mode[g.ant_index];
        g.black.mode_counts[t]++;
        if (g.sim.rand256() == 0 && t != 9 && g.sim.rand32() > g.black.health) {
            ants.type[g.ant_index] = 0;
            life_destination(g, nest.life[x][y]) = 0;
            identity::remove(g, identity::black, g.ant_index, Cause::starvation);
            g.black.expired++;
            return;
        }
        switch (t.raw()) {
        case 0:  // random
            do_rand_b(g, x, y, attr, caste, action);
            break;
        case 1:  // nest
            do_nesting_b(g, x, y, attr, caste, action);
            break;
        case 2:  // forage
            do_dig_out_b(g, x, y, attr, action);
            break;
        case 3:  // return food
            do_food_in_b(g, x, y, attr, action);
            break;
        case 4:  // dig in
            do_dig_in_b(g, x, y, attr, caste, action);
            break;
        case 5:  // dig out
            do_dig_out_b(g, x, y, attr, action);
            break;
        case 6:  // recruit
            do_recruit_n(g, x, y, attr, action);
            break;
        case 7:  // attack
            do_dig_out_b(g, x, y, attr, action);
            break;
        case 8:  // egg
            sim_egg_b(g, x, y);
            break;
        case 9:  // queen
            sim_queen_b(g, x, y, caste, attr, action);
            break;
        case 10:  // fight
            do_nest_fight_b(g, x, y);
            break;
        case 11:  // alarm
        case 12:  // defend
            do_dig_out_b(g, x, y, attr, action);
            break;
        case 13:  // rest
            do_rest_b(g, x, y, attr, action);
            break;
        case 14:  // reproductive loiter
            do_rand_b(g, x, y, attr, caste, action);
            if (g.black.fly_away > 100)
                ants.mode[g.ant_index] = 15;
            break;
        case 15:  // reproductive exit
        case 16:  // reproductive fly
            do_dig_out_b(g, x, y, attr, action);
            break;
        case 17:  // drown
            do_drown_b(g, x, y, attr);
            break;
        default:
            do_rand_b(g, x, y, attr, caste, action);
            break;
        }
    } else {
        task = ants.mode[g.ant_index];
        g.red.mode_counts[task]++;
        if (attr > 0xef) {
            do_nest_fight_b(g, x, y);
            return;
        }
        caste = nest.life[x][y];
        if (is_yellow_ant(caste) == 1 && g.player.color == 0) {
            yellow_fight(g, 2, g.ant_index, action);
            return;
        }
        if (caste > 0 && caste < 0x68 && (i = find_nest_ant(nest, x, y, caste)) >= 0) {
            if (caste > 0x5f)
                kill_tail_b(g, i);
            if (caste < 8) {
                ants.mode[g.ant_index] = 3;
                ants.type[g.ant_index] |= 8;
                life_destination(g, nest.life[x][y]) = ants.type[g.ant_index];
                ants.type[i] = 0;
                identity::remove(g, identity::black, i, Cause::predation);
                g.history.eggs_died++;
            } else {
                bool first;
                t = choose_winner(g, ants.type[i], attr, &first);
                ants.type[g.ant_index] = 0;
                ants.status[i] = t;
                ants.type[i] = (t & 0x80) + 0x70;
                life_destination(g, nest.life[x][y]) = ants.type[i];
                ants.mode[i] = 10;
                identity::fight(g, identity::black, g.ant_index, i, first, false);
            }
            return;
        }
        switch (task.raw()) {
        case 7:  // attack
            raid_in_b(g, x, y, attr, action);
            break;
        default:
            raid_out_b(g, x, y, attr, action);
            break;
        }
    }
}

// recon: RaidInB (src/simulation/black_nest.c)
void raid_in_b(Simulation& g, i16 x, i16 y, i16 dir_hint, StepInput action) {
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    i16 dir;

    if (nest.terrain[x][y] >= 0x10 && nest.terrain[x][y] <= 0x13) {
        steal_food_b(g, x, y);
        ants.mode[g.ant_index] = 3;
        ants.type[g.ant_index] |= 8;
        life_destination(g, nest.life[x][y]) = ants.type[g.ant_index];
        return;
    }
    dir = (g.sim.below(3) + dir_hint - 2) & 7;
    if (try_move_dir_b(g, x, y, dir, action) != 0) return;
    dir = get_enter_dir(g, nest, x, y, dir_hint & 7);
    if (dir < 0)
        dir = g.sim.below(8);
    if (try_move_dir_b(g, x, y, dir, action) != 0) return;
    ants.mode[g.ant_index] = 1;
    life_destination(g, nest.life[x][y]) = ants.type[g.ant_index];
}

// recon: RaidOutB (src/simulation/black_nest.c)
void raid_out_b(Simulation& g, i16 x, i16 y, i16 /*attr*/, StepInput action) {
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    i16 dir;

    dir = get_exit_dir(g, nest, x, y, 8);
    if (dir == 0)
        dir = g.sim.rand8();
    else
        dir--;
    if (try_move_dir_b(g, x, y, dir, action) == 0) {
        if (try_move_dir_b(g, x, y, g.sim.rand8(), action) == 0)
            life_destination(g, nest.life[x][y]) = ants.type[g.ant_index];
    }
}

// recon: DoRestB (src/simulation/black_nest.c)
void do_rest_b(Simulation& g, i16 x, i16 y, i16 attacker, StepInput action) {
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    i16 type;

    if (check_nest_fight_b(g, x, y, attacker, action) == 1) return;
    life_destination(g, nest.life[x][y]) = ants.type[g.ant_index];
    if (g.sim.below(20) == 0) {
        type = ants.type[g.ant_index];
        ants.mode[g.ant_index] = get_new_mode(g, (type & 0x78) >> 3, type);
        return;
    }
    if (g.controls.silly == 1)
        g.speech(Speech::rest, x, y, 2);
}

// recon: DoDrownB (src/simulation/black_nest.c)
void do_drown_b(Simulation& g, i16 x, i16 y, i16 attr) {
    identity::Watch record{g, identity::black, g.ant_index, Cause::drowning};
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    if (nest.terrain[x][y] < 0x14) {
        ants.mode[g.ant_index] = get_new_mode_b(g, (attr & 0x78) >> 3);
        return;
    }
    attr = ((g.sim.below(3) + attr - 1) & 7) | (attr & 0xf8);
    ants.type[g.ant_index] = attr;
    life_destination(g, nest.life[x][y]) = ants.type[g.ant_index];
    if (g.sim.below(100) == 0) {
        life_destination(g, nest.life[x][y]) = 0;
        ants.type[g.ant_index] = nest.life[x][y];
        if (attr & 0x80)
            g.red.expired++;
        else
            g.black.expired++;
    }
}

// recon: DoRandB (src/simulation/black_nest.c)
void do_rand_b(Simulation& g, i16 x, i16 y, i16 attr, i16 caste, StepInput action) {
    auto& ants = g.black.nest.ants;
    if (g.sim.rand32() == 0)
        ants.mode[g.ant_index] = get_new_mode_b(g, caste);
    if (check_nest_fight_b(g, x, y, attr, action) == 1) return;
    if (try_move_dir_b(g, x, y, attr & 7, action) != 0) return;
    try_move_dir_b(g, x, y, g.sim.rand8(), action);
}

// recon: DoRecruitN (src/simulation/black_nest.c)
void do_recruit_n(Simulation& g, i16 x, i16 y, i16 attr, StepInput action) {
    if (g.player.plane != 2) {
        do_dig_out_b(g, x, y, attr, action);
        return;
    }
    if (check_nest_fight_b(g, x, y, attr, action) == 1) return;
    if (try_move_dir_b(g, x, y, attr & 7, action) != 0) return;
    try_move_dir_b(g, x, y, g.sim.rand8(), action);
}

// recon: DoNestFightB (src/simulation/black_nest.c)
void do_nest_fight_b(Simulation& g, i16 x, i16 y) {
    identity::Watch record{g, identity::black, g.ant_index, Cause::combat};
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    ants.type[g.ant_index] = (ants.type[g.ant_index] & 0xf8) + g.sim.below(7);
    life_destination(g, nest.life[x][y]) = ants.type[g.ant_index];
    if (g.sim.rand16() == 0) {
        life_destination(g, nest.life[x][y]) = ants.status[g.ant_index];
        ants.type[g.ant_index] = nest.life[x][y];
        if ((ants.type[g.ant_index] & 0x78) == 0x60)
            make_new_tail_b(g, g.ant_index);
        if (ants.type[g.ant_index] & 0x80)
            ants.mode[g.ant_index] = 7;
        else
            ants.mode[g.ant_index] =
                get_new_mode(g, (ants.type[g.ant_index] & 0x78) >> 3, ants.type[g.ant_index]);
    } else if (g.controls.silly == 1)
        g.speech(Speech::fight, x, y, 2);
}

// recon: CheckNestFightB (src/simulation/black_nest.c)
i16 check_nest_fight_b(Simulation& g, i16 x, i16 y, i16 attacker, StepInput action) {
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    i16 ant;
    i16 index;
    i16 winner;

    ant = nest.life[x][y];
    if (is_yellow_ant(ant) == 1 && g.player.color != 0) {
        yellow_fight(g, 2, g.ant_index, action);
        return 1;
    }
    if (ant > 0x87 && ant < 0xe8 && (index = find_nest_ant(nest, x, y, ant)) >= 0) {
        bool first;
        winner = choose_winner(g, ant, attacker, &first);
        ants.status[index] = winner;
        ants.type[index] = (winner & 0x80) + 0x70;
        life_destination(g, nest.life[x][y]) = ants.type[index];
        ants.mode[index] = 10;
        identity::fight(g, identity::black, g.ant_index, index, first, true);
        return 1;
    }
    return 0;
}

// recon: DropFoodB (src/simulation/black_nest.c)
i16 drop_food_b(Simulation& g, i16 x, i16 y) {
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    i16 result;
    i16 food;

    result = 0;
    food = nest.terrain[x][y];
    if (food < 0x10) {
        nest.terrain[x][y] = 0x10;
        result = 1;
    } else if (food < 0x13) {
        nest.terrain[x][y]++;
        result = 1;
    }
    g.black.food++;
    if (ants.type[g.ant_index] & 8)
        ants.type[g.ant_index] -= 8;
    return result;
}

// recon: SimEggB (src/simulation/black_nest.c)
void sim_egg_b(Simulation& g, i16 x, i16 y) {
    identity::Watch record{g, identity::black, g.ant_index, Cause::development};
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    i16 attr;
    i16 mode;
    i16 mask;

    attr = ants.type[g.ant_index];
    mode = -1;
    if (g.black.adults <= 2)
        mask = 0x1f;
    else
        mask = 0x7f;
    if (!(g.clocks.cycle & mask)) {
        attr++;
        if ((attr & 0xf) == 8) {
            if (g.controls.activity.automatic != 0 ||
                i16(g.controls.activity.levels[2] >> 7) >= g.sim.min_of_two(255)) {
                mode = g.next_black_caste;
                attr = (mode << 3) + 2;
                if (mode == 2)
                    ants.mode[g.ant_index] = 1;
                else
                    ants.mode[g.ant_index] = get_new_mode_b(g, mode);
            } else {
                attr = 0;
                g.history.eggs_died++;
            }
        }
    }
    if (g.controls.silly != 0 && mode < 0)
        g.speech(Speech::egg, x, y, 2);
    life_destination(g, nest.life[x][y]) = attr;
    ants.type[g.ant_index] = attr;
    ants.status[g.ant_index] = 0;
}

// recon: SimQueenB (src/simulation/black_nest.c)
void sim_queen_b(Simulation& g, i16 x, i16 y, i16 caste, i16 attr, StepInput action) {
    identity::Watch record{g, identity::black, g.ant_index, Cause::none};
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    i16 t;
    i16 nx;
    i16 ny;

    if (caste == 12) {
        if (g.sim.rand64() == 0) {
            if (g.black.health == 0) {
                ants.type[g.ant_index] = 0;
                life_destination(g, nest_life_byte(g, Side::black, x, y)) = ants.type[g.ant_index];
                g.on_forced_picture(10015);
                return;
            }
            if (queen_move_b(g, x, y, attr, action) != 0) return;
        }
        t = ants.type[g.ant_index];
        if (lost_tail_b(g, x, y, t) != 0) {
            t = 0;
            ants.type[g.ant_index] = 0;
            g.black.queens--;
        }
        life_destination(g, nest_life_byte(g, Side::black, x, y)) = t;
        if (g.controls.silly != 0)
            g.speech(Speech::queen, x, y, 2);
    } else if (caste == 13) {
        t = ants.type[g.ant_index];
        life_destination(g, nest_life_byte(g, Side::black, x, y)) = t;
        if (g.black.queens > 0 && lost_head_b(g, x, y, t) != 0) {
            g.black.queens--;
            ants.type[g.ant_index] = 0;
            life_destination(g, nest_life_byte(g, Side::black, x, y)) = ants.type[g.ant_index];
            return;
        }
        nx = g.tables.dx[(attr ^ 4) & 7] + x;
        ny = g.tables.dy[(attr ^ 4) & 7] + y;
        if (in_nest_bounds(nx, ny)) {
            g.black.last_egg[0] = nx;
            g.black.last_egg[1] = ny;
            if (!(g.clocks.cycle & 0xf) && g.sim.rand128() <= g.black.health) {
                place_egg(g, Side::black, nx, ny, 1);
                dec_eat_b(g);
                g.history.eggs_laid++;
            }
        }
    }
}

// recon: GetBestDir (src/simulation/black_nest.c)
i16 get_best_dir(const Simulation& g, i16 plane, i16 x, i16 y, i16 a, i16 b) {
    i16 fallback;
    i16 best;
    i16 threshold;
    i16 dir;
    i16 nx;
    i16 ny;
    i16 tile;
    i16 dis;

    best = -1;
    threshold = get_dis(x, y, a, b);
    if (threshold <= 0) return best;
    fallback = -2;
    for (dir = 0; dir < 8; dir++) {
        nx = g.tables.dx[dir] + x;
        ny = g.tables.dy[dir] + y;
        tile = get_map(g, plane, nx, ny);
        if (is_not_obstacle(g, plane, nx, ny) != 1) continue;
        if (is_this_pebble(plane, tile) != 0) continue;
        dis = get_dis(nx, ny, a, b);
        if (dis >= threshold) continue;
        if (get_life(g, plane, nx, ny) <= 0 && is_clear_tile(g, plane, nx, ny) == 1)
            best = dir;
        else
            fallback = dir;
        threshold = dis;
    }
    if (best < 0)
        best = fallback;
    return best;
}

// recon: QueenMoveB (src/simulation/black_nest.c)
i16 queen_move_b(Simulation& g, i16 x, i16 y, i16 dir_hint, StepInput action) {
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    i16 new_row;
    i16 new_col;
    i16 opp;
    i16 index;
    i16 dir;

    dir = get_best_dir(g, 2, x, y, nest.center_x, nest.center_y);
    if (dir < 0) {
        if (dir == -1) return 0;
        dir = g.sim.rand8();
    }
    if (y < 3 && (dir > 5 || dir < 3)) return 0;
    if (try_move_dir_b(g, x, y, dir, action) != 0) {
        opp = (dir_hint ^ 0xfc) & 7;
        new_col = x + g.tables.dx[opp];
        new_row = y + g.tables.dy[opp];
        life_destination(g, nest_life_byte(g, Side::black, new_col, new_row)) = 0;
        index = find_nest_ant(nest, new_col, new_row, (dir_hint & 7) + 0x68);
        if (index >= 0 && ants.type[index] != 0) {
            identity::link(g, identity::black, g.ant_index, index);
            ants.x[index] = x;
            ants.y[index] = y;
            ants.type[index] = dir + 0x68;
            life_destination(g, nest_life_byte(g, Side::black, x, y)) = ants.type[index];
        }
        return 1;
    }
    return 0;
}

// recon: MakeNewTailB (src/simulation/black_nest.c)
void make_new_tail_b(Simulation& g, i16 index) {
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    u8 type;
    i16 direction;
    i16 life;
    i16 column;

    type = ants.type[index];
    direction = type & 7;
    direction ^= 4;
    life = ants.x[index] + g.tables.dx[direction];
    column = ants.y[index] + g.tables.dy[direction];
    const auto tail = ants.end;
    add_nest_ant(g, nest, life, column, type + 8, 9, 0);
    identity::link(g, identity::black, index, tail);
}

// recon: KillTailB (src/simulation/black_nest.c)
void kill_tail_b(Simulation& g, i16 index) {
    identity::remove(g, identity::black, index, Cause::combat);
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    life_destination(g, nest_life_byte(g, Side::black, ants.x[index], ants.y[index])) = ants.type[index] = 0;
}

// recon: LostHeadB (src/simulation/black_nest.c)
i16 lost_head_b(const Simulation& g, i16 x, i16 y, i16 attr) {
    auto& nest = g.black.nest;
    i16 dir;
    i16 new_y;
    i16 head_marker;
    i16 new_x;
    u8 cell;

    dir = attr & 7;
    new_y = g.tables.dy[dir];
    new_x = x + g.tables.dx[dir];
    new_y += y;
    head_marker = attr - 8;
    cell = nest_life_byte(g, Side::black, new_x, new_y);
    if (cell == head_marker) return 0;
    if (find_nest_ant(nest, new_x, new_y, head_marker) >= 0) return 0;
    return 1;
}

// recon: LostTailB (src/simulation/black_nest.c)
i16 lost_tail_b(const Simulation& g, i16 x, i16 y, i16 attr) {
    auto& nest = g.black.nest;
    i16 dir;
    i16 new_y;
    i16 tail_marker;
    i16 new_x;
    u8 cell;

    dir = (attr ^ 0xfc) & 7;
    new_y = g.tables.dy[dir];
    new_x = x + g.tables.dx[dir];
    new_y += y;
    tail_marker = attr + 8;
    cell = nest_life_byte(g, Side::black, new_x, new_y);
    if (cell == tail_marker) return 0;
    if (find_nest_ant(nest, new_x, new_y, tail_marker) >= 0) return 0;
    return 1;
}

// recon: TryMoveDirB (src/simulation/black_nest.c)
i16 try_move_dir_b(Simulation& g, i16 x, i16 y, i16 dir, StepInput action) {
    identity::Watch record{g, identity::black, g.ant_index, Cause::none};
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    i16 dy;
    i16 dx;

    if (dir < 0) return 0;
    dx = g.tables.dx[dir] + x;
    dy = g.tables.dy[dir] + y;
    if (dx > 0x3f) return 0;
    if (dx < 0) return 0;
    if (dy > 0x3f) return 0;
    if (dy < 1)
        return get_out_b(g, x, action);
    if (nest.terrain[dx][dy] >= 0x1c) return 0;
    if (nest.life[dx][dy] == 0xff && g.player.wants_food && ants.x[g.ant_index] < 0x80) {
        life_destination(g, nest_life_byte(g, Side::black, x, y)) = (ants.type[g.ant_index] & 0xf8) | u8(dir);
        do_troph(g, x, y, dir, action);
    }
    life_destination(g, nest.life[dx][dy]) = (ants.type[g.ant_index] & 0xf8) | u8(dir);
    life_destination(g, nest_life_byte(g, Side::black, x, y)) = 0;
    ants.x[g.ant_index] = u8(dx);
    ants.y[g.ant_index] = u8(dy);
    ants.type[g.ant_index] = nest.life[dx][dy];
    return 1;
}

// recon: DoNestingB (src/simulation/black_nest.c)
void do_nesting_b(Simulation& g, i16 x, i16 y, i16 attr, i16 caste, StepInput action) {
    identity::Watch record{g, identity::black, g.ant_index, Cause::none};
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    i16 dir;
    u8 food;
    i16 load;
    u8 cell;
    i16 index;

    dir = attr & 7;
    // Low bits hold carried egg age. The upper bits track the placement phase.
    load = ants.status[g.ant_index] & 7;
    cell = nest.life[x][y];
    food = ants.status[g.ant_index] >> 3;
    switch (caste.raw()) {
    case 1:
        if (food == 0) {
            if ((dir = get_enter_dir(g, nest, x, y, attr & 7)) < 0)
                ants.status[g.ant_index] = load | 8;
            break;
        }
        if (cell == 0 || cell > 8) {
            ants.type[g.ant_index] += 8;
            identity::drop(g, identity::black, g.ant_index);
            place_egg(g, Side::black, x, y, load);
            identity::cancel(g, Cause::capacity);
            life_destination(g, nest.life[x][y]) = ants.type[g.ant_index];
            ants.status[g.ant_index] = 8;
            ants.mode[g.ant_index] = get_new_mode_b(g, caste);
        }
        if ((dir = get_exit_dir(g, nest, x, y, attr & 7)) == 0)
            dir = g.sim.rand8();
        else
            dir--;
        break;
    case 2:
        if (food != 0) {
            if (g.sim.rand8() == 0)
                ants.status[g.ant_index] = 0;
            if ((dir = get_exit_dir(g, nest, x, y, attr & 7)) == 0)
                dir = g.sim.rand8();
            else
                dir--;
            break;
        }
        if (cell != 0 && cell < 8) {
            if ((index = find_nest_ant(nest, x, y, cell)) >= 0) {
                identity::pickup(g, identity::black, index, identity::black, g.ant_index);
                ants.type[index] = 0;
                ants.type[g.ant_index] -= 8;
                ants.status[g.ant_index] = cell;
                return;
            }
        } else if (g.sim.below(100) > g.black.health)
            try_eat_food_b(g, x, y);
        else if (g.sim.rand16() == 0)
            ants.mode[g.ant_index] = get_new_mode_b(g, caste);
        dir = attr & 7;
        break;
    default:
        if (g.sim.below(100) > g.black.health)
            try_eat_food_b(g, x, y);
        if (g.sim.rand8() == 0)
            ants.mode[g.ant_index] = get_new_mode_b(g, caste);
        break;
    }
    if (try_move_dir_b(g, x, y, dir, action) == 0)
        try_move_dir_b(g, x, y, g.sim.rand8(), action);
}

// recon: TryEatFoodB (src/simulation/black_nest.c)
void try_eat_food_b(Simulation& g, i16 x, i16 y) {
    auto& nest = g.black.nest;
    i16 threshold;
    i16 level;

    level = nest.terrain[x][y];
    if (level < 0x10 || level > 0x13) return;
    if (level == 0x10)
        nest.terrain[x][y] = g.sim.rand8();
    else
        nest.terrain[x][y]--;
    if (g.black.food > 0)
        g.black.food--;
    threshold = (g.black.adults + g.black.castes[2]) >> 4;
    g.black.eat_count += 5;
    if (threshold < g.black.eat_count) {
        g.black.eat_count = 0;
        if (g.black.health < 100)
            g.black.health++;
    }
}

// recon: EatFoodB (src/simulation/black_nest.c)
void eat_food_b(Simulation& g, i16 x, i16 y) {
    auto& nest = g.black.nest;
    if (nest.terrain[x][y] == 0x10)
        nest.terrain[x][y] = g.sim.rand8();
    else
        nest.terrain[x][y]--;
    if (g.black.food > 0)
        g.black.food--;
    g.black.eat_count += 5;
    if ((g.black.adults + g.black.castes[2]) >> 4 < g.black.eat_count) {
        g.black.eat_count = 0;
        if (g.black.health < 100)
            g.black.health++;
    }
}

// recon: StealFoodB (src/simulation/black_nest.c)
void steal_food_b(Simulation& g, i16 x, i16 y) {
    auto& nest = g.black.nest;
    if (nest.terrain[x][y] == 0x10)
        nest.terrain[x][y] = g.sim.rand8();
    else
        nest.terrain[x][y]--;
    if (g.black.food > 0)
        g.black.food--;
}

// recon: DecEatB (src/simulation/black_nest.c)
void dec_eat_b(Simulation& g) {
    --g.black.eat_count;
    if (g.black.eat_count < 0) {
        g.black.eat_count = g.black.adults >> 5;
        if (g.black.health > 0 && !g.controls.always_healthy)
            --g.black.health;
    }
}

// recon: DoFoodInB (src/simulation/black_nest.c)
void do_food_in_b(Simulation& g, i16 x, i16 y, i16 attr, StepInput action) {
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    i16 nx;
    i16 dir;
    i16 newattr;
    i16 ny;

    if ((dir = get_enter_dir(g, nest, x, y, attr & 7)) >= 0 && g.sim.rand16() != 0) {
        newattr = (attr & 0xf8) | dir;
        ants.type[g.ant_index] = life_destination(g, nest.life[x][y]) = newattr;
        nx = g.tables.dx[dir] + x;
        ny = g.tables.dy[dir] + y;
        if (nx > 0x3f || nx < 0 || ny > 0x3f) return;
        if (ny < 1) {
            get_out_b(g, x, action);
            return;
        }
        if (nest.terrain[nx][ny] >= 0x30) return;
        life_destination(g, nest.life[x][y]) = 0;
        if ((nest.life[nx][ny] & 0x80)
            && (!is_yellow_ant(nest.life[nx][ny]) || g.player.color != 0)
            && check_nest_fight_b(g, nx, ny, newattr, action))
            return;
        newattr = (ants.type[g.ant_index] & 0xf8) | dir;
        ants.type[g.ant_index] = newattr;
        life_destination(g, nest.life[nx][ny]) = newattr;
        ants.x[g.ant_index] = nx;
        ants.y[g.ant_index] = ny;
        return;
    }
    drop_food_b(g, x, y);
    if (g.sim.below(100) > g.black.health)
        eat_food_b(g, x, y);
    ants.mode[g.ant_index] = get_new_mode_b(g, (attr & 0x78) >> 3);
}

// recon: DoDigInB (src/simulation/black_nest.c)
void do_dig_in_b(Simulation& g, i16 x, i16 y, i16 attr, i16 caste, StepInput action) {
    identity::Watch record{g, identity::black, g.ant_index, Cause::none};
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    i16 dir;
    i16 newattr;
    i16 nx;
    i16 ny;
    i16 tile;

    if (caste != 2 && caste != 6) {
        ants.mode[g.ant_index] = get_new_mode_b(g, caste);
        return;
    }
    if ((dir = get_enter_dir(g, nest, x, y, attr & 7)) < 0)
        dir = g.sim.rand8();
    newattr = (attr & 0xf8) | dir;
    ants.type[g.ant_index] = life_destination(g, nest.life[x][y]) = newattr;
    if (y == 0x3f) {
        ants.mode[g.ant_index] = get_new_mode_b(g, caste);
        return;
    }
    nx = g.tables.dx[dir] + x;
    ny = g.tables.dy[dir] + y;
    if (nx > 0x3f || nx < 0 || ny > 0x3f) return;
    if (ny < 1) {
        get_out_b(g, x, action);
        return;
    }
    tile = nest.terrain[nx][ny];
    if (tile >= 0x30) return;
    if (is_dirt(tile)) {
        if (dig_tile_them(g, Side::black, nx, ny)) {
            ants.type[g.ant_index] += 0x18;
            ants.mode[g.ant_index] = 5;
            effect(g, "myBeginSound", {0x11, 0, 0});
        } else {
            ants.mode[g.ant_index] = get_new_mode_b(g, caste);
            return;
        }
    }
    life_destination(g, nest.life[x][y]) = 0;
    if ((nest.life[nx][ny] & 0x80)
        && (!is_yellow_ant(nest.life[nx][ny]) || g.player.color != 0)
        && check_nest_fight_b(g, nx, ny, newattr, action))
        return;
    newattr = (ants.type[g.ant_index] & 0xf8) | dir;
    ants.type[g.ant_index] = newattr;
    life_destination(g, nest.life[nx][ny]) = newattr;
    ants.x[g.ant_index] = nx;
    ants.y[g.ant_index] = ny;
    if (g.sim.rand64() > g.black.health)
        try_eat_food_b(g, nx, ny);
    if (g.sim.rand4() == 0)
        fix_exit_map(g, nest, nx, ny);
}

// recon: DoDigOutB (src/simulation/black_nest.c)
void do_dig_out_b(Simulation& g, i16 x, i16 y, i16 attr, StepInput action) {
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    i16 ny;
    i16 nx;
    i16 newattr;
    i16 dir;
    i16 caste;

    if ((dir = get_exit_dir(g, nest, x, y, attr & 7)) > 0)
        dir--;
    else
        dir = rand_turn(g, attr & 7);
    newattr = (attr & 0xf8) | dir;
    ants.type[g.ant_index] = life_destination(g, nest.life[x][y]) = newattr;
    nx = g.tables.dx[dir] + x;
    ny = g.tables.dy[dir] + y;
    if (nx < 0 || nx > 0x3f || ny > 0x3f) return;
    if (ny < 1) {
        get_out_b(g, x, action);
        return;
    }
    if (nest.terrain[nx][ny] >= 0x30) {
        nest.exits[x][y]--;
        caste = (attr & 0x78) >> 3;
        if (caste == 5 || caste == 9) {
            ants.type[g.ant_index] -= 0x18;
            ants.mode[g.ant_index] = 4;
        }
        if (caste == 2 || caste == 6)
            ants.mode[g.ant_index] = 4;
        return;
    }
    if (is_dirt(nest.terrain[nx][ny])) return;
    life_destination(g, nest.life[x][y]) = 0;
    if ((nest.life[nx][ny] & 0x80)
        && (!is_yellow_ant(nest.life[nx][ny]) || g.player.color != 0)
        && check_nest_fight_b(g, nx, ny, newattr, action))
        return;
    ants.type[g.ant_index] = life_destination(g, nest.life[nx][ny]) = (ants.type[g.ant_index] & 0xf8) | dir;
    ants.x[g.ant_index] = nx;
    ants.y[g.ant_index] = ny;
    if (g.sim.rand64() > g.black.health)
        try_eat_food_b(g, nx, ny);
}

// recon: LeaveNestB (src/simulation/black_nest.c)
i16 leave_nest_b(Simulation& g, i16 x, i16 y) {
    identity::Watch record{g, identity::black, g.ant_index, Cause::none};
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    i16 dir;

    dir = ants.type[g.ant_index];
    ants.type[g.ant_index] = 0;
    if (nest.holes[x] == 0)
        make_new_hole(g, Side::black, x);
    if (exit_from_nest(g, nest.holes[x], x, g.sim.rand8() + (dir & 0xf8),
                    ants.mode[g.ant_index], ants.status[g.ant_index], identity::black)) {
        life_destination(g, nest.life[x][y]) = 0;
        return 1;
    }
    ants.type[g.ant_index] = dir;
    ants.mode[g.ant_index] = 0;
    return 0;
}

// recon: GetOutB (src/simulation/black_nest.c)
i16 get_out_b(Simulation& g, i16 x, StepInput action) {
    identity::Watch record{g, identity::black, g.ant_index, Cause::none};
    auto& nest = g.black.nest;
    auto& ants = nest.ants;
    i16 raw;

    if (nest.terrain[x][0] == 0x18) {
        raw = ants.type[g.ant_index];
        ants.type[g.ant_index] = 0;
        if (nest.holes[x] == 0)
            make_new_hole(g, Side::black, x);
        if (exit_from_nest(g, nest.holes[x], x, g.sim.rand8() + (raw & 0xf8),
                        ants.mode[g.ant_index], ants.status[g.ant_index], identity::black) != 0) {
            life_destination(g, nest.life[x][1]) = 0;
            return 1;
        }
        ants.type[g.ant_index] = raw;
        ants.mode[g.ant_index] = 0;
        return 0;
    }
    if (nest.exits[x][0] != 0)
        nest.exits[x][0]--;
    if (g.sim.rand2() != 0) {
        if (x > 0 && is_dirt(nest.terrain[x - 1][1]) != 0)
            dig_tile_them(g, Side::black, x - 1, 1);
    } else {
        if (x < 0x3f && is_dirt(nest.terrain[x + 1][1]) != 0)
            dig_tile_them(g, Side::black, x + 1, 1);
    }
    // At absorbing S=0 every retry goes north into this same non-hole.
    // Side digs cannot open it. DOS recurses until the stack check fails.
    const i16 retry = g.sim.rand8();
    if (!g.sim.state() && g.tables.dx[retry] == 0 && g.tables.dy[retry] == -1) {
        if (g.rules().stop_zero_retry) return 0;
        // stop: missing In GetOutB with S=0 and MapB[x][0] != 0x18, what is ExitMapB[x][0] at DOS stack failure?
        throw Fault("GetOutB: zero S state repeats a northward retry without a hole");
    }
    try_move_dir_b(g, x, 1, retry, action);
    return 0;
}

}  // namespace simant
