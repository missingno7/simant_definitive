#include "simant/red_initiator.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/strategy.hpp"
#include "simant/surface_ants.hpp"
#include "simant/yellow_ant.hpp"

namespace simant {

// recon: MakeRedInitiator (src/simulation/red_initiator.c)
void make_red_initiator(Simulation& g) {
    auto& ants = g.surface.ants;
    i16 index;

    g.initiator.active = 0;
    if (g.black.adults >= 30) {
        index = ants.end;
        while (index > 0) {
            --index;
            // DOS filters only colony here, not caste or current behaviour.
            if (ants.type[index] > 0x7f) {
                ants.type[index] = 0xb0;
                ants.mode[index] = 19;
                ants.status[index] = 0;
                identity::refresh(g, identity::surface, index, Cause::conversion);
                g.initiator.task = 0;
                g.initiator.active = 1;
                return;
            }
        }
    }
}

// recon: DoRedInitiator (src/simulation/red_initiator.c)
void do_red_initiator(Simulation& g, i16 i, StepInput action) {
    auto& ants = g.surface.ants;
    i16 y;
    i16 x;
    i16 t;
    i16 caste;
    i16 dir;
    i16 nx;
    i16 ny;
    i16 life;

    x = ants.x[i];
    y = ants.y[i];
    t = ants.type[i];
    caste = t & 0xf8;
    g.initiator.x = x;
    g.initiator.y = y;
    g.initiator.plane = 1;
    switch (g.initiator.task.raw()) {
    case 0:
        get_new_red_task(g);
        break;
    case 2:
        if (g.player.plane == 1) {
            g.initiator.dest_x = g.player.fuzzy_x;
            g.initiator.dest_y = g.player.fuzzy_y;
        }
        break;
    }
    dir = get_red_best_dirs(g, 1, g.initiator.x, g.initiator.y,
                            g.initiator.dest_x, g.initiator.dest_y);
    if (dir < 0) {
        if (g.sim.below(10) == 0)
            g.initiator.task = 0;
        surface_destination(g, x, y) = ants.type[i];
    } else {
        nx = g.tables.dx[dir] + x;
        ny = g.tables.dy[dir] + y;
        if ((life = surface_life_byte(g, nx, ny)) == 0) {
            ants.type[i] = surface_destination(g, nx, ny) = caste | dir;
            surface_destination(g, x, y) = 0;
            move_surface_slot(g.surface, i, nx, ny);
        } else if (is_yellow_ant(life) == 1) {
            yellow_fight(g, 1, i, action);
        } else if (life > 0x7f) {
            ants.type[i] = rand_turn(g, t & 7) | caste;
            surface_destination(g, x, y) = ants.type[i];
        }
    }
}

// recon: GetNewRedTask (src/simulation/red_initiator.c)
void get_new_red_task(Simulation& g) {
    i16 redPopulation;

    unrecruit_red(g);
    if (g.player.plane == 1) {
        if (g.sim.below(32) + 0x40 < g.player.x) {
            if (g.sim.below(10) < g.black.activity_counts[5]) {
                g.initiator.task = 2;
                recruit_red(g, g.black.activity_counts[5]);
                return;
            }
        }
    }
    g.initiator.dest_y = g.surface.last_food_drop[1];
    g.initiator.dest_x = g.surface.last_food_drop[0];
    if (g.initiator.dest_x > 0x1e) {
        g.initiator.dest_x -= 5;
    } else {
        if (g.initiator.dest_y < 0x14)
            g.initiator.dest_y += 5;
        else if (g.initiator.dest_y > 0x28)
            g.initiator.dest_y -= 5;
    }
    redPopulation = g.red.castes[1] + g.red.castes[2];
    if (redPopulation < 0x14)
        recruit_red(g, redPopulation >> 2);
    else
        recruit_red(g, redPopulation >> 3);
    g.initiator.task = 1;
}

// recon: GetRedBestDirs (src/simulation/red_initiator.c)
i16 get_red_best_dirs(const Simulation& g, i16 plane, i16 x, i16 y, i16 a, i16 b) {
    i16 best;
    i16 fallback;
    i16 threshold;
    i16 dir;
    i16 nx;
    i16 ny;
    i16 dis;

    best = -1;
    threshold = get_dis(x, y, a, b);
    if (threshold <= 0)
        goto done;
    fallback = -2;
    for (dir = 0; dir < 8; dir++) {
        nx = g.tables.dx[dir] + x;
        ny = g.tables.dy[dir] + y;
        if (tile_can_be_moved_on(g, plane, nx, ny, plane, a, b, 0) == 1) {
            dis = get_dis(nx, ny, a, b);
            if (dis < threshold) {
                if (get_life(g, plane, nx, ny) > 0 || is_clear_tile(g, plane, nx, ny) != 1)
                    fallback = dir;
                else
                    best = dir;
                threshold = dis;
            }
        }
    }
    if (best < 0)
        best = fallback;
done:
    return best;
}

}  // namespace simant
