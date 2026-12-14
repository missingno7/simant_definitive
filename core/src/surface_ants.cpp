#include "simant/lessons.hpp"
#include "simant/surface_ants.hpp"
#include "simant/ant_lists.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/pheromones.hpp"
#include "simant/red_initiator.hpp"
#include "simant/world_generation.hpp"
#include "simant/strategy.hpp"
#include "simant/yard.hpp"
#include "simant/creatures.hpp"
#include "simant/spider.hpp"
#include "simant/black_nest.hpp"
#include "simant/red_nest.hpp"
#include "simant/yellow_ant.hpp"

namespace simant {

// recon: DoAntSim (src/simulation/surface_ants.c)
void do_ant_sim(Simulation& g, StepInput action, const Pending* resume) {
    using Phase = Pending::Resume;
    if (g.pending) throw Fault("DoAntSim: resolve the outstanding decision first");
    if (!resume) {
        if (++g.clocks.cycle > 0x1000) g.clocks.cycle = 0;
        g.clocks.game_time++;
        if ((g.clocks.cycle & 0x3f) == 0) feed_ants(g);
        if ((g.clocks.cycle & 0x1f) == 0) do_smells(g, action);
    }

    // A transfer replaces the patch, including Cycle, but never restarts the
    // admitted step. Only the interrupted operation receives its saved locals.
    auto waiting = [&](Phase phase) {
        if (!g.pending) return false;
        g.pending->resume = phase;
        return true;
    };
    const auto start = resume ? resume->resume : Phase::yard;
    switch (start) {
    case Phase::yard:
        do_sim_yard(g, action, resume);
        if (g.pending) return; // footprint or payoff
        [[fallthrough]];
    case Phase::water:
        do_water(g);
        [[fallthrough]];
    case Phase::lion:
        if (start == Phase::lion) do_ant_lions(g, resume->slot);
        else do_ant_lions(g);
        if (waiting(Phase::lion)) return;
        [[fallthrough]];
    case Phase::spider:
        if (start == Phase::spider) finish_spider(g, *resume);
        else move_spider(g);
        if (waiting(Phase::spider)) return;
        if (g.clocks.cycle & 1) do_pillar(g);
        get_strategy(g);
        clear_mode_pop(g);
        [[fallthrough]];
    case Phase::surface:
        do_ant_sim_a(g, start == Phase::surface ? resume : nullptr);
        if (waiting(Phase::surface)) return;
        [[fallthrough]];
    case Phase::black:
        do_ant_sim_b(g, start == Phase::black ? resume : nullptr);
        if (waiting(Phase::black)) return;
        [[fallthrough]];
    case Phase::red:
        do_ant_sim_r(g, start == Phase::red ? resume : nullptr);
        if (waiting(Phase::red)) return;
        do_ant_sim_y(g);
        if (waiting(Phase::health)) return;
        [[fallthrough]];
    case Phase::health:
        tally_mode_pop(g);
        do_ant_move_y(g);
        if (waiting(Phase::movement)) return;
        [[fallthrough]];
    case Phase::movement:
        if (start == Phase::movement && resume->decision.cause == DeathCause::combat) {
            g.player.started_fight = 0;
            reset_yellow_vars(g, g.player.plane, g.player.x, g.player.y);
        }
        feedback(g, action);
        if (g.over) {
            const Side winner = g.black_won ? Side::black : Side::red;
            notify(g, Result{winner}, {}, patch_at(g));
            g.pending = Pending{{Decision::Kind::result, ++g.decisions, {}, patch_at(g), {}, winner}};
        }
        g.dirty = 1;
        break;
    case Phase::complete:
        throw Fault("DoAntSim: completed step cannot resume");
    }
}

// recon: DoSmells (src/simulation/surface_ants.c)
void do_smells(Simulation& g, StepInput action) {
    switch (((g.clocks.cycle & 0x60) >> 5).raw()) {
    case 0:
        compact_surface_list(g);
        full_count(g, action);
        history_update(g);
        smooth_alarm(g);
        break;
    case 1:
        compact_nest_list(g, g.black.nest);
        fill_holes(g, g.black);
        decay_home_scent(g.black);
        decay_black_trail(g);
        break;
    case 2:
        full_count(g, action);
        history_update(g);
        smooth_alarm(g);
        break;
    case 3:
        compact_nest_list(g, g.red.nest);
        fill_holes(g, g.red);
        decay_home_scent(g.red);
        decay_red_trail(g);
        break;
    }
}

// recon: ClrModePop (src/simulation/surface_ants.c)
void clear_mode_pop(Simulation& g) {
    i16 i;

    for (i = 0; i < 20; i++) {
        g.black.mode_counts[i] = 0;
        g.red.mode_counts[i] = 0;
    }
    if (g.black.fly_away)
        --g.black.fly_away;
    if (g.red.fly_away)
        --g.red.fly_away;
}

// recon: TallyModePop (src/simulation/surface_ants.c)
void tally_mode_pop(Simulation& g) {
    g.black.activity_counts[0] = g.black.mode_counts[2] + g.black.mode_counts[3];
    g.black.activity_counts[1] = g.black.mode_counts[4] + g.black.mode_counts[5];
    g.black.activity_counts[2] = g.black.mode_counts[1];
    g.black.activity_counts[3] = g.black.mode_counts[7];
    g.black.activity_counts[4] = g.black.mode_counts[12];
    g.black.activity_counts[5] = g.black.mode_counts[6];
    g.red.activity_counts[0] = g.red.mode_counts[2] + g.red.mode_counts[3];
    g.red.activity_counts[1] = g.red.mode_counts[4] + g.red.mode_counts[5];
    g.red.activity_counts[2] = g.red.mode_counts[1];
    g.red.activity_counts[3] = g.red.mode_counts[7];
    g.red.activity_counts[4] = g.red.mode_counts[12];
    g.red.activity_counts[5] = g.red.mode_counts[6];
    if (g.red.mode_counts[19] < 1)
        make_red_initiator(g);
}

// recon: FeedAnts (src/simulation/surface_ants.c)
void feed_ants(Simulation& g) {
    if (g.controls.always_healthy == 0) {
        if (--g.black.health < 0)
            g.black.health = 0;
    }
    if (--g.red.health < 0)
        g.red.health = 0;
    if (g.type == game_type::experimental)
        return;
    if (g.surface.food >= g.surface.next_feed)
        return;
    add_food(g, 0x96, 1);
    g.surface.next_feed = g.sim.below(0x32) + 1;
}

// recon: DoRepoLoit, DoRepoExit (src/simulation/surface_ants.c)
static void finish_flight(Simulation& g, i16 index, i16 role) {
    auto& ants = g.surface.ants;
    const i16 timer = (ants.type[index] & 0x80) ? g.red.fly_away : g.black.fly_away;
    if (role == 14) {
        if (timer > 100) ants.mode[g.ant_index] = 15;
    } else if (timer && (timer == 1 || !g.sim.below(timer))) {
        ants.mode[g.ant_index] = 16;
    }
}

// recon: DoAntSimA (src/simulation/surface_ants.c)
void do_ant_sim_a(Simulation& g, const Pending* resume) {
    auto& ants = g.surface.ants;
    i16 t;
    i16 mode;

    g.ant_index = ants.end;
    if (resume) g.ant_index = resume->slot;
    if (resume && (resume->role == 14 || resume->role == 15)) {
        finish_flight(g, g.ant_index, resume->role);
        if (g.ant_index < ants.end) identity::refresh(g, identity::surface, g.ant_index);
    }
    while (g.ant_index > 0) {
        g.ant_index--;
#ifdef SIMANT_TEST_VISITS
        identity::visit(identity::surface, g.ant_index);
#endif
        if (g.sim.rand256() == 0) {
            t = ants.type[g.ant_index];
            if (t) {
                if (t & 0x80)
                    t = g.red.health;
                else
                    t = g.black.health;
                if (g.sim.rand32() > t) {
                    dead_ant_here(g, ants.x[g.ant_index], ants.y[g.ant_index],
                                  ants.type[g.ant_index] & 0x80);
                    clear_surface_slot(g.surface, g.ant_index);
                    identity::remove(g, identity::surface, g.ant_index, Cause::starvation);
                    // DOS charges surface expiration to black even for a red ant.
                    g.black.expired++;
                }
            }
        }
        t = ants.type[g.ant_index];
        if (t == 0)
            continue;
        identity::Watch record{g, identity::surface, g.ant_index};
        mode = ants.mode[g.ant_index];
        // DoAntSimA.high-mode. QEEN overwrites surface modes with its head
        // and tail. Count the surviving ant, then fall through the switch.
        if (mode == 226) {
            // There is no defined red counter for this corrupt stamp.
            if (!(t & 0x80)) ++g.creatures.sow_y[2];
        } else if (mode == 234) {
            if (t & 0x80) {
                auto& bytes = g.black.swarm_x;
                if (++bytes[0] == 0) ++bytes[1];
            } else ++g.black_mode_residue;
        } else if (t & 0x80)
            g.red.mode_counts[mode]++;
        else
            g.black.mode_counts[mode]++;
        switch (mode.raw()) {
        case 0:
            do_rand_ant_a(g, g.ant_index);
            break;
        case 1:
        case 4:
            do_to_nest_ant(g, g.ant_index);
            break;
        case ant_ids::forage_mode.raw():
            do_forage_ant(g, g.ant_index);
            break;
        case 3:
            do_return_food_ant(g, g.ant_index);
            break;
        case 5:
            do_dig_out_ant_a(g, g.ant_index);
            break;
        case 6:
            do_recruit_ant(g, g.ant_index);
            break;
        case 7:
            do_attack_ant(g, g.ant_index);
            break;
        case 8:
            sim_egg_a(g, g.ant_index);
            break;
        case ant_ids::queen_mode.raw():
            sim_queen_a(g, g.ant_index);
            break;
        case 10:
            do_fight_a(g, g.ant_index);
            break;
        case 11:
            do_to_alarm(g, g.ant_index);
            break;
        case 12:
            do_defend_nest(g, g.ant_index);
            break;
        case 13:
            do_rest_ant(g, g.ant_index);
            break;
        case 14:
            do_repo_loit(g, g.ant_index);
            break;
        case 15:
            do_repo_exit(g, g.ant_index);
            break;
        case 16:
            do_repo_fly(g, g.ant_index);
            break;
        case 19:
            do_red_initiator(g, g.ant_index);
            break;
        }
        if (g.pending) {
            g.pending->slot = g.ant_index;
            g.pending->role = mode;
            return;
        }
    }
}

// recon: SimEggA (src/simulation/surface_ants.c)
void sim_egg_a(Simulation& g, i16 index) {
    auto& ants = g.surface.ants;
    i16 x;
    i16 y;
    u8 type;

    x = ants.x[index];
    y = ants.y[index];
    type = ants.type[index];
    surface_destination(g, x, y) = type;
    if (g.sim.below(200) == 0) {
        clear_surface_slot(g.surface, index);
        identity::remove(g, identity::surface, index, Cause::death);
        surface_destination(g, x, y) = 0;
    }
}

// recon: SimQueenA (src/simulation/surface_ants.c)
void sim_queen_a(Simulation& g, i16 index) {
    auto& ants = g.surface.ants;
    i16 x;
    i16 y;
    i16 type;

    x = ants.x[index];
    y = ants.y[index];
    type = ants.type[index];
    surface_destination(g, x, y) = type;
    if ((type & 0x7f) > 0x67) {
        if (lost_head_a(g, x, y, type)) {
            surface_destination(g, x, y) = 0;
            clear_surface_slot(g.surface, index);
            identity::remove(g, identity::surface, index, Cause::death);
        }
    }
}

// recon: LostHeadA (src/simulation/surface_ants.c)
i16 lost_head_a(const Simulation& g, i16 x, i16 y, i16 life) {
    i16 row;
    i16 column;

    row = x + g.tables.dx[life & 7];
    column = y + g.tables.dy[life & 7];
    if (surface_life_byte(g, row, column) - life == -8)
        return 0;
    if (find_surface_ant(g, row, column) >= 0)
        return 0;
    return 1;
}

// recon: DoRestAnt (src/simulation/surface_ants.c)
void do_rest_ant(Simulation& g, i16 index) {
    auto& ants = g.surface.ants;
    i16 x;
    i16 y;

    x = ants.x[index];
    y = ants.y[index];
    if (is_surface_hole(g, x, y) == 1)
        go_in_nest(g, x, y, index);
    else if (g.sim.rand4() == 0)
        ants.mode[index] = ant_ids::forage_mode;
    else if (g.controls.silly == 1)
        notify(g, Resting{}, subject(g, 1, index), cell_at(1, x, y));
}

// recon: DoRepoLoit (src/simulation/surface_ants.c)
void do_repo_loit(Simulation& g, i16 index) {
    if (g.sim.rand2())
        do_rand_ant_aa(g, index);
    else
        do_to_nest_ant(g, index);
    if (!g.pending) finish_flight(g, index, 14);
}

// recon: DoRepoExit (src/simulation/surface_ants.c)
void do_repo_exit(Simulation& g, i16 index) {
    auto& ants = g.surface.ants;
    i16 scent;

    if (ants.type[index] & 0x80)
        scent = scent_at(g, Scent::red_home, ants.x[index], ants.y[index]);
    else
        scent = scent_at(g, Scent::black_home, ants.x[index], ants.y[index]);
    if (scent < 100)
        do_to_nest_ant(g, index);
    else
        do_rand_ant_aa(g, index);
    if (!g.pending) finish_flight(g, index, 15);
}

// recon: DoRepoFly (src/simulation/surface_ants.c)
void do_repo_fly(Simulation& g, i16 index) {
    auto& ants = g.surface.ants;
    i16 red;

    red = ants.type[index] & 0x80;
    if (g.sim.rand32() == 0) {
        if ((red == 0 && g.black.swarm_count < 50) || (red != 0 && g.red.swarm_count < 50)) {
            clear_surface_slot(g.surface, index);
            identity::remove(g, identity::surface, index, g.type == game_type::full ? Cause::aggregation : Cause::flight);
            surface_destination(g, ants.x[index], ants.y[index]) = 0;
            if (g.type == game_type::full) {
                if (red == 0)
                    g.black.swarm_count++;
                else
                    g.red.swarm_count++;
                if (g.sim.rand16() == 0) {
                    if (red == 0) {
                        g.black.stored_queens++;
                    } else
                        g.red.stored_queens++;
                }
            }
        }
    }
}

// recon: DoDefendNest (src/simulation/surface_ants.c)
void do_defend_nest(Simulation& g, i16 index) {
    auto& ants = g.surface.ants;
    i16 scent;

    if (ants.type[index] & 0x80)
        scent = scent_at(g, Scent::red_home, ants.x[index], ants.y[index]);
    else
        scent = scent_at(g, Scent::black_home, ants.x[index], ants.y[index]);
    if (scent < 0x6e)
        do_to_nest_ant(g, index);
    else
        do_rand_ant_aa(g, index);
}

// recon: DoRandAntA (src/simulation/surface_ants.c)
void do_rand_ant_a(Simulation& g, i16 index) {
    auto& ants = g.surface.ants;
    i16 x;
    i16 y;
    i16 attribute;
    i16 tile;
    i16 flags;
    i16 caste;
    i16 dir;
    i16 nx;
    i16 ny;

    x = ants.x[index];
    y = ants.y[index];
    attribute = ants.type[index];
    if (is_surface_hole(g, x, y)) {
        go_in_nest(g, x, y, index);
        return;
    }
    flags = attribute & 0xf8;
    caste = (attribute & 0x78) >> 3;
    dir = get_rand_dir(g, x, y, attribute & 7);
    nx = x + g.tables.dx[dir];
    ny = y + g.tables.dy[dir];
    tile = surface_map_byte(g, nx, ny);
    if (is_surface_food(g, tile) == 1) {
        if (caste == 6 || caste == 2) {
            ants.type[index] = dir | flags | 8;
            surface_destination(g, x, y) = ants.type[index];
            ants.mode[index] = 3;
            pickup_surface_food(g, nx, ny);
            ants.status[index] = 200;
            return;
        }
    } else if (tile > g.surface.barrier) {
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    tile = surface_life_byte(g, nx, ny);
    if (tile == 0) {
        ants.type[index] = surface_destination(g, nx, ny) = dir | flags;
        surface_destination(g, x, y) = 0;
        move_surface_slot(g.surface, index, nx, ny);
        if (ants.status[index] != 0) {
            ants.status[index]--;
            if (attribute & 0x80)
                jam_scent(g, Scent::red_home, nx, ny, ants.status[index]);
            else
                jam_scent(g, Scent::black_home, nx, ny, ants.status[index]);
        }
        dec_trail(g, nx, ny, attribute & 0x80);
        if (g.sim.rand8() == 0 && (caste == 6 || caste == 2))
            ants.mode[index] = ant_ids::forage_mode;
        return;
    }
    if (is_yellow_ant(tile) == 1) {
        if ((g.player.color ^ attribute) & 0x80) {
            yellow_fight(g, 1, index);
            return;
        }
        if (g.player.wants_food == 1) {
            ants.type[index] = dir | flags;
            surface_destination(g, x, y) = ants.type[index];
            do_troph(g, x, y, dir);
        }
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    if (((tile ^ attribute) & 0x80) == 0) {
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        ants.mode[index] = get_new_mode(g, caste, attribute);
        return;
    }
    start_fight_a(g, index, x, y, nx, ny);
}

// recon: DoRandAntAA (src/simulation/surface_ants.c)
void do_rand_ant_aa(Simulation& g, i16 index) {
    auto& ants = g.surface.ants;
    i16 x;
    i16 y;
    i16 tile;
    i16 attribute;
    i16 flags;
    i16 dir;
    i16 nx;
    i16 ny;

    x = ants.x[index];
    y = ants.y[index];
    attribute = ants.type[index];
    if (is_surface_hole(g, x, y)) {
        go_in_nest(g, x, y, index);
        return;
    }
    flags = attribute & 0xf8;
    dir = get_rand_dir(g, x, y, attribute & 7);
    nx = x + g.tables.dx[dir];
    ny = y + g.tables.dy[dir];
    if (surface_map_byte(g, nx, ny) > g.surface.barrier) {
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    tile = surface_life_byte(g, nx, ny);
    if (tile == 0) {
        ants.type[index] = surface_destination(g, nx, ny) = dir | flags;
        surface_destination(g, x, y) = 0;
        move_surface_slot(g.surface, index, nx, ny);
        return;
    }
    if (is_yellow_ant(tile) == 1) {
        if ((g.player.color ^ attribute) & 0x80) {
            yellow_fight(g, 1, index);
            return;
        }
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    if (((attribute ^ tile) & 0x80) == 0) {
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    start_fight_a(g, index, x, y, nx, ny);
}

// recon: DoDigOutAntA (src/simulation/surface_ants.c)
void do_dig_out_ant_a(Simulation& g, i16 index) {
    auto& ants = g.surface.ants;
    i16 x;
    i16 y;
    i16 attribute;
    i16 flags;
    i16 digmode;
    i16 dirindex;
    i16 bdir;
    i16 nx;
    i16 ny;

    x = ants.x[index];
    y = ants.y[index];
    attribute = ants.type[index];
    flags = attribute & 0xf8;
    digmode = (attribute & 0x78) >> 3;
    dirindex = g.tables.turn[attribute & 7][g.sim.rand8()];
    bdir = bounce(g, x, y);
    if (bdir != 0)
        dirindex = (bdir - 1) & 7;
    nx = x + g.tables.dx[dirindex];
    ny = y + g.tables.dy[dirindex];
    if (digmode != 5 && digmode != 9) {
        ants.mode[index] = get_new_mode(g, digmode, attribute);
        ants.status[index] = 0;
        return;
    }
    if (g.sim.rand8() == 0) {
        ants.type[index] -= 0x18;
        ants.mode[index] = get_new_mode(g, digmode, attribute);
        ants.status[index] = 0;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    if (surface_map_byte(g, nx, ny) > g.surface.barrier) {
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    if (surface_life_byte(g, nx, ny) == 0) {
        ants.type[index] = surface_destination(g, nx, ny) = dirindex | flags;
        surface_destination(g, x, y) = 0;
        move_surface_slot(g.surface, index, nx, ny);
    } else {
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    if (ants.status[index] != 0) {
        ants.status[index]--;
        if (attribute & 0x80)
            jam_scent(g, Scent::red_home, nx, ny, ants.status[index]);
        else
            jam_scent(g, Scent::black_home, nx, ny, ants.status[index]);
    }
}

// recon: DoToNestAnt (src/simulation/surface_ants.c)
void do_to_nest_ant(Simulation& g, i16 index) {
    auto& ants = g.surface.ants;
    i16 x;
    i16 y;
    i16 attribute;
    i16 tile;
    i16 flags;
    i16 caste;
    i16 dir;
    i16 nx;
    i16 ny;

    x = ants.x[index];
    y = ants.y[index];
    attribute = ants.type[index];
    if (is_surface_hole(g, x, y)) {
        go_in_nest(g, x, y, index);
        return;
    }
    flags = attribute & 0xf8;
    caste = (attribute & 0x78) >> 3;
    dir = get_nest_dir(g, x, y, attribute & 7, attribute);
    nx = x + g.tables.dx[dir];
    ny = y + g.tables.dy[dir];
    tile = surface_map_byte(g, nx, ny);
    if (is_surface_food(g, tile) == 1) {
        if (caste == 6 || caste == 2) {
            ants.type[index] = dir | flags | 8;
            surface_destination(g, x, y) = ants.type[index];
            ants.mode[index] = 3;
            pickup_surface_food(g, nx, ny);
            ants.status[index] = 200;
            return;
        }
    } else if (tile > g.surface.barrier) {
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    tile = surface_life_byte(g, nx, ny);
    if (tile == 0) {
        ants.type[index] = surface_destination(g, nx, ny) = dir | flags;
        surface_destination(g, x, y) = 0;
        move_surface_slot(g.surface, index, nx, ny);
        if (ants.status[index] != 0) {
            ants.status[index]--;
            if (attribute & 0x80)
                jam_scent(g, Scent::red_home, nx, ny, ants.status[index]);
            else
                jam_scent(g, Scent::black_home, nx, ny, ants.status[index]);
        }
        return;
    }
    if (is_yellow_ant(tile) == 1) {
        if ((g.player.color ^ attribute) & 0x80) {
            yellow_fight(g, 1, index);
            return;
        }
        if (g.player.wants_food == 1) {
            ants.type[index] = dir | flags;
            surface_destination(g, x, y) = ants.type[index];
            do_troph(g, x, y, dir);
        }
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    if (((tile ^ attribute) & 0x80) == 0) {
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    start_fight_a(g, index, x, y, nx, ny);
}

// recon: DoToAlarm (src/simulation/surface_ants.c)
void do_to_alarm(Simulation& g, i16 index) {
    auto& ants = g.surface.ants;
    i16 x;
    i16 y;
    i16 tile;
    i16 attribute;
    i16 flags;
    i16 dir;
    i16 nx;
    i16 ny;

    x = ants.x[index];
    y = ants.y[index];
    attribute = ants.type[index];
    if (is_surface_hole(g, x, y)) {
        go_in_nest(g, x, y, index);
        return;
    }
    flags = attribute & 0xf8;
    if (scent_at(g, Scent::alarm, x, y) == 0 && g.sim.rand4() == 0) {
        surface_destination(g, x, y) = ants.type[index];
        ants.mode[index] = get_new_mode(g, (attribute & 0x78) >> 3, attribute);
        return;
    }
    dir = get_alarm_dir(g, x, y, attribute & 7);
    nx = x + g.tables.dx[dir];
    ny = y + g.tables.dy[dir];
    if (surface_map_byte(g, nx, ny) > g.surface.barrier) {
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    tile = surface_life_byte(g, nx, ny);
    if (tile == 0) {
        ants.type[index] = surface_destination(g, nx, ny) = dir | flags;
        surface_destination(g, x, y) = 0;
        move_surface_slot(g.surface, index, nx, ny);
        return;
    }
    if (is_yellow_ant(tile) == 1) {
        if ((g.player.color ^ attribute) & 0x80) {
            yellow_fight(g, 1, index);
            return;
        }
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    if (((tile ^ attribute) & 0x80) == 0) {
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    start_fight_a(g, index, x, y, nx, ny);
}

// recon: DoReturnFoodAnt (src/simulation/surface_ants.c)
void do_return_food_ant(Simulation& g, i16 index) {
    auto& ants = g.surface.ants;
    i16 x;
    i16 y;
    i16 attribute;
    i16 flags;
    i16 ndir;
    i16 nx;
    i16 ny;

    x = ants.x[index];
    y = ants.y[index];
    attribute = ants.type[index];
    if (is_surface_hole(g, x, y)) {
        go_in_nest(g, x, y, index);
        return;
    }
    flags = attribute & 0xf8;
    ndir = get_nest_dir(g, x, y, attribute & 7, attribute);
    nx = x + g.tables.dx[ndir];
    ny = y + g.tables.dy[ndir];
    if (surface_map_byte(g, nx, ny) > g.surface.barrier) {
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    // A returning carrier overwrites even an occupied destination.
    ants.type[index] = surface_destination(g, nx, ny) = ndir | flags;
    surface_destination(g, x, y) = 0;
    move_surface_slot(g.surface, index, nx, ny);
    if (ants.status[index] != 0) {
        ants.status[index]--;
        if (attribute & 0x80)
            jam_scent(g, Scent::red_trail, nx, ny, ants.status[index]);
        else
            jam_scent(g, Scent::black_trail, nx, ny, ants.status[index]);
    }
}

// recon: DoForageAnt (src/simulation/surface_ants.c)
void do_forage_ant(Simulation& g, i16 index) {
    auto& ants = g.surface.ants;
    i16 x;
    i16 y;
    i16 attribute;
    i16 tile;
    i16 flags;
    i16 caste;
    i16 dir;
    i16 nx;
    i16 ny;

    x = ants.x[index];
    y = ants.y[index];
    attribute = ants.type[index];
    if (is_surface_hole(g, x, y)) {
        go_in_nest(g, x, y, index);
        return;
    }
    if (g.sim.rand32() == 0) {
        ants.mode[index] = 13;
        return;
    }
    flags = attribute & 0xf8;
    caste = (attribute & 0x78) >> 3;
    if (scent_at(g, Scent::alarm, x, y) != 0) {
        ants.mode[index] = 11;
        return;
    }
    if (caste != 6 && caste != 2) {
        ants.mode[index] = get_new_mode(g, caste, attribute);
        ants.status[index] = 0;
        return;
    }
    dir = get_forage_dir(g, x, y, attribute & 7, attribute);
    if (dir < 0) {
        if (g.sim.rand8())
            ants.mode[index] = 0;
        else
            ants.mode[index] = get_new_mode(g, caste, attribute);
        ants.status[index] = 0;
        // The original halves here and again inside DecTSmell.
        dec_trail(g, x >> 1, y >> 1, attribute & 0x80);
        return;
    }
    nx = x + g.tables.dx[dir];
    ny = y + g.tables.dy[dir];
    tile = surface_map_byte(g, nx, ny);
    if (is_surface_food(g, tile) == 1) {
        ants.type[index] = dir | flags | 8;
        surface_destination(g, x, y) = ants.type[index];
        ants.mode[index] = 3;
        pickup_surface_food(g, nx, ny);
        ants.status[index] = 200;
        return;
    }
    if (tile > g.surface.barrier) {
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        if (g.sim.rand16() == 0) {
            ants.mode[index] = get_new_mode(g, caste, attribute);
            ants.status[index] = 0;
        }
        return;
    }
    tile = surface_life_byte(g, nx, ny);
    if (tile == 0) {
        ants.type[index] = surface_destination(g, nx, ny) = dir | flags;
        surface_destination(g, x, y) = 0;
        move_surface_slot(g.surface, index, nx, ny);
        if (ants.status[index] != 0) {
            ants.status[index]--;
            if (attribute & 0x80)
                jam_scent(g, Scent::red_home, nx, ny, ants.status[index]);
            else
                jam_scent(g, Scent::black_home, nx, ny, ants.status[index]);
        }
        dec_trail(g, nx, ny, attribute & 0x80);
        return;
    }
    if (is_yellow_ant(tile) == 1) {
        if ((g.player.color ^ attribute) & 0x80) {
            yellow_fight(g, 1, index);
            return;
        }
        if (g.player.wants_food == 1) {
            ants.type[index] = dir | flags;
            surface_destination(g, x, y) = ants.type[index];
            do_troph(g, x, y, dir);
        }
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    if (((tile ^ attribute) & 0x80) == 0) {
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    start_fight_a(g, index, x, y, nx, ny);
}

// recon: DoRecruitAnt (src/simulation/surface_ants.c)
void do_recruit_ant(Simulation& g, i16 index) {
    auto& ants = g.surface.ants;
    i16 x;
    i16 y;
    i16 tile;
    i16 attribute;
    i16 flags;
    i16 dir;
    i16 nx;
    i16 ny;

    x = ants.x[index];
    y = ants.y[index];
    attribute = ants.type[index];
    if (is_surface_hole(g, x, y)) {
        go_in_nest(g, x, y, index);
        return;
    }
    flags = attribute & 0xf8;
    if (scent_at(g, Scent::alarm, x, y) != 0)
        dir = get_alarm_dir(g, x, y, attribute & 7);
    else if (attribute > 0x7f)
        dir = get_red_defend_dir(g, x, y, attribute & 7);
    else
        dir = get_defend_dir(g, x, y, attribute & 7);
    nx = x + g.tables.dx[dir];
    ny = y + g.tables.dy[dir];
    if (surface_map_byte(g, nx, ny) > g.surface.barrier) {
        ants.type[index] = g.sim.rand8() | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    tile = surface_life_byte(g, nx, ny);
    if (tile == 0) {
        ants.type[index] = surface_destination(g, nx, ny) = dir | flags;
        surface_destination(g, x, y) = 0;
        move_surface_slot(g.surface, index, nx, ny);
        return;
    }
    if (is_yellow_ant(tile)) {
        if ((g.player.color ^ attribute) & 0x80) {
            yellow_fight(g, 1, index);
            return;
        }
        if (g.player.wants_food) {
            ants.type[index] = dir | flags;
            surface_destination(g, x, y) = ants.type[index];
            do_troph(g, x, y, dir);
        }
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    if (((tile ^ attribute) & 0x80) == 0) {
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    start_fight_a(g, index, x, y, nx, ny);
}

// recon: GoInNest (src/simulation/surface_ants.c)
void go_in_nest(Simulation& g, i16 x, i16 y, i16 index) {
    auto& ants = g.surface.ants;
    if (x < 0x40) {
        if (g.black.nest.ants.end >= ant_ids::nest_limit)
            compact_nest_list(g, g.black.nest);
        if (g.black.nest.ants.end >= ant_ids::nest_limit)
            return;
        identity::prepare(g, identity::take(g, identity::surface, index), Cause::arrival);
        add_nest_ant(g, g.black.nest, y, 1, (ants.type[index] & 0xf8) + 4, ants.mode[index],
                     ants.status[index]);
        if (g.black.nest.holes[y] != 0)
            dig_tile(g, Side::black, y, 1);
    } else {
        if (g.red.nest.ants.end >= ant_ids::nest_limit)
            compact_nest_list(g, g.red.nest);
        if (g.red.nest.ants.end >= ant_ids::nest_limit)
            return;
        identity::prepare(g, identity::take(g, identity::surface, index), Cause::arrival);
        add_nest_ant(g, g.red.nest, y, 1, (ants.type[index] & 0xf8) + 4, ants.mode[index],
                     ants.status[index]);
        if (g.red.nest.holes[y] != 0)
            dig_tile(g, Side::red, y, 1);
    }
    clear_surface_slot(g.surface, index);
    surface_destination(g, x, y) = 0;
}

// recon: StartFightA (src/simulation/surface_ants.c)
void start_fight_a(Simulation& g, i16 ant, i16 x, i16 y, i16 nx, i16 ny) {
    auto& ants = g.surface.ants;
    i16 loser;
    i16 type;
    i16 winner;

    type = ants.type[ant];
    clear_surface_slot(g.surface, ant);
    surface_destination(g, x, y) = 0;
    loser = find_surface_ant(g, nx, ny);
    if (loser >= 0) {
        bool first;
        winner = choose_winner(g, ants.type[loser], type, &first);
        ants.type[loser] = (winner & 0x80) + 0x70;
        surface_destination(g, nx, ny) = (winner & 0x80) + 0x70;
        ants.mode[loser] = 10;
        ants.status[loser] = winner;
        identity::fight(g, identity::surface, ant, loser, first, false);
        alarm_here2(g, nx, ny, 0x28);
    } else identity::remove(g, identity::surface, ant, Cause::combat);
}

// recon: GetWinner (src/simulation/surface_ants.c)
i16 get_winner(Simulation& g, i16 a, i16 b) {
    return choose_winner(g, a, b, nullptr);
}

// recon: GetWinner (src/simulation/surface_ants.c)
i16 choose_winner(Simulation& g, i16 a, i16 b, bool* first) {
    if (first) *first = false;
    i16 levelA;
    i16 levelB;
    i16 threshold;

    if (g.controls.invincible == 1) {
        g.red.killed++;
        if (a & 0x80)
            return b;
        if (first) *first = true;
        return a;
    }
    levelA = g.tables.combat_level[(a & 0x78) >> 3];
    levelB = g.tables.combat_level[(b & 0x78) >> 3];
    threshold = g.tables.combat_odds[(levelA << 2) + levelB];
    if (g.runtime.below(10) < threshold) {
        if (a & 0x80) {
            g.black.lost++;
            g.black.killed++;
        } else {
            g.red.lost++;
            g.red.killed++;
        }
        if (first) *first = true;
        return a;
    }
    if (b & 0x80) {
        g.black.lost++;
        g.black.killed++;
    } else {
        g.red.lost++;
        g.red.killed++;
    }
    return b;
}

// recon: DoFightA (src/simulation/surface_ants.c)
void do_fight_a(Simulation& g, i16 index) {
    identity::Watch record{g, identity::surface, index, Cause::combat};
    auto& ants = g.surface.ants;
    i16 x;
    i16 y;

    x = ants.x[index];
    y = ants.y[index];
    ants.type[index] = (ants.type[index] & 0xf8) + g.sim.below(7);
    surface_destination(g, x, y) = ants.type[index];
    if (g.sim.rand16() == 0) {
        surface_destination(g, x, y) = ants.status[index];
        ants.type[index] = surface_life_byte(g, x, y);
        ants.mode[g.ant_index] = get_new_mode(g, (ants.type[index] & 0x78) >> 3, ants.type[index]);
        ants.status[index] = 0;
        dead_ant_here(g, x, y, ants.type[index] & 0x80);
    } else if (g.controls.silly == 1)
        notify(g, Fight{}, subject(g, 1, index), cell_at(1, x, y));
}

// recon: DeadAntHere (src/simulation/surface_ants.c)
void dead_ant_here(Simulation& g, i16 x, i16 y, i16 type) {
    i16 oldX;
    i16 oldY;
    i16 otile;

    if (++g.surface.dead_index >= 100)
        g.surface.dead_index = 0;
    oldX = g.surface.dead_x[g.surface.dead_index];
    oldY = g.surface.dead_y[g.surface.dead_index];
    // FootFall.high-row and queen-live-slot both retain the original coordinates.
    auto& previous = surface_map_byte(g, oldX, oldY);
    auto& tile = surface_map_byte(g, x, y);
    otile = previous;
    if (g.surface.terrain_set == 0) {
        if (otile >= 0x10 && otile < 0x18)
            previous = g.sim.rand16();
        g.surface.dead_x[g.surface.dead_index] = x;
        g.surface.dead_y[g.surface.dead_index] = y;
        if (tile < 0x18) {
            if (type != 0)
                tile = g.sim.rand4() + 0x14;
            else
                tile = g.sim.rand4() + 0x10;
        }
    } else {
        if (otile >= 8 && otile < 0x18)
            previous = (otile - 8) >> 2;
        g.surface.dead_x[g.surface.dead_index] = x;
        g.surface.dead_y[g.surface.dead_index] = y;
        otile = tile;
        if (otile < 4) {
            if (type != 0)
                tile = g.sim.below(2) + otile * 4 + 0xa;
            else
                tile = g.sim.below(2) + (otile + 2) * 4;
        }
    }
    surface_destination(g, x, y) = 0;
}

// recon: RandTurn (src/simulation/surface_ants.c)
i16 rand_turn(Simulation& g, i16 dir) {
    return g.tables.turn[dir][g.sim.rand8()];
}

// recon: DoAttackAnt (src/simulation/surface_ants.c)
void do_attack_ant(Simulation& g, i16 index) {
    auto& ants = g.surface.ants;
    i16 x;
    i16 y;
    i16 tile;
    i16 attribute;
    i16 caste;
    i16 flags;
    i16 dir;
    i16 nx;
    i16 ny;

    x = ants.x[index];
    y = ants.y[index];
    attribute = ants.type[index];
    if (is_surface_hole(g, x, y)) {
        go_in_nest(g, x, y, index);
        return;
    }
    caste = (attribute & 0x78) >> 3;
    if (g.tables.carrying[caste] == 1)
        attribute = (g.tables.uncarry[caste] << 3) | (attribute & 0x87);
    flags = attribute & 0xf8;
    dir = get_nest_dir(g, x, y, attribute & 7, attribute ^ 0x80);
    nx = x + g.tables.dx[dir];
    ny = y + g.tables.dy[dir];
    if (surface_map_byte(g, nx, ny) > g.surface.barrier) {
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    tile = surface_life_byte(g, nx, ny);
    if (tile == 0) {
        ants.type[index] = surface_destination(g, nx, ny) = dir | flags;
        surface_destination(g, x, y) = 0;
        move_surface_slot(g.surface, index, nx, ny);
        return;
    }
    if (is_yellow_ant(tile) == 1) {
        if ((g.player.color ^ attribute) & 0x80) {
            yellow_fight(g, 1, index);
            return;
        }
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    if (((tile ^ attribute) & 0x80) == 0) {
        ants.type[index] = rand_turn(g, attribute & 7) | flags;
        surface_destination(g, x, y) = ants.type[index];
        return;
    }
    start_fight_a(g, index, x, y, nx, ny);
}

// recon: IsItHole (src/simulation/surface_ants.c)
i16 is_surface_hole(const Simulation& g, i16 x, i16 y) {
    i16 tile;

    if (valid_surface(x, y) == 0)
        return 0;
    if (g.surface.terrain_set == 0) {
        if (g.surface.terrain[x][y] == 0x50)
            return 1;
        return 0;
    }
    tile = g.surface.terrain[x][y];
    if (tile < 0x80)
        return 0;
    if (tile > 0x8f)
        return 0;
    return 1;
}

// recon: IsItFood (src/simulation/surface_ants.c)
i16 is_surface_food(const Simulation& g, i16 tile) {
    if (g.surface.terrain_set == 0) {
        if (tile < 0x48 || tile > 0x4b)
            return 0;
        return 1;
    }
    if (tile < 0x18 || tile > 0x27)
        return 0;
    return 1;
}

}  // namespace simant
