#include "simant/ant_lists.hpp"
#include "simant/life_tiles.hpp"

namespace simant {

// recon: BuildAntListA (src/simulation/ant_lists.c)
void build_surface_list(Game& g) {
    i16 x;
    i16 y;
    i16 ant;
    auto& ants = g.surface.ants;

    ants.end = 0;
    for (x = 0; x < 128; x++) {
        for (y = 0; y < 64; y++) {
            ant = g.surface.life[x][y];
            if (ant && is_yellow_ant(ant) != 1) {
                ants.x[ants.end] = x;
                ants.y[ants.end] = y;
                ants.mode[ants.end] = ant_ids::forage_mode;
                ants.type[ants.end] = ant;
                ants.status[ants.end] = 0;
                // Once capped, keep overwriting the first inactive slot.
                if (ants.end < ant_ids::rebuild_limit) ants.end++;
            }
        }
    }
}

// recon: ClearListB (src/simulation/ant_lists.c)
// recon: ClearListR (src/simulation/ant_lists.c)
void clear_nest_list(Nest& nest) { nest.ants.end = 0; }

// recon: AddAntToBList (src/simulation/ant_lists.c)
// recon: AddAntToRList (src/simulation/ant_lists.c)
void add_nest_ant(Nest& nest, i16 x, i16 y, i16 type, i16 mode, i16 status) {
    auto& ants = nest.ants;
    if (ants.end >= ant_ids::nest_limit) return;
    const i16 n = ants.end;
    ants.x[n] = x;
    ants.y[n] = y;
    ants.mode[n] = mode;
    ants.type[n] = type;
    ants.status[n] = status;
    nest.life[x][y] = type;
    ++ants.end;
}

// recon: CountAnts (src/simulation/food_water_counts.c)
void count_ants(Game& g) {
    i16 i;
    i16 n;
    i16 v;

    g.red.castes[0] = 0;
    g.black.castes[0] = 0;
    for (i = 0; i < 32; i++)
        g.census[i] = 0;
    for (n = g.surface.ants.end; n > 0;) {
        v = g.surface.ants.type[--n];
        if (v) g.census[v >> 3]++;
    }
    for (n = g.black.nest.ants.end; n > 0;) {
        v = g.black.nest.ants.type[--n];
        if (v) g.census[v >> 3]++;
    }
    for (n = g.red.nest.ants.end; n > 0;) {
        v = g.red.nest.ants.type[--n];
        if (v) g.census[v >> 3]++;
    }
    if (g.player.mode == 0) {
        if (g.player.color == 0)
            g.census[g.player.type >> 3]++;
        else
            g.census[(g.player.type | 0x80) >> 3]++;
    }
    g.black.castes[0] = g.census[0];
    g.black.castes[1] = g.census[1] + g.census[2] + g.census[3] + g.census[5];
    g.black.castes[2] = g.census[6] + g.census[7] + g.census[9];
    g.black.castes[3] = g.census[4];
    g.black.castes[4] = g.census[8];
    if (g.black.castes[5] && g.census[12] == 0 && g.just_transferred == 0) {
        if (g.type <= game_type::quick) {
            g.over = 1;
            g.black_won = 0;
        }
    }
    g.black.castes[5] = g.census[12];
    g.red.castes[0] = g.census[16];
    g.red.castes[1] = g.census[18] + g.census[19] + g.census[21] + g.census[17];
    g.red.castes[2] = g.census[23] + g.census[22] + g.census[25];
    g.red.castes[3] = g.census[20];
    g.red.castes[4] = g.census[24];
    if (g.red.castes[5] && g.census[28] == 0 && g.just_transferred == 0) {
        if (g.type <= game_type::quick) {
            g.over = 1;
            g.black_won = 1;
        }
        // The red population tail starts at column 2.
        if (g.type == game_type::full && g.yard.red_colonies == 1 && g.yard.patch[0] == 0xb &&
            g.yard.patch[1] == 8)
            g.yard.red[2 + g.sim.below(6)][0] = 0x14;
    }
    g.black.adults = g.black.castes[3] + g.black.castes[1] + g.black.castes[2] + g.black.castes[4] +
                     g.black.castes[5];
    g.red.castes[5] = g.census[28];
    g.red.adults =
        g.red.castes[5] + g.red.castes[4] + g.red.castes[1] + g.red.castes[3] + g.red.castes[2];
    g.just_transferred = 0;
}

}  // namespace simant
