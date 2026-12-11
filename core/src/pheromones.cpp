#include "simant/pheromones.hpp"

namespace simant {

// recon: FillHolesBN (src/simulation/pheromones.c)
// recon: FillHolesRN (src/simulation/pheromones.c)
void fill_holes(const Game& g, Colony& colony) {
    i16 y;

    for (y = 0; y < 64; y++) {
        if (colony.nest.holes[y]) {
            if ((g.surface.terrain[colony.nest.holes[y]][y] == 0x51) == 0)
                colony.home_scent[colony.nest.holes[y] >> 1][y >> 1] = 255;
            else
                colony.home_scent[colony.nest.holes[y] >> 1][y >> 1] = 0;
        }
    }
}

// recon: ColonySmellBN (src/simulation/pheromones.c)
// recon: ColonySmellRN (src/simulation/pheromones.c)
void decay_home_scent(Colony& colony) {
    i16 x;
    i16 y;

    for (x = 0; x < 64; x++) {
        for (y = 0; y < 32; y++) {
            if (colony.home_scent[x][y] != 0) colony.home_scent[x][y]--;
        }
    }
}

// recon: ColonySmellBT (src/simulation/pheromones.c)
void decay_black_trail(Game& g) {
    i16 x;
    i16 y;
    i16 smell;

    for (x = 0; x < 64; x++) {
        for (y = 0; y < 32; y++) {
            smell = g.black.trail_scent[x][y];
            if (smell < 8)
                g.black.trail_scent[x][y] = 0;
            else
                g.black.trail_scent[x][y] = smell - (smell >> 1);
        }
    }
}

// recon: ColonySmellRT (src/simulation/pheromones.c)
void decay_red_trail(Game& g) {
    i16 x;
    i16 y;
    i16 smell;

    for (x = 0; x < 64; x++) {
        for (y = 0; y < 32; y++) {
            smell = g.red.trail_scent[x][y];
            if (smell <= 0) continue;
            if (smell < 8)
                g.red.trail_scent[x][y] = 0;
            else
                g.red.trail_scent[x][y] -= smell >> 1;
        }
    }
}

// recon: SmoothAlarm (src/simulation/pheromones.c)
void smooth_alarm(Game& g) {
    i16 x;
    i16 y;
    i16 sum;
    i16 v;

    for (x = 0; x < 64; x++)
        for (y = 0; y < 32; y++) g.surface.alarm_snapshot[x][y] = g.surface.alarm[x][y];
    for (x = 0; x < 64; x++) {
        for (y = 0; y < 32; y++) {
            sum = 0;
            if (x > 0) sum += g.surface.alarm_snapshot[x - 1][y];
            if (y > 0) sum += g.surface.alarm_snapshot[x][y - 1];
            if (x < 63) sum += g.surface.alarm_snapshot[x + 1][y];
            if (y < 31) sum += g.surface.alarm_snapshot[x][y + 1];
            v = (g.surface.alarm_snapshot[x][y] + (sum >> 2)) >> 1;
            if (v > 8)
                g.surface.alarm[x][y] = v;
            else
                g.surface.alarm[x][y] = 0;
        }
    }
}

// recon: AlarmHere (src/simulation/pheromones.c)
void alarm_here(Game& g, i16 x, i16 y, i16 level) {
    i16 v;

    x >>= 1;
    y >>= 1;
    v = g.surface.alarm[x][y] + level;
    if (v > 200) v = 200;
    g.surface.alarm[x][y] = v;
}

// recon: AlarmHere2 (src/simulation/pheromones.c)
void alarm_here2(Game& g, i16 x, i16 y, i16 level) {
    i16 v;

    x >>= 1;
    y >>= 1;
    v = g.surface.alarm[x][y];
    if (v > level) return;
    g.surface.alarm[x][y] = level;
}

// recon: JamScentBN (src/simulation/pheromones.c)
// recon: JamScentRN (src/simulation/pheromones.c)
// recon: JamScentBT (src/simulation/pheromones.c)
// recon: JamScentRT (src/simulation/pheromones.c)
void jam_scent(ScentGrid& grid, i16 x, i16 y, i16 scent) {
    i16 v;

    v = grid[x >> 1][y >> 1];
    if (v < scent) grid[x >> 1][y >> 1] = scent;
}

// recon: DecTSmell (src/simulation/pheromones.c)
void dec_trail(Game& g, i16 x, i16 y, i16 red) {
    i16 xh;
    i16 yh;

    xh = x >> 1;
    yh = y >> 1;
    if (red) {
        if (g.red.trail_scent[xh][yh] != 0) g.red.trail_scent[xh][yh]--;
    } else {
        if (g.black.trail_scent[xh][yh] != 0) g.black.trail_scent[xh][yh]--;
    }
}

// recon: GetSmellT (src/simulation/pheromones.c)
i16 get_smell_t(const Game& g, i16 x, i16 y, i16 dir, i16 red) {
    i16 nx;
    i16 ny;

    nx = x + g.tables.dx[dir];
    ny = y + g.tables.dy[dir];
    if (nx < 0) return 0;
    if (nx > 63) return 0;
    if (ny < 0) return 0;
    if (ny > 31) return 0;
    if (red) return g.red.trail_scent[nx][ny];
    return g.black.trail_scent[nx][ny];
}

}  // namespace simant
