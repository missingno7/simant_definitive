#include "simant/creatures.hpp"
#include "simant/ant_lists.hpp"
#include "simant/life_tiles.hpp"

namespace simant {

// recon: InitAntLions (src/simulation/yard_creatures.c)
void init_ant_lions(Simulation& g, i16 count) {
    i16 i;

    auto& lions = g.creatures.lions;
    identity::reset(g, identity::pit, identity::pit, Cause::generation);
    lions.end = 0;
    lions.eaten = 0;
    if (count > 10) count = 10;
    for (i = 0; i < count; i++)
        add_rand_ant_lion(g);
    lions.initial = count;
}

// recon: AddRandAntLion (src/simulation/yard_creatures.c)
void add_rand_ant_lion(Simulation& g) {
    i16 tries;
    i16 x;
    i16 y;

    for (tries = 0; tries < 200; tries++) {
        // DOS evaluates the right operand first for each sum.
        const i16 first_x = g.sim.below(0x41);
        x = g.sim.below(0x40) + first_x;
        const i16 first_y = g.sim.below(0x21);
        y = g.sim.below(0x20) + first_y;
        if (is_clear_3x3(g, 1, x, y) == 1 || (is_clear_tile(g, 1, x, y) == 1 && tries >= 100)) {
            add_ant_lion(g, x, y);
            return;
        }
    }
}

// recon: AddAntLion (src/simulation/yard_creatures.c)
void add_ant_lion(Simulation& g, i16 x, i16 y) {
    i16 i;
    const auto& ring = g.tables.lion_ring;
    i16 lx;
    i16 ly;

    set_map(g, 1, x, y, 0x38);
    for (i = 0; i < 8; i++) {
        lx = x + g.tables.dx[i];
        ly = y + g.tables.dy[i];
        if (is_clear_tile(g, 1, lx, ly) == 1) set_map(g, 1, lx, ly, ring[i] + 0x30);
    }
    auto& lions = g.creatures.lions;
    lions.x[lions.end] = x;
    lions.y[lions.end] = y;
    lions.mode[lions.end] = 0;
    lions.hold[lions.end] = 0;
    lions.frame[lions.end] = 0;
    if (lions.end < 9) {
        lions.end++;
        identity::refresh(g, identity::pit, lions.end - 1, Cause::placement);
    }
}

// recon: InitPillar (src/simulation/yard_creatures.c)
void init_pillar(Simulation& g) {
    i16 i;

    g.creatures.pillar_state = 0;
    g.creatures.pillar_x = 0;
    g.creatures.pillar_y = 0;
    g.creatures.pillar_segment = 0;
    g.creatures.pillar_direction = 0;
    for (i = 0; i < 6; i++)
        g.creatures.pillar_map[i] = 0;
    identity::refresh(g, identity::pillar, 0, Cause::generation);
    if (g.surface.terrain_set == 0) init_sow(g);
    else for (i16 n = 0; n < 3; ++n) identity::refresh(g, identity::sow, n, Cause::generation);
}

// recon: InitSow (src/simulation/yard_creatures.c)
void init_sow(Simulation& g) {
    i16 i;
    i16 x;
    i16 y;

    // Slot 0 survives patch changes. With an absorbing or short-period
    // stream the placement loop can repeat forever. Only fault after a
    // full return to the same draw state with no intervening placement.
    identity::refresh(g, identity::sow, 0, Cause::generation);
    u16 start = g.sim.state();
    i = 2;
    while (i) {
        x = g.sim.below(128);
        y = g.sim.below(64);
        if (g.surface.terrain[x][y] < 16) {
            g.creatures.sow_x[i] = x;
            g.creatures.sow_y[i] = y;
            g.creatures.sow_direction[i] = g.sim.below(8);
            g.creatures.sow_underneath[i] = g.surface.terrain[x][y];
            g.surface.terrain[x][y] = g.tables.sow[g.creatures.sow_direction[i]];
            identity::remove(g, identity::sow, i, Cause::generation);
            identity::refresh(g, identity::sow, i, Cause::generation);
            i--;
            start = g.sim.state();
        } else if (start == g.sim.state()) {
            // stop: missing Can InitSow repeat a nonzero S state with no MapA[x][y] < 16 on a generated patch?
            throw Fault("InitSow: repeated S state with no available placement");
        }
    }
}

// recon: DoSow (src/simulation/yard_creatures.c)
void do_sow(Simulation& g) {
    auto& c = g.creatures;
    i16 i;
    i16 new_x;
    i16 new_y;
    i16 terrain;
    for (i = 0; i < 3; i++) {
        identity::Watch record{g, identity::sow, i};
        if (g.sim.rand4() == 0) continue;
        if (g.sim.rand4() == 0) {
            c.sow_direction[i] = (c.sow_direction[i] + g.sim.below(3) - 1) & 7;
            g.surface.terrain[c.sow_x[i]][c.sow_y[i]] = g.tables.sow[c.sow_direction[i]];
        }
        new_x = c.sow_x[i] + g.tables.dx[c.sow_direction[i]];
        if (!valid_surface(new_x, new_y = c.sow_y[i] + g.tables.dy[c.sow_direction[i]])) continue;
        if (g.surface.life[new_x][new_y] != 0) continue;
        terrain = g.surface.terrain[new_x][new_y];
        if (terrain >= 0x10) continue;
        g.surface.terrain[c.sow_x[i]][c.sow_y[i]] = c.sow_underneath[i];
        c.sow_underneath[i] = terrain;
        g.surface.terrain[new_x][new_y] = g.tables.sow[c.sow_direction[i]];
        c.sow_x[i] = new_x;
        c.sow_y[i] = new_y;
    }
}

// recon: DoAntLions (src/simulation/yard_creatures.c)
void do_ant_lions(Simulation& g, i16 interrupted) {
    auto& lions = g.creatures.lions;
    i16 i;
    i16 dir;
    i16 count;
    i16 ny;
    i16 nx;
    i16 y;
    i16 x;
    i16 tile;
    i16 k;
    i16 j;
    i16 d;
    auto prey = [&](i16 px, i16 py) -> u8 {
        // Outside the surface there is neither prey nor an encircling ant.
        if (!valid_surface(px, py)) return 0;
        return g.surface.life[px][py];
    };
    // Finish the old slot even outside the newly generated active prefix.
    if (interrupted >= 0) {
        lions.hold[interrupted] = 50;
        lions.mode[interrupted] = 1;
        lions.frame[interrupted] = 1;
        set_ant_lion(g, interrupted);
        if (interrupted < lions.end) identity::refresh(g, identity::pit, interrupted);
    } else if (lions.end == 0 && lions.initial > 0 && g.sim.below(0x400) == 0) {
        add_rand_ant_lion(g);
        return;
    }
    for (i = interrupted + 1; i < lions.end; i++) {
        identity::Watch record{g, identity::pit, i};
        switch (lions.mode[i].raw()) {
        case 0: // waiting
            x = lions.x[i];
            tile = get_map(g, 1, x, y = lions.y[i]);
            if (is_this_pebble(1, tile) == 1 || is_this_food(g, 1, tile) == 1) {
                if (g.sim.below(0x200) == 0) {
                    d = g.sim.rand8();
                    for (k = 0; k < 8; k++, d = (d + 1) & 7) {
                        nx = x + g.tables.dx[d] * 2;
                        if (is_clear_tile(g, 1, nx, ny = y + g.tables.dy[d] * 2) == 1) {
                            set_map(g, 1, nx, ny, tile);
                            play_sound(g, 30);
                            break;
                        }
                    }
                    lions.hold[i] = 0x19;
                    lions.mode[i] = 1;
                    lions.frame[i] = 1;
                    set_ant_lion(g, i);
                }
                continue;
            }
            for (count = 0, dir = 0; count < 2;) {
                nx = g.tables.dx9[dir] + x;
                ny = g.tables.dy9[dir] + y;
                tile = prey(nx, ny);
                if (tile == 0) {
                    count++;
                    dir = g.sim.below(8) + 1;
                    continue;
                }
                if (is_yellow_ant(tile) == 1) {
                    move_player_life(g, 1, lions.x[i], lions.y[i], g.player.type,
                                     g.player.direction);
                    identity::refresh(g, identity::player, 0, Cause::predation);
                    yellow_death(g, 2);
                    if (g.pending) {
                        g.pending->slot = i;
                        return;
                    }
                } else {
                    (void)g.sim.rand8(); // The capture sound roll precedes prey removal.
                    j = find_surface_ant(g, nx, ny);
                    if (j >= 0) remove_surface_ant(g, j);
                    if ((tile & 0x80) == 0)
                        g.black.eaten++;
                    else
                        g.red.eaten++;
                }
                lions.hold[i] = 0x32;
                lions.mode[i] = 1;
                lions.frame[i] = 1;
                set_ant_lion(g, i);
                goto next;
            }
            continue;
        case 1: // active
            count = 0;
            for (dir = 0; dir < 8; dir++)
                if (prey(lions.x[i] + g.tables.dx[dir], lions.y[i] + g.tables.dy[dir]) != 0)
                    count++;
            if (count >= 7) {
                notify(g, Picture{TextKey::ant_lion_killed, PictureKey::none, false}, subject(g, identity::pit, i), cell_at(1, lions.x[i], lions.y[i]));
                kill_ant_lion(g, i);
                continue;
            }
            if (lions.frame[i] < 4)
                lions.frame[i]++;
            else if (lions.hold[i] != 0) {
                lions.hold[i]--;
                if (lions.hold[i] & 1) lions.frame[i] = g.sim.below(4) + 3;
            } else {
                lions.mode[i] = 2;
                lions.frame[i] = 4;
            }
            set_ant_lion(g, i);
            break;
        case 2: // retracting
            if (lions.frame[i] != 0)
                lions.frame[i]--;
            else {
                lions.mode[i] = 0;
                lions.eaten++;
                if (lions.end < 9 && (lions.eaten & 0xf) == 0xf) add_rand_ant_lion(g);
            }
            set_ant_lion(g, i);
            break;
        }
    next:;
    }
}

// recon: SetAntLion (src/simulation/yard_creatures.c)
void set_ant_lion(Simulation& g, i16 index) {
    auto& lions = g.creatures.lions;
    set_map(g, 1, lions.x[index], lions.y[index], lions.frame[index] + 0x38);
}

// recon: FindInLionList (src/simulation/yard_creatures.c)
i16 find_in_lion_list(const Simulation& g, i16 x, i16 y) {
    auto& lions = g.creatures.lions;
    i16 i;
    for (i = lions.end - 1; i >= 0; i--)
        if (lions.x[i] == x && lions.y[i] == y) break;
    return i;
}

// recon: KillAntLion (src/simulation/yard_creatures.c)
void kill_ant_lion(Simulation& g, i16 index) {
    auto& lions = g.creatures.lions;
    i16 i;
    set_map(g, 1, lions.x[index], lions.y[index], 0x3f);
    if (lions.end > 0) {
        identity::remove(g, identity::pit, index, Cause::death);
        lions.end--;
        for (i = index; i < lions.end; i++) {
            identity::shift(g, identity::pit, i + 1, i);
            lions.x[i] = lions.x[i + 1];
            lions.y[i] = lions.y[i + 1];
            lions.frame[i] = lions.frame[i + 1];
            lions.mode[i] = lions.mode[i + 1];
            lions.hold[i] = lions.hold[i + 1];
        }
        identity::truncate(g, identity::pit, lions.end);
    }
}

// recon: DoPillar (src/simulation/yard_creatures.c)
void do_pillar(Simulation& g) {
    identity::Watch record{g, identity::pillar, 0, Cause::none};
    auto& c = g.creatures;
    i16 life;
    if (g.surface.terrain_set == 1) return;
    do_sow(g);
    if (c.pillar_state == 0) {
        make_a_pill(g);
        c.pillar_state = 1;
        c.pillar_segment = 4;
        return;
    }
    switch (c.pillar_direction.raw()) {
    case 0:
        life = pill_get_life(g, c.pillar_x, c.pillar_y - 1);
        break;
    case 1:
        life = pill_get_life(g, c.pillar_x + 1, c.pillar_y);
        break;
    case 2:
        life = pill_get_life(g, c.pillar_x, c.pillar_y + 1);
        break;
    case 3:
        life = pill_get_life(g, c.pillar_x - 1, c.pillar_y);
        break;
    default:
        // stop: excluded PillDir.invalid
        throw Fault("PillDir.invalid: DoPillar heading outside 0..3");
    }
    if (life) {
        if (is_pill_dead(g) == 1) {
            c.pillar_state = 0;
            identity::remove(g, identity::pillar, 0, Cause::death);
            make_pill_food(g);
        }
        return;
    }
    if (--c.pillar_segment == 4) {
        switch (c.pillar_direction.raw()) {
        case 0:
            replace_pillar_map(g, c.pillar_x, c.pillar_segment + c.pillar_y + 1);
            break;
        case 1:
            replace_pillar_map(g, c.pillar_x - c.pillar_segment - 1, c.pillar_y);
            break;
        case 2:
            replace_pillar_map(g, c.pillar_x, c.pillar_y - c.pillar_segment - 1);
            break;
        case 3:
            replace_pillar_map(g, c.pillar_segment + c.pillar_x + 1, c.pillar_y);
            break;
        }
    } else {
        switch (c.pillar_direction.raw()) {
        case 0:
            place_pill_tile(g, c.pillar_x, c.pillar_segment + c.pillar_y + 1, 0x6d);
            break;
        case 1:
            place_pill_tile(g, c.pillar_x - c.pillar_segment - 1, c.pillar_y, 0x69);
            break;
        case 2:
            place_pill_tile(g, c.pillar_x, c.pillar_y - c.pillar_segment - 1, 0x6d);
            break;
        case 3:
            place_pill_tile(g, c.pillar_segment + c.pillar_x + 1, c.pillar_y, 0x69);
            break;
        }
    }
    switch (c.pillar_direction.raw()) {
    case 0:
        place_pill_tile(g, c.pillar_x, c.pillar_segment + c.pillar_y, 0x6e);
        break;
    case 1:
        place_pill_tile(g, c.pillar_x - c.pillar_segment, c.pillar_y, 0x6a);
        break;
    case 2:
        place_pill_tile(g, c.pillar_x, c.pillar_y - c.pillar_segment, 0x6e);
        break;
    case 3:
        place_pill_tile(g, c.pillar_segment + c.pillar_x, c.pillar_y, 0x6a);
        break;
    }
    if (c.pillar_segment != 0) return;
    switch (c.pillar_direction.raw()) {
    case 0:
        c.pillar_y--;
        break;
    case 1:
        c.pillar_x++;
        break;
    case 2:
        c.pillar_y++;
        break;
    case 3:
        c.pillar_x--;
        break;
    }
    if (c.pillar_x < -6 || c.pillar_x > 0x86 || c.pillar_y < -6 || c.pillar_y > 0x45) {
        c.pillar_state = 0;
        return;
    }
    store_pillar_map(g, c.pillar_x, c.pillar_y);
    switch (c.pillar_direction.raw()) {
    case 0:
        place_pill_tile(g, c.pillar_x, c.pillar_y, 0x6c);
        place_pill_tile(g, c.pillar_x, c.pillar_y + 1, 0x6d);
        break;
    case 1:
        place_pill_tile(g, c.pillar_x, c.pillar_y, 0x6b);
        place_pill_tile(g, c.pillar_x - 1, c.pillar_y, 0x69);
        break;
    case 2:
        place_pill_tile(g, c.pillar_x, c.pillar_y, 0x6f);
        place_pill_tile(g, c.pillar_x, c.pillar_y - 1, 0x6d);
        break;
    case 3:
        place_pill_tile(g, c.pillar_x, c.pillar_y, 0x68);
        place_pill_tile(g, c.pillar_x + 1, c.pillar_y, 0x69);
        break;
    }
    c.pillar_segment = 5;
}

// recon: StorePillarMap (src/simulation/yard_creatures.c)
void store_pillar_map(Simulation& g, i16 x, i16 y) {
    auto& c = g.creatures;
    if (valid_surface(x, y) == 1) {
        if (c.pillar_direction & 1)
            c.pillar_map[x % 6] = g.surface.terrain[x][y];
        else
            c.pillar_map[y % 6] = g.surface.terrain[x][y];
    }
}

// recon: ReplacePillarMap (src/simulation/yard_creatures.c)
void replace_pillar_map(Simulation& g, i16 x, i16 y) {
    auto& c = g.creatures;
    if (valid_surface(x, y) == 1) {
        if (c.pillar_direction & 1)
            g.surface.terrain[x][y] = c.pillar_map[x % 6];
        else
            g.surface.terrain[x][y] = c.pillar_map[y % 6];
    }
}

// recon: MakeAPill (src/simulation/yard_creatures.c)
void make_a_pill(Simulation& g) {
    auto& c = g.creatures;
    c.pillar_direction = g.sim.below(4);
    switch (c.pillar_direction.raw()) {
    case 0:
        c.pillar_x = g.sim.below(128);
        c.pillar_y = 63;
        store_pillar_map(g, c.pillar_x, c.pillar_y);
        place_pill_tile(g, c.pillar_x, c.pillar_y, 0x6c);
        break;
    case 1:
        c.pillar_x = 0;
        c.pillar_y = g.sim.below(64);
        store_pillar_map(g, c.pillar_x, c.pillar_y);
        place_pill_tile(g, c.pillar_x, c.pillar_y, 0x6b);
        break;
    case 2:
        c.pillar_x = g.sim.below(128);
        c.pillar_y = 0;
        store_pillar_map(g, c.pillar_x, c.pillar_y);
        place_pill_tile(g, c.pillar_x, c.pillar_y, 0x6f);
        break;
    case 3:
        c.pillar_x = 127;
        c.pillar_y = g.sim.below(64);
        store_pillar_map(g, c.pillar_x, c.pillar_y);
        place_pill_tile(g, c.pillar_x, c.pillar_y, 0x68);
        break;
    }
}

// recon: PlacePillTile (src/simulation/yard_creatures.c)
void place_pill_tile(Simulation& g, i16 x, i16 y, i16 value) {
    if (valid_surface(x, y) == 1) g.surface.terrain[x][y] = value;
}

// recon: PillGetLife (src/simulation/yard_creatures.c)
i16 pill_get_life(const Simulation& g, i16 x, i16 y) {
    if (valid_surface(x, y) == 0) return 0;
    return g.surface.life[x][y];
}

// recon: IsPillDead (src/simulation/yard_creatures.c)
i16 is_pill_dead(const Simulation& g) {
    auto& c = g.creatures;
    i16 x;
    i16 y;
    i16 count;
    count = 0;
    for (x = c.pillar_x - 1; x < c.pillar_x + 2; x++)
        for (y = c.pillar_y - 1; y < c.pillar_y + 2; y++)
            if (pill_get_life(g, x, y)) count++;
    return count > 5 ? i16{1} : i16{0};
}

// recon: MakePillFood (src/simulation/yard_creatures.c)
void make_pill_food(Simulation& g) {
    auto& c = g.creatures;
    i16 i;
    switch (c.pillar_direction.raw()) {
    case 0:
        for (i = 0; i < 6; i++)
            pill_food_tile(g, c.pillar_x, c.pillar_y + i);
        break;
    case 1:
        for (i = 0; i < 6; i++)
            pill_food_tile(g, c.pillar_x - i, c.pillar_y);
        break;
    case 2:
        for (i = 0; i < 6; i++)
            pill_food_tile(g, c.pillar_x, c.pillar_y - i);
        break;
    case 3:
        for (i = 0; i < 6; i++)
            pill_food_tile(g, c.pillar_x + i, c.pillar_y);
        break;
    }
}

// recon: PillFoodTile (src/simulation/yard_creatures.c)
void pill_food_tile(Simulation& g, i16 x, i16 y) {
    if (valid_surface(x, y) == 1) {
        replace_pillar_map(g, x, y);
        if (g.surface.terrain[x][y] < 0x18) g.surface.terrain[x][y] = 0x4b;
    }
}

}  // namespace simant
