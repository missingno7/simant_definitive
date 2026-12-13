#include "simant/ant_lists.hpp"
#include "simant/black_nest.hpp"
#include "simant/digging.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/step.hpp"
#include "simant/red_nest.hpp"
#include "simant/strategy.hpp"
#include "simant/surface_ants.hpp"
#include "simant/yellow_ant.hpp"

namespace simant {

// recon: DoAntSimR (src/simulation/red_nest.c)
void do_ant_sim_r(Simulation& g, const Pending* resume) {
    auto& ants = g.red.nest.ants;
    i16 x;
    i16 y;
    i16 attr;

    g.ant_index = ants.end;
    if (resume) g.ant_index = resume->slot;
    if (resume && resume->role == 14 && g.red.fly_away > 100) {
        ants.mode[g.ant_index] = 15;
        if (g.ant_index < ants.end) identity::refresh(g, identity::red, g.ant_index);
    }
    while (g.ant_index > 0) {
        --g.ant_index;
#ifdef SIMANT_TEST_VISITS
        identity::visit(identity::red, g.ant_index);
#endif
        x = ants.x[g.ant_index];
        y = ants.y[g.ant_index];
        attr = ants.type[g.ant_index];
        if (attr != 0)
            do_nest_ant_r(g, x, y, attr);
        if (g.pending) {
            g.pending->slot = g.ant_index;
            return;
        }
    }
}

// recon: DoNestAntR (src/simulation/red_nest.c)
void do_nest_ant_r(Simulation& g, i16 x, i16 y, i16 attr) {
    identity::Watch record{g, identity::red, g.ant_index, Cause::none};
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    i16 caste;
    i16 task;
    i16 i;
    i16 t;

    caste = (attr & 0x78) >> 3;
    if (attr & 0x80) {
        t = ants.mode[g.ant_index];
        g.red.mode_counts[t]++;
        if (g.sim.rand256() == 0 && t != 9 && g.sim.rand32() > g.red.health) {
            ants.type[g.ant_index] = 0;
            nest.life[x][y] = 0;
            identity::remove(g, identity::red, g.ant_index, Cause::starvation);
            g.red.expired++;
            return;
        }
        switch (t.raw()) {
        case 0:  // random
            do_rand_r(g, x, y, attr, caste);
            break;
        case 1:  // nest
            do_nesting_r(g, x, y, attr, caste);
            break;
        case 2:  // forage
            do_dig_out_r(g, x, y, attr);
            break;
        case 3:  // return food
            do_food_in_r(g, x, y, attr);
            break;
        case 4:  // dig in
            do_dig_in_r(g, x, y, attr, caste);
            break;
        case 5:  // dig out
        case 6:  // recruit
        case 7:  // attack
            do_dig_out_r(g, x, y, attr);
            break;
        case 8:  // egg
            sim_egg_r(g, x, y);
            break;
        case 9:  // queen
            sim_queen_r(g, x, y, caste, attr);
            break;
        case 10:  // fight
            do_nest_fight_r(g, x, y);
            break;
        case 11:  // alarm
        case 12:  // defend
            do_dig_out_r(g, x, y, attr);
            break;
        case 13:  // rest
            do_rest_r(g, x, y, attr);
            break;
        case 14:  // reproductive loiter
            do_rand_r(g, x, y, attr, caste);
            if (g.pending) {
                g.pending->role = 14;
                return;
            }
            if (g.red.fly_away > 100)
                ants.mode[g.ant_index] = 15;
            break;
        case 15:  // reproductive exit
            do_dig_out_r(g, x, y, attr);
            break;
        case 16:  // reproductive fly
            do_dig_out_r(g, x, y, attr);
            break;
        case 17:  // drown
            do_drown_r(g, x, y, attr);
            break;
        default:
            do_rand_r(g, x, y, attr, caste);
            break;
        }
    } else {
        task = ants.mode[g.ant_index];
        g.black.mode_counts[task]++;
        if (attr < 8) {
            ants.type[g.ant_index] = 0;
            nest.life[ants.x[g.ant_index]][ants.y[g.ant_index]] = 0;
            return;
        }
        if (attr > 0x6f) {
            do_nest_fight_r(g, x, y);
            return;
        }
        caste = nest.life[x][y];
        if (caste > 0x80 && caste < 0xe8 && (i = find_nest_ant(nest, x, y, caste)) >= 0) {
            if (caste > 0xdf)
                kill_tail_r(g, i);
            if (caste < 0x88) {
                ants.mode[g.ant_index] = 3;
                ants.type[g.ant_index] |= 8;
                nest.life[x][y] = ants.type[g.ant_index];
                ants.type[i] = 0;
                identity::remove(g, identity::red, i, Cause::predation);
            } else {
                bool first;
                t = choose_winner(g, ants.type[i], attr, &first);
                ants.type[g.ant_index] = 0;
                ants.status[i] = t;
                nest.life[x][y] = ants.type[i] = (t & 0x80) + 0x70;
                ants.mode[i] = 10;
                identity::fight(g, identity::red, g.ant_index, i, first, false);
            }
            return;
        }
        switch (task.raw()) {
        case 6:  // recruit
            if (g.player.plane == 3)
                stay_in_r(g, x, y, attr);
            else
                raid_out_r(g, x, y, attr);
            break;
        case 7:  // attack
            raid_in_r(g, x, y, attr);
            break;
        default:
            raid_out_r(g, x, y, attr);
            break;
        }
    }
}

// recon: RaidInR (src/simulation/red_nest.c)
void raid_in_r(Simulation& g, i16 x, i16 y, i16 dir_hint) {
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    i16 dir;

    if (nest.terrain[x][y] >= 0x10 && nest.terrain[x][y] <= 0x13) {
        steal_food_r(g, x, y);
        ants.mode[g.ant_index] = 3;
        ants.type[g.ant_index] |= 8;
        nest.life[x][y] = ants.type[g.ant_index];
        return;
    }
    if (try_move_dir_r(g, x, y, (g.sim.below(3) + dir_hint - 2) & 7)) return;
    dir = get_enter_dir(g, nest, x, y, dir_hint & 7);
    if (dir < 0)
        dir = g.sim.below(8);
    if (try_move_dir_r(g, x, y, dir)) return;
    ants.mode[g.ant_index] = 1;
    nest.life[x][y] = ants.type[g.ant_index];
}

// recon: StayInR (src/simulation/red_nest.c)
void stay_in_r(Simulation& g, i16 x, i16 y, i16 dir_hint) {
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    i16 dir;

    if (nest.terrain[x][y] >= 0x10 && nest.terrain[x][y] <= 0x13) {
        steal_food_r(g, x, y);
        ants.mode[g.ant_index] = 3;
        ants.type[g.ant_index] |= 8;
        nest.life[x][y] = ants.type[g.ant_index];
        return;
    }
    dir = (g.sim.below(3) + dir_hint - 2) & 7;
    ants.type[g.ant_index] = (ants.type[g.ant_index] & 0xf8) | dir;
    if (try_move_dir_r(g, x, y, dir)) return;
    dir = get_enter_dir(g, nest, x, y, dir_hint & 7);
    if (dir < 0)
        dir = g.sim.below(8);
    if (try_move_dir_r(g, x, y, dir)) return;
    nest.life[x][y] = ants.type[g.ant_index];
}

// recon: RaidOutR (src/simulation/red_nest.c)
void raid_out_r(Simulation& g, i16 x, i16 y, i16 /*attr*/) {
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    i16 dir;

    dir = get_exit_dir(g, nest, x, y, 8);
    if (dir == 0)
        dir = g.sim.rand8();
    else
        dir--;
    if (try_move_dir_r(g, x, y, dir) == 0) {
        if (try_move_dir_r(g, x, y, g.sim.rand8()) == 0)
            nest.life[x][y] = ants.type[g.ant_index];
    }
}

// recon: DoRestR (src/simulation/red_nest.c)
void do_rest_r(Simulation& g, i16 x, i16 y, i16 attacker) {
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    i16 type;

    if (check_nest_fight_r(g, x, y, attacker)) return;
    nest.life[x][y] = ants.type[g.ant_index];
    if (g.sim.below(20) == 0) {
        type = ants.type[g.ant_index];
        ants.mode[g.ant_index] = get_new_mode(g, (type & 0x78) >> 3, type);
        return;
    }
    if (g.controls.silly != 0)
        notify(g, Event::Kind::rest, subject(g, 3, g.ant_index), cell_at(3, x, y));
}

// recon: DoDrownR (src/simulation/red_nest.c)
void do_drown_r(Simulation& g, i16 x, i16 y, i16 attr) {
    identity::Watch record{g, identity::red, g.ant_index, Cause::drowning};
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    if (nest.terrain[x][y] < 0x14) {
        ants.mode[g.ant_index] = get_new_mode_r(g, (attr & 0x78) >> 3);
        return;
    }
    attr = ((g.sim.below(3) + attr - 1) & 7) | (attr & 0xf8);
    ants.type[g.ant_index] = attr;
    nest.life[x][y] = attr;
    if (g.sim.below(100) == 0) {
        ants.type[g.ant_index] = nest.life[x][y] = 0;
        if (attr & 0x80)
            g.red.expired++;
        else
            g.black.expired++;
    }
}

// recon: DoRandR (src/simulation/red_nest.c)
void do_rand_r(Simulation& g, i16 x, i16 y, i16 attr, i16 mode_arg) {
    auto& ants = g.red.nest.ants;
    if (g.sim.rand32() == 0)
        ants.mode[g.ant_index] = get_new_mode_r(g, mode_arg);
    if (check_nest_fight_r(g, x, y, attr)) return;
    if (try_move_dir_r(g, x, y, attr & 7)) return;
    try_move_dir_r(g, x, y, g.sim.rand8());
}

// recon: DoNestFightR (src/simulation/red_nest.c)
void do_nest_fight_r(Simulation& g, i16 x, i16 y) {
    identity::Watch record{g, identity::red, g.ant_index, Cause::combat};
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    ants.type[g.ant_index] = (ants.type[g.ant_index] & 0xf8) + g.sim.below(7);
    nest.life[x][y] = ants.type[g.ant_index];
    if (g.sim.rand16() == 0) {
        ants.type[g.ant_index] = nest.life[x][y] = ants.status[g.ant_index];
        if ((ants.type[g.ant_index] & 0x78) == 0x60)
            make_new_tail_r(g, g.ant_index);
        if (!(ants.type[g.ant_index] & 0x80))
            ants.mode[g.ant_index] = 7;
        else
            ants.mode[g.ant_index] = g.tables.nest_fight_mode[(ants.type[g.ant_index] & 0x78) >> 3];
    } else if (g.controls.silly != 0)
        notify(g, Event::Kind::fight, subject(g, 3, g.ant_index), cell_at(3, x, y));
}

// recon: CheckNestFightR (src/simulation/red_nest.c)
i16 check_nest_fight_r(Simulation& g, i16 x, i16 y, i16 attacker) {
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    i16 ant;
    i16 index;
    i16 winner;

    ant = nest.life[x][y];
    if (ant > 7 && ant < 0x68) {
        index = find_nest_ant(nest, x, y, ant);
        if (index >= 0) {
            bool first;
            winner = choose_winner(g, ant, attacker, &first);
            ants.status[index] = winner;
            ants.type[index] = (winner & 0x80) + 0x70;
            nest.life[x][y] = (winner & 0x80) + 0x70;
            ants.mode[index] = 10;
            identity::fight(g, identity::red, g.ant_index, index, first, true);
            return 1;
        }
    } else if (is_yellow_ant(ant) && g.player.color == 0) {
        yellow_fight(g, 3, g.ant_index);
        return 1;
    }
    return 0;
}

// recon: DropFoodR (src/simulation/red_nest.c)
i16 drop_food_r(Simulation& g, i16 x, i16 y) {
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    i16 level;
    i16 result;

    result = 0;
    level = nest.terrain[x][y];
    if (level < 16) {
        nest.terrain[x][y] = 16;
        result = 1;
    } else if (level < 19) {
        nest.terrain[x][y]++;
        result = 1;
    }
    ++g.red.food;
    if (ants.type[g.ant_index] & 8)
        ants.type[g.ant_index] -= 8;
    return result;
}

// recon: SimEggR (src/simulation/red_nest.c)
void sim_egg_r(Simulation& g, i16 x, i16 y) {
    identity::Watch record{g, identity::red, g.ant_index, Cause::development};
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    i16 attr;
    i16 mode;
    i16 mask;

    attr = ants.type[g.ant_index];
    mode = -1;
    if (g.red.adults == 1)
        mask = 0x1f;
    else
        mask = 0x7f;
    if (!(g.clocks.cycle & mask)) {
        attr++;
        if ((attr & 0xf) == 8) {
            mode = g.tables.red_hatch_castes[((g.red.strategy % 7) << 3) + g.sim.rand8()];
            attr = (mode << 3) + 0x82;
            ants.mode[g.ant_index] = get_new_mode_r(g, mode);
        }
    }
    if (g.controls.silly != 0 && mode < 0)
        notify(g, Event::Kind::egg, subject(g, 3, g.ant_index), cell_at(3, x, y));
    nest.life[x][y] = attr;
    ants.type[g.ant_index] = attr;
    ants.status[g.ant_index] = 0;
}

// recon: SimQueenR (src/simulation/red_nest.c)
static void stamp_queen_r(Simulation& g, i16 x, i16 y, u8 type) {
    nest_life_byte(g, Side::red, x, y) = type;
    if (x >= 64) {
        track_queen_stamp(g.surface, x, y, type);
        identity::refresh(g, identity::surface, 64 * (x - 64) + y, Cause::stale_record);
    }
}

// recon: SimQueenR (src/simulation/red_nest.c)
void sim_queen_r(Simulation& g, i16 x, i16 y, i16 caste, i16 attr) {
    identity::Watch record{g, identity::red, g.ant_index, Cause::none};
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    i16 type;
    i16 nx;
    i16 ny;

    if (caste == 12) {
        if (g.sim.rand64() == 0) {
            if (g.red.health == 0) {
                stamp_queen_r(g, x, y, ants.type[g.ant_index] = 0);
                notify(g, Event::Kind::picture, subject(g, identity::red, g.ant_index),
                       cell_at(3, x, y), 0, 10016, 1);
                return;
            }
            if (queen_move_r(g, x, y, attr)) return;
        }
        type = ants.type[g.ant_index];
        if (lost_tail_r(g, x, y, type)) {
            type = 0;
            ants.type[g.ant_index] = 0;
            g.red.queens--;
        }
        stamp_queen_r(g, x, y, type);
        if (g.controls.silly != 0)
            notify(g, Event::Kind::queen, subject(g, 3, g.ant_index), cell_at(3, x, y));
    } else if (caste == 13) {
        type = ants.type[g.ant_index];
        stamp_queen_r(g, x, y, type);
        if (g.red.queens > 0 && lost_head_r(g, x, y, type)) {
            g.red.queens--;
            stamp_queen_r(g, x, y, ants.type[g.ant_index] = 0);
            return;
        }
        nx = x + g.tables.dx[(attr ^ 0xfc) & 7];
        ny = y + g.tables.dy[(attr ^ 0xfc) & 7];
        if (in_nest_bounds(nx, ny)) {
            g.red.last_egg[0] = nx;
            g.red.last_egg[1] = ny;
            if ((g.clocks.cycle & 0xf) == 0 && g.sim.rand128() <= g.red.health) {
                place_egg(g, Side::red, nx, ny, 0x81);
                dec_eat_r(g);
            }
        }
    }
}

// recon: QueenMoveR (src/simulation/red_nest.c)
i16 queen_move_r(Simulation& g, i16 x, i16 y, i16 dir_hint) {
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    i16 dir;
    i16 new_row;
    i16 new_col;
    i16 opp;
    i16 index;

    dir = get_best_dir(g, 3, x, y, nest.center_x, nest.center_y);
    if (dir < 0) {
        if (dir == -1) return 0;
        dir = g.sim.rand8();
    }
    if (y < 3 && (dir > 5 || dir < 3)) return 0;
    if (try_move_dir_r(g, x, y, dir) != 0) {
        opp = (dir_hint ^ 0xfc) & 7;
        new_col = x + g.tables.dx[opp];
        new_row = y + g.tables.dy[opp];
        stamp_queen_r(g, new_col, new_row, 0);
        index = find_nest_ant(nest, new_col, new_row, (dir_hint & 7) + 0xe8);
        if (index >= 0 && ants.type[index] != 0) {
            identity::link(g, identity::red, g.ant_index, index);
            ants.x[index] = x;
            ants.y[index] = y;
            ants.type[index] = dir - 0x18;
            stamp_queen_r(g, x, y, ants.type[index]);
        }
        return 1;
    }
    return 0;
}

// recon: MakeNewTailR (src/simulation/red_nest.c)
void make_new_tail_r(Simulation& g, i16 index) {
    auto& nest = g.red.nest;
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
    identity::link(g, identity::red, index, tail);
}

// recon: KillTailR (src/simulation/red_nest.c)
void kill_tail_r(Simulation& g, i16 index) {
    identity::remove(g, identity::red, index, Cause::combat);
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    ants.type[index] = 0;
    stamp_queen_r(g, ants.x[index], ants.y[index], 0);
}

// recon: LostHeadR (src/simulation/red_nest.c)
i16 lost_head_r(const Simulation& g, i16 x, i16 y, i16 attr) {
    auto& nest = g.red.nest;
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
    cell = nest_life_byte(g, Side::red, new_x, new_y);
    if (cell == head_marker) return 0;
    if (find_nest_ant(nest, new_x, new_y, head_marker) >= 0) return 0;
    return 1;
}

// recon: LostTailR (src/simulation/red_nest.c)
i16 lost_tail_r(const Simulation& g, i16 x, i16 y, i16 attr) {
    auto& nest = g.red.nest;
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
    cell = nest_life_byte(g, Side::red, new_x, new_y);
    if (cell == tail_marker) return 0;
    if (find_nest_ant(nest, new_x, new_y, tail_marker) >= 0) return 0;
    return 1;
}

// recon: TryMoveDirR (src/simulation/red_nest.c)
i16 try_move_dir_r(Simulation& g, i16 x, i16 y, i16 dir) {
    identity::Watch record{g, identity::red, g.ant_index, Cause::none};
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    i16 dx;
    i16 dy;

    if (dir < 0) return 0;
    dx = g.tables.dx[dir] + x;
    dy = g.tables.dy[dir] + y;
    if (dx > 0x3f) return 0;
    if (dx < 0) return 0;
    if (dy > 0x3f) return 0;
    if (dy < 1)
        return get_out_r(g, x);
    if (nest.terrain[dx][dy] >= 0x1c) return 0;
    nest.life[dx][dy] = (ants.type[g.ant_index] & 0xf8) | dir;
    stamp_queen_r(g, x, y, 0);
    ants.x[g.ant_index] = dx;
    ants.y[g.ant_index] = dy;
    ants.type[g.ant_index] = nest.life[dx][dy];
    return 1;
}

// recon: DoNestingR (src/simulation/red_nest.c)
void do_nesting_r(Simulation& g, i16 x, i16 y, i16 attr, i16 caste) {
    identity::Watch record{g, identity::red, g.ant_index, Cause::none};
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    i16 dir;
    i16 ant;
    i16 index;

    dir = attr & 7;
    if (caste == 1) {
        if (g.sim.rand4() == 0 && nest.terrain[x][y] < 0x10) {
            ants.type[g.ant_index] += 8;
            nest.life[x][y] = ants.type[g.ant_index];
            identity::drop(g, identity::red, g.ant_index);
            place_egg(g, Side::red, x, y, 0x82);
            identity::cancel(g, Cause::capacity);
            ants.status[g.ant_index] = 0;
            ants.mode[g.ant_index] = get_new_mode_r(g, caste);
            return;
        }
        if (g.sim.rand4() == 0 || (dir = get_enter_dir(g, nest, x, y, attr & 7)) < 0)
            dir = g.sim.rand8();
    } else if (caste == 2) {
        if (g.sim.rand4() == 0) {
            ant = nest.life[x][y];
            if (ant != 0 && (ant & 0x7f) < 8) {
                if ((index = find_nest_ant(nest, x, y, ant)) >= 0) {
                    identity::pickup(g, identity::red, index, identity::red, g.ant_index);
                    ants.type[index] = 0;
                    ants.type[g.ant_index] -= 8;
                    return;
                }
            } else if (g.sim.below(100) > g.red.health)
                try_eat_food_r(g, x, y);
            else
                ants.mode[g.ant_index] = get_new_mode_r(g, caste);
        }
        if (g.sim.rand4() != 0)
            dir = attr & 7;
        else
            dir = g.sim.rand8();
    } else
        ants.mode[g.ant_index] = get_new_mode_r(g, caste);
    if (try_move_dir_r(g, x, y, dir) == 0)
        try_move_dir_r(g, x, y, g.sim.rand8());
}

// recon: TryEatFoodR (src/simulation/red_nest.c)
void try_eat_food_r(Simulation& g, i16 y, i16 x) {
    auto& nest = g.red.nest;
    i16 threshold;
    i16 level;

    level = nest.terrain[y][x];
    if (level < 0x10 || level > 0x13) return;
    if (level == 0x10)
        nest.terrain[y][x] = g.sim.rand8();
    else
        nest.terrain[y][x]--;
    if (g.red.food > 0)
        g.red.food--;
    threshold = (g.red.adults + g.red.castes[2]) >> 4;
    g.red.eat_count += 5;
    if (threshold < g.red.eat_count) {
        g.red.eat_count = 0;
        if (g.red.health < 100)
            g.red.health++;
    }
}

// recon: EatFoodR (src/simulation/red_nest.c)
void eat_food_r(Simulation& g, i16 x, i16 y) {
    auto& nest = g.red.nest;
    if (nest.terrain[x][y] == 0x10)
        nest.terrain[x][y] = g.sim.rand8();
    else
        nest.terrain[x][y]--;
    if (g.red.food > 0)
        g.red.food--;
    g.red.eat_count += 5;
    if ((g.red.adults + g.red.castes[2]) >> 4 < g.red.eat_count) {
        g.red.eat_count = 0;
        if (g.red.health < 100)
            g.red.health++;
    }
}

// recon: StealFoodR (src/simulation/red_nest.c)
void steal_food_r(Simulation& g, i16 x, i16 y) {
    auto& nest = g.red.nest;
    if (nest.terrain[x][y] == 0x10)
        nest.terrain[x][y] = g.sim.rand8();
    else
        nest.terrain[x][y]--;
    if (g.red.food > 0)
        g.red.food--;
}

// recon: DecEatR (src/simulation/red_nest.c)
void dec_eat_r(Simulation& g) {
    --g.red.eat_count;
    if (g.red.eat_count < 0) {
        g.red.eat_count = g.red.adults >> 5;
        if (g.red.health > 0)
            --g.red.health;
    }
}

// recon: DoFoodInR (src/simulation/red_nest.c)
void do_food_in_r(Simulation& g, i16 x, i16 y, i16 attr) {
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    i16 dir;
    i16 newattr;
    i16 nx;
    i16 ny;

    dir = get_enter_dir(g, nest, x, y, attr & 7);
    if (dir < 0 || g.sim.rand16() == 0) {
        drop_food_r(g, x, y);
        if (g.sim.below(100) > g.red.health)
            eat_food_r(g, x, y);
        ants.mode[g.ant_index] = get_new_mode_r(g, (attr & 0x78) >> 3);
        return;
    }
    newattr = (attr & 0xf8) | dir;
    nest.life[x][y] = newattr;
    ants.type[g.ant_index] = newattr;
    nx = x + g.tables.dx[dir];
    ny = y + g.tables.dy[dir];
    if (nx > 0x3f || nx < 0 || ny > 0x3f) return;
    if (ny < 1) {
        get_out_r(g, x);
        return;
    }
    if (nest.terrain[nx][ny] >= 0x30) return;
    nest.life[x][y] = 0;
    if (check_nest_fight_r(g, nx, ny, newattr)) return;
    newattr = (ants.type[g.ant_index] & 0xf8) | dir;
    ants.type[g.ant_index] = newattr;
    nest.life[nx][ny] = newattr;
    ants.x[g.ant_index] = nx;
    ants.y[g.ant_index] = ny;
}

// recon: DoDigInR (src/simulation/red_nest.c)
void do_dig_in_r(Simulation& g, i16 x, i16 y, i16 attr, i16 caste) {
    identity::Watch record{g, identity::red, g.ant_index, Cause::none};
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    i16 dir;
    i16 newattr;
    i16 nx;
    i16 ny;

    if (caste != 2 && caste != 6) {
        ants.mode[g.ant_index] = get_new_mode_r(g, caste);
        return;
    }
    dir = get_enter_dir(g, nest, x, y, attr & 7);
    if (dir < 0)
        dir = g.sim.rand8();
    newattr = (attr & 0xf8) | dir;
    nest.life[x][y] = newattr;
    ants.type[g.ant_index] = newattr;
    if (y == 0x3f) {
        ants.mode[g.ant_index] = get_new_mode_r(g, caste);
        return;
    }
    ny = y + g.tables.dy[dir];
    nx = x + g.tables.dx[dir];
    if (nx > 0x3f || nx < 0 || ny > 0x3f) return;
    if (ny < 1) {
        get_out_r(g, x);
        return;
    }
    if (nest.terrain[nx][ny] >= 0x30) return;
    if (is_dirt(nest.terrain[nx][ny])) {
        if (dig_tile_them(g, Side::red, nx, ny)) {
            ants.type[g.ant_index] += 0x18;
            ants.mode[g.ant_index] = 5;
            play_sound(g, 0x12);
        } else {
            ants.mode[g.ant_index] = 0;
            return;
        }
    }
    nest.life[x][y] = 0;
    if (check_nest_fight_r(g, nx, ny, newattr)) return;
    newattr = (ants.type[g.ant_index] & 0xf8) | dir;
    ants.type[g.ant_index] = newattr;
    nest.life[nx][ny] = newattr;
    ants.x[g.ant_index] = nx;
    ants.y[g.ant_index] = ny;
    // Red diggers feed at the old coordinates, including before a transfer.
    if (g.sim.rand64() > g.red.health)
        try_eat_food_r(g, x, y);
    if (g.sim.rand4() == 0)
        fix_exit_map(g, nest, nx, ny);
    if (nest.terrain[nx][ny] == 0x14) {
        identity::refresh(g, identity::red, g.ant_index);
        identity::prepare(g, identity::take(g, identity::red, g.ant_index), Cause::arrival);
        nest.life[nx][ny] = ants.type[g.ant_index] = 0;
        newattr = 0x30 > (newattr & 0x7f) ? g.sim.rand8() + 0x90 : g.sim.rand8() + 0xb0;
        add_nest_ant(g, g.black.nest, nx, ny, newattr, 3, 0);
        identity::overwrite(g, identity::black, nx, ny);
        g.black.nest.life[nx][ny] = newattr;
        identity::transfer_tile(g, nx, ny, newattr);
    }
}

// recon: DoDigOutR (src/simulation/red_nest.c)
void do_dig_out_r(Simulation& g, i16 x, i16 y, i16 attr) {
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    i16 dir;
    i16 newattr;
    i16 nx;
    i16 ny;
    i16 caste;

    dir = get_exit_dir(g, nest, x, y, attr & 7);
    if (dir > 0)
        dir--;
    else
        dir = rand_turn(g, attr & 7);
    newattr = (attr & 0xf8) | dir;
    nest.life[x][y] = newattr;
    ants.type[g.ant_index] = newattr;
    nx = x + g.tables.dx[dir];
    ny = y + g.tables.dy[dir];
    if (nx < 0 || nx > 0x3f || ny > 0x3f) return;
    if (ny < 1) {
        get_out_r(g, x);
        return;
    }
    if (nest.terrain[nx][ny] >= 0x30) {
        if (nest.exits[x][y] != 0)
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
    nest.life[x][y] = 0;
    if (check_nest_fight_r(g, nx, ny, newattr)) return;
    ants.type[g.ant_index] = nest.life[nx][ny] = (ants.type[g.ant_index] & 0xf8) | dir;
    ants.x[g.ant_index] = nx;
    ants.y[g.ant_index] = ny;
    if (g.sim.rand64() > g.red.health)
        try_eat_food_r(g, x, y);
}

// recon: GetOutR (src/simulation/red_nest.c)
i16 get_out_r(Simulation& g, i16 x) {
    identity::Watch record{g, identity::red, g.ant_index, Cause::none};
    auto& nest = g.red.nest;
    auto& ants = nest.ants;
    i16 raw;

    if (nest.terrain[x][0] == 0x18) {
        raw = ants.type[g.ant_index];
        ants.type[g.ant_index] = 0;
        if (nest.holes[x] == 0)
            make_new_hole(g, Side::red, x);
        if (exit_from_nest(g, nest.holes[x], x, g.sim.rand8() + (raw & 0xf8),
                        ants.mode[g.ant_index], ants.status[g.ant_index], identity::red) != 0) {
            nest.life[x][1] = 0;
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
            dig_tile_them(g, Side::red, x - 1, 1);
    } else {
        if (x < 0x3f && is_dirt(nest.terrain[x + 1][1]) != 0)
            dig_tile_them(g, Side::red, x + 1, 1);
    }
    // At absorbing S=0 every retry goes north into this same non-hole.
    // Since side digs cannot open it, finish this attempt after the retry draw.
    const i16 retry = g.sim.rand8();
    if (!g.sim.state() && g.tables.dx[retry] == 0 && g.tables.dy[retry] == -1) return 0;
    try_move_dir_r(g, x, 1, retry);
    return 0;
}

}  // namespace simant
