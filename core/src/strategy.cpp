#include "simant/life_tiles.hpp"
#include "simant/pheromones.hpp"
#include "simant/strategy.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/step.hpp"

namespace simant {

// recon: GetStrategy (src/simulation/strategy.c)
void get_strategy(Simulation& g, StepTime edit) {
    i16 dis;

    g.creatures.spider.chased = 0;
    if (g.player.plane == 1) {
        g.player.fuzzy_x = g.sim.below(5) + g.player.x - 2;
        g.player.fuzzy_y = g.sim.below(5) + g.player.y - 2;
        if (g.player.fuzzy_x < 0) g.player.fuzzy_x = 0;
        if (g.player.fuzzy_x > 127) g.player.fuzzy_x = 127;
        if (g.player.fuzzy_y < 0) g.player.fuzzy_y = 0;
        if (g.player.fuzzy_y > 63) g.player.fuzzy_y = 63;
        if (g.creatures.spider.enabled) {
            dis = get_dis(g.creatures.spider.x >> 4, g.creatures.spider.y >> 4, g.player.x,
                          g.player.y);
            if (dis < 100) g.creatures.spider.chased = 1;
        }
    }
    // The X draw is consumed even though its result is overwritten.
    g.player.fuzzy_x = g.player.x;
    g.black.strategy = gstr_b(g);
    g.red.strategy = gstr_r(g, edit);
    set_caste_prod(g);
    set_mode_prod(g);
}

// recon: GstrB (src/simulation/strategy.c)
i16 gstr_b(const Simulation& g) {
    if (g.black.health < 10 && (g.black.adults >> 1) > g.red.adults && g.red.adults > 0 &&
        g.red.queens > 0)
        return 0;
    if (g.black.health < 30) return 5;
    if (g.black.health < 50) return 4;
    if (g.black.nest.dug < g.black.adults) return 3;
    if (g.black.nest.dug < g.black.adults * 2) return 2;
    if (g.black.adults > 100 && g.red.adults > 0 && g.red.queens > 0 &&
        g.black.adults / 3 > g.red.adults)
        return 0;
    return 1;
}

// recon: SetCasteProd (src/simulation/strategy.c)
void set_caste_prod(Simulation& g) {
    i16 i;
    i16 diff;
    Array<i16, 5> pct;
    Array<i16, 5> want;

    {
        i16 total;
        i16 ideal;

        total = 0;
        ideal = 0;
        for (i = 0; i < 4; i++) {
            total += g.black.castes[i + 1];
            ideal += g.controls.ideal_caste[i];
        }
        for (i = 0; i < 4; i++) {
            if (total <= 0)
                pct[i] = 0;
            else
                pct[i] = i32{100} * g.black.castes[i + 1] / total;
            if (ideal <= 0)
                want[i] = 0;
            else
                want[i] = i32{100} * g.controls.ideal_caste[i] / ideal;
        }
    }
    {
        i16 best;
        i16 chosen;

        best = 0;
        chosen = best;
        for (i = 0; i < 4; i++) {
            diff = pct[i] - want[i];
            if (diff < best) {
                best = diff;
                chosen = i;
            }
        }
        // Strategy reads little-endian words from the canonical byte table.
        g.next_black_caste =
            g.tables.caste_choices[chosen * 2] | (g.tables.caste_choices[chosen * 2 + 1] << 8);
    }
}

// recon: SetModeProd (src/simulation/strategy.c)
void set_mode_prod(Simulation& g) {
    Array<i16, 6> scaled;
    Array<i16, 6> diff;
    i16 total;
    i16 i;
    i16 best;
    i16 max;

    total = 0;
    for (i = 0; i < 3; i++)
        total += g.black.activity_counts[i];
    for (i = 0; i < 3; i++)
        scaled[i] = u32(g.controls.activity.levels[i]) * i32(total) / u32{65535};
    for (i = 0; i < 3; i++)
        diff[i] = scaled[i] - g.black.activity_counts[i];
    max = 0;
    best = 0;
    for (i = 0; i < 3; i++) {
        if (diff[i] > max) {
            max = diff[i];
            best = i;
        }
    }
    // Only the first three words of the 48-byte owner are used here.
    g.controls.make_mode =
        g.tables.mode_choices[best * 2] | (g.tables.mode_choices[best * 2 + 1] << 8);
}

// recon: GstrR (src/simulation/strategy.c)
i16 gstr_r(Simulation& g, StepTime edit) {
    if (g.red.fly_away == 0 && g.red.castes[3] + g.red.castes[4] > 20) g.red.fly_away = 200;
    if (g.forced_attacks) {
        g.forced_attacks--;
        return 0;
    }
    if (g.red.health < 10 && (g.red.adults >> 1) > g.black.adults && g.black.adults > 0 &&
        g.black.queens > 0) {
        start_attack(g, edit);
        return 0;
    }
    if (g.red.health < 30) return 5;
    if (g.red.health < 50) return 4;
    if (g.red.nest.dug < g.red.adults) return 3;
    if (g.red.nest.dug < g.red.adults * 2) return 2;
    if (g.red.adults > 100 && g.black.adults > 0 && g.black.queens > 0 &&
        g.red.adults / 3 > g.black.adults) {
        start_attack(g, edit);
        return 0;
    }
    if (g.sim.rand32() == 0 && g.red.adults > 20 && g.red.adults > g.black.adults &&
        g.sim.rand128() == 0) {
        start_attack(g, edit);
        return 0;
    }
    return 1;
}

// recon: StartAttack (src/simulation/strategy.c)
void start_attack(Simulation& g, StepTime edit) {
    g.forced_attacks = g.sim.below(100) + 30;
    effect(g, "myBeginSong", {0x2b0a, 0x3f});
    // sink: native
    if (g.effects) return effect(g, "EditMessage", {EffectArg("AdviceStrs", 5), 120, 0});
    g.on_attack(edit);
}

// recon: ForceModeA (src/simulation/strategy.c)
void force_mode_a(Simulation& g, i16 index, i16 caste, i16 mode) {
    identity::Watch record{g, identity::surface, index, Cause::none};
    switch (caste.raw()) {
    case 1:
        g.surface.ants.type[index] += 8;
        g.surface.ants.mode[index] = mode;
        g.surface.ants.status[index] = 0;
        break;
    case 3:
    case 7:
        g.surface.ants.type[index] -= 8;
        if (surface_map_byte(g, g.surface.ants.x[index], g.surface.ants.y[index]) < 0x48)
            surface_map_byte(g, g.surface.ants.x[index], g.surface.ants.y[index]) = 0x48;
        [[fallthrough]];
    case 2:
    case 6:
        g.surface.ants.mode[index] = mode;
        g.surface.ants.status[index] = 0;
        break;
    case 5:
    case 9:
        g.surface.ants.type[index] -= 0x18;
        g.surface.ants.mode[index] = mode;
        g.surface.ants.status[index] = 0;
        break;
    }
    if (mode == 6 && g.player.plane == 1)
        g.surface.ants.status[index] = ((g.player.y & 0x3c) << 2) | (g.player.x >> 3);
}

// recon: ForceModeB (src/simulation/strategy.c)
void force_mode_b(Simulation& g, i16 index, i16 caste, i16 mode) {
    identity::Watch record{g, identity::black, index, Cause::none};
    switch (caste.raw()) {
    case 1:
        g.black.nest.ants.type[index] += 8;
        g.black.nest.ants.mode[index] = mode;
        g.black.nest.ants.status[index] = 0;
        break;
    case 3:
    case 7:
        g.black.nest.ants.type[index] -= 8;
        [[fallthrough]];
    case 2:
    case 6:
        g.black.nest.ants.mode[index] = mode;
        g.black.nest.ants.status[index] = 0;
        break;
    case 5:
    case 9:
        g.black.nest.ants.type[index] -= 0x18;
        g.black.nest.ants.mode[index] = mode;
        g.black.nest.ants.status[index] = 0;
        break;
    }
    if (mode == 6 && g.player.plane == 1)
        g.black.nest.ants.status[index] = ((g.player.y & 0x3c) << 2) | (g.player.x >> 3);
}

// recon: Recruit (src/simulation/strategy.c)
void recruit(Simulation& g, i16 count) {
    i16 i;
    i16 type;
    i16 n;
    i16 caste;

    n = count;
    i = g.surface.ants.end;
    while (i > 0) {
        if (n <= 0) break;
        i--;
        type = g.surface.ants.type[i];
        if (type != 0 && !(type & 0x80)) {
            caste = (type & 0x78) >> 3;
            if (caste == 2 || caste == 6) {
                if (g.surface.ants.mode[i] != 6) {
                    g.surface.ants.mode[i] = 6;
                    identity::refresh(g, identity::surface, i);
                    g.surface.ants.status[i] = 0;
                    n--;
                }
            }
        }
    }
    i = g.black.nest.ants.end;
    while (i > 0) {
        if (n <= 0) break;
        i--;
        type = g.black.nest.ants.type[i];
        if (type != 0 && !(type & 0x80)) {
            caste = (type & 0x78) >> 3;
            if (caste == 2 || caste == 6) {
                if (g.black.nest.ants.mode[i] != 6) {
                    g.black.nest.ants.mode[i] = 6;
                    identity::refresh(g, identity::black, i);
                    g.black.nest.ants.status[i] = 0;
                    n--;
                }
            }
        }
    }
}

// recon: UnRecruit (src/simulation/strategy.c)
void unrecruit(Simulation& g, i16 all) {
    i16 n;
    i16 i;
    i16 type;

    n = g.black.mode_counts[6];
    if (all == 0)
        n = n / 2;
    else
        n += 100;
    i = g.surface.ants.end;
    while (i > 0) {
        if (n <= 0) break;
        i--;
        type = g.surface.ants.type[i];
        if (type != 0 && !(type & 0x80) && g.surface.ants.mode[i] == 6) {
            g.surface.ants.mode[i] = 0;
            identity::refresh(g, identity::surface, i);
            n--;
        }
    }
    i = g.black.nest.ants.end;
    while (i > 0) {
        if (n <= 0) break;
        i--;
        type = g.black.nest.ants.type[i];
        if (type != 0 && !(type & 0x80) && g.black.nest.ants.mode[i] == 6) {
            g.black.nest.ants.mode[i] = 0;
            identity::refresh(g, identity::black, i);
            n--;
        }
    }
    i = g.red.nest.ants.end;
    while (i > 0) {
        if (n <= 0) break;
        i--;
        type = g.red.nest.ants.type[i];
        if (type != 0 && !(type & 0x80) && g.red.nest.ants.mode[i] == 6) {
            g.red.nest.ants.mode[i] = 7;
            identity::refresh(g, identity::red, i);
            n--;
        }
    }
}

// recon: RecruitRed (src/simulation/strategy.c)
void recruit_red(Simulation& g, i16 count) {
    i16 cur;
    i16 need;
    i16 i;
    i16 type;
    i16 mode;

    need = count;
    i = g.surface.ants.end;
    while (i > 0) {
        if (need <= 0) break;
        i--;
        type = g.surface.ants.type[i];
        if (type != 0 && type > 0x7f) {
            cur = g.surface.ants.mode[i];
            mode = (type & 0x78) >> 3;
            if (mode == 2 || mode == 6) {
                if (cur != 0x13 && cur != 6) {
                    g.surface.ants.mode[i] = 6;
                    identity::refresh(g, identity::surface, i);
                    g.surface.ants.status[i] = 0;
                    need--;
                }
            }
        }
    }
}

// recon: UnRecruitRed (src/simulation/strategy.c)
void unrecruit_red(Simulation& g) {
    i16 i;
    i16 type;

    i = g.surface.ants.end;
    while (i > 0) {
        i--;
        type = g.surface.ants.type[i];
        if (type != 0 && type > 0x7f && g.surface.ants.mode[i] == 6) {
            g.surface.ants.mode[i] = 0;
            identity::refresh(g, identity::surface, i);
        }
    }
}

// recon: GetNewMode (src/simulation/strategy.c)
i16 get_new_mode(Simulation& g, i16 caste, i16 type) {
    if (type & 0x80) return get_new_mode_r(g, caste);
    return get_new_mode_b(g, caste);
}

// recon: GetNewModeB (src/simulation/strategy.c)
i16 get_new_mode_b(Simulation& g, i16 caste) {
    if (g.controls.activity.automatic == 1) {
        if (caste == 2) return g.tables.worker_modes[g.black.strategy][g.sim.rand8()];
        if (caste == 6) return g.tables.soldier_modes[g.black.strategy][g.sim.rand8()];
        return g.tables.caste_modes[caste];
    }
    if (caste == 2 || caste == 6) return g.controls.make_mode;
    return g.tables.caste_modes[caste];
}

// recon: GetNewModeR (src/simulation/strategy.c)
i16 get_new_mode_r(Simulation& g, i16 caste) {
    if (caste == 2) return g.tables.worker_modes[g.red.strategy][g.sim.rand8()];
    if (caste == 6) return g.tables.soldier_modes[g.red.strategy][g.sim.rand8()];
    return g.tables.caste_modes[caste];
}

// recon: GetForageDir (src/simulation/strategy.c)
i16 get_forage_dir(Simulation& g, i16 x, i16 y, i16 dir, i16 attribute) {
    i16 xCell;
    i16 yCell;
    i16 plane;
    i16 best;
    i16 bestDir;
    i16 i;
    i16 nx;
    i16 ny;
    i16 current;
    i16 value;

    if (x == 0) {
        if (y == 0) return 3;
        if (y == 63) return 1;
        return g.sim.below(3) + 1;
    }
    if (y == 0) {
        if (x == 127) return 5;
        return g.sim.below(3) + 3;
    }
    if (x == 127) {
        if (y == 63) return 7;
        return g.sim.below(3) + 5;
    }
    if (y == 63) return (g.sim.below(3) - 1) & 7;

    xCell = x >> 1;
    yCell = y >> 1;
    plane = attribute & 0x80;
    if (plane)
        current = scent_at(g, Scent::red_trail, x, y);
    else
        current = scent_at(g, Scent::black_trail, x, y);

    best = 0;
    bestDir = g.sim.rand8();
    for (i = 0; i < 8; ++i) {
        nx = xCell + g.tables.dx[i];
        nx &= 0x3f;
        ny = yCell + g.tables.dy[i];
        ny &= 0x1f;
        if (plane)
            value = g.red.trail_scent[nx][ny];
        else
            value = g.black.trail_scent[nx][ny];
        if (value > best) {
            best = value;
            bestDir = i;
        }
    }
    if (best > 0) {
        if (current > best) return -1;
        return g.tables.turn[dir][bestDir];
    }
    return g.tables.turn[dir][g.sim.rand8()];
}

// recon: GetNestDir (src/simulation/strategy.c)
i16 get_nest_dir(Simulation& g, i16 x, i16 y, i16 dir, i16 type) {
    i16 xCell;
    i16 yCell;
    i16 plane;
    i16 best;
    i16 bestDir;
    i16 i;
    i16 nx;
    i16 ny;
    i16 current;
    i16 value;

    xCell = x >> 1;
    yCell = y >> 1;
    plane = type >> 7;
    nx = bounce(g, x, y);
    if (nx) return (nx - 1) & 7;
    if (plane)
        current = scent_at(g, Scent::red_home, x, y);
    else
        current = scent_at(g, Scent::black_home, x, y);
    if (current) {
        best = 0;
        bestDir = 0;
        for (i = 0; i < 8; ++i) {
            nx = xCell + g.tables.dx[i];
            nx &= 0x3f;
            ny = yCell + g.tables.dy[i];
            ny &= 0x1f;
            if (plane)
                value = g.red.home_scent[nx][ny];
            else
                value = g.black.home_scent[nx][ny];
            if (value > best) {
                best = value;
                bestDir = i;
            }
        }
        if (g.sim.rand2())
            value = g.tables.turn[dir][bestDir];
        else
            value = dir;
        return g.tables.turn[value][bestDir];
    }
    if (plane) {
        nx = get_dir(x, y, g.red.nest.last_hole[0], g.red.nest.last_hole[1]);
        if (nx && g.sim.rand4()) return g.tables.turn[dir][nx - 1];
    } else {
        nx = get_dir(x, y, g.black.nest.last_hole[0], g.black.nest.last_hole[1]);
        if (nx == 0 || g.sim.rand4() == 0) return g.tables.turn[dir][g.sim.rand8()];
        return g.tables.turn[dir][nx - 1];
    }
    return g.tables.turn[dir][g.sim.rand8()];
}

// recon: GetAlarmDir (src/simulation/strategy.c)
i16 get_alarm_dir(Simulation& g, i16 x, i16 y, i16 dir) {
    i16 xc;
    i16 yc;
    i16 r;
    i16 i;
    i16 best;
    i16 bestDir;
    i16 value;

    xc = x >> 1;
    yc = y >> 1;
    r = bounce(g, x, y);
    if (r) return (r - 1) & 7;
    best = 0;
    bestDir = 0;
    for (i = 0; i < 8; i++) {
        value = g.surface.alarm[(xc + g.tables.dx[i]) & 0x3f][(yc + g.tables.dy[i]) & 0x1f];
        if (value > best) {
            best = value;
            bestDir = i;
        }
    }
    if (best != 0) return g.tables.turn[dir][bestDir];
    return g.tables.turn[dir][g.sim.rand8()];
}

// recon: GetRandDir (src/simulation/strategy.c)
i16 get_rand_dir(Simulation& g, i16 x, i16 y, i16 dir) {
    i16 r;

    r = bounce(g, x, y);
    if (r) return (r - 1) & 7;
    return g.tables.turn[dir][g.sim.rand8()];
}

// recon: GetDefendDir (src/simulation/strategy.c)
i16 get_defend_dir(Simulation& g, i16 x, i16 y, i16 dir) {
    i16 r;

    r = bounce(g, x, y);
    if (r) return (r - 1) & 7;
    switch (g.player.plane.raw()) {
    case 1:
        if (g.creatures.spider.chased == 1)
            r = get_dir(x, y, g.creatures.spider.x >> 4, g.creatures.spider.y >> 4);
        else {
            r = get_dis(x, y, g.player.fuzzy_x, g.player.fuzzy_y);
            if (g.black.activity_counts[5] >> 1 < r)
                r = get_dir(x, y, g.player.fuzzy_x, g.player.fuzzy_y);
            else
                r = g.sim.below(8) + 1;
        }
        break;
    case 2:
        return get_nest_dir(g, x, y, dir, 0);
    case 3:
        return get_nest_dir(g, x, y, dir, 0x80);
    }
    if (r) return g.tables.turn[dir][r - 1];
    return dir;
}

// recon: GetRedDefendDir (src/simulation/strategy.c)
i16 get_red_defend_dir(Simulation& g, i16 x, i16 y, i16 dir) {
    i16 r;

    r = bounce(g, x, y);
    if (r) return (r - 1) & 7;
    switch (g.initiator.plane.raw()) {
    case 1:
        r = get_dis(x, y, g.initiator.x, g.initiator.y);
        if (g.red.activity_counts[5] >> 1 < r)
            r = get_dir(x, y, g.initiator.x, g.initiator.y);
        else
            r = g.sim.below(8) + 1;
        break;
    case 2:
        return get_nest_dir(g, x, y, dir, 0);
    case 3:
        return get_nest_dir(g, x, y, dir, 0x80);
    }
    if (r) return g.tables.turn[dir][r - 1];
    return dir;
}

// recon: Bounce (src/simulation/strategy.c)
i16 bounce(Simulation& g, i16 x, i16 y) {
    if (x == 0) {
        if (y == 0) return g.sim.below(3) + 3;
        if (y == 0x3f) return g.sim.below(3) + 1;
        return g.sim.below(5) + 1;
    }
    if (y == 0) {
        if (x == 0x7f) return g.sim.below(3) + 5;
        return g.sim.below(5) + 3;
    }
    if (x == 0x7f) {
        if (y == 0x3f) return g.sim.below(3) + 7;
        return g.sim.below(5) + 5;
    }
    if (y == 0x3f) return g.sim.below(5) + 7;
    return 0;
}

}  // namespace simant
