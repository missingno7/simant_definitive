#include "simant/pheromones.hpp"

namespace simant {

// recon: FillHolesBN (src/simulation/pheromones.c)
// recon: FillHolesRN (src/simulation/pheromones.c)
void fill_holes(const Simulation& g, Colony& colony) {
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
void decay_black_trail(Simulation& g) {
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
void decay_red_trail(Simulation& g) {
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
void smooth_alarm(Simulation& g) {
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

// recon: GetNestDir (src/simulation/strategy.c)
// recon: GetForageDir (src/simulation/strategy.c)
// DoAntSimA.queen-live-slot. Only the eight neighbouring reads in the
// direction searches mask their coordinates. Resolve the current byte
// once, including for a conditional write.
template<class Operation>
static u8 visit_scent(Simulation& g, Scent field, i16 x, i16 y, Operation op) {
    if (x < 0 || x > 256 || y < 0 || y > 256)
        // stop: invalid
        throw Fault("DoAntSimA.queen-live-slot: scent coordinates");
    const i16 h = 32 * (x >> 1) + (y >> 1);
    auto grid = [&](ScentGrid& cells, i16 offset) { return op(cells[offset >> 5][offset & 31]); };
    switch (field) {
    case Scent::alarm:
        if (h < 2048) return grid(g.surface.alarm, h);
        if (h < 4096) return grid(g.surface.reserved_scent, h - 2048);
        return grid(g.black.home_scent, h - 4096);
    case Scent::black_home:
        if (h < 2048) return grid(g.black.home_scent, h);
        if (h < 4096) return grid(g.black.trail_scent, h - 2048);
        return grid(g.red.home_scent, h - 4096);
    case Scent::black_trail:
        if (h < 2048) return grid(g.black.trail_scent, h);
        if (h < 4096) return grid(g.red.home_scent, h - 2048);
        if (h == 4096)
            // stop: excluded DoAntSimA.queen-machine-bytes
            throw Fault("DoAntSimA.queen-machine-bytes: PherMapBT+4096 alignment byte");
        return grid(g.red.trail_scent, h - 4097);
    case Scent::red_home: {
        if (h < 2048) return grid(g.red.home_scent, h);
        if (h == 2048)
            // stop: excluded DoAntSimA.queen-machine-bytes
            throw Fault("DoAntSimA.queen-machine-bytes: PherMapRN+2048 alignment byte");
        if (h < 3937) return grid(g.red.trail_scent, h - 2049);
        // The offset wraps in the RN frame. YMapSeeds is little-endian.
        const i16 k = h - 3937;
        auto& word = g.yard.seeds[k / 24][k / 2 % 12];
        const i16 shift = (k & 1) * 8;
        u8 byte = word >> shift;
        const u8 result = op(byte);
        if (byte != u8(word >> shift)) word = (word & ~(i16{0xff} << shift)) | (byte << shift);
        return result;
    }
    case Scent::red_trail: {
        if (h < 2048) return grid(g.red.trail_scent, h);
        if (h >= 2610 && h < 2624)
            // stop: excluded DoAntSimA.queen-machine-bytes
            throw Fault("DoAntSimA.queen-machine-bytes: gap before save_record_table");
        if (!g.trail_neighbours)
            // stop: excluded DoAntSimA.queen-machine-bytes
            throw Fault("DoAntSimA.queen-machine-bytes: missing loaded PherMapRT neighbours");
        auto& bytes = *g.trail_neighbours;
        if (h < 2304) return op(bytes.header[h - 2048]);
        if (h < 2610) return op(bytes.shortage_format[h - 2304]);
        auto& byte = bytes.descriptors[h - 2624];
        const u8 before = byte;
        const u8 result = op(byte);
        if (byte != before) bytes.changed = true;
        return result;
    }
    }
    // stop: invalid
    throw Fault("Unknown scent grid");
}

// recon: GetNestDir (src/simulation/strategy.c)
u8 scent_at(Simulation& g, Scent field, i16 x, i16 y) {
    return visit_scent(g, field, x, y, [](u8 value) { return value; });
}

// recon: AlarmHere (src/simulation/pheromones.c)
void alarm_here(Simulation& g, i16 x, i16 y, i16 level) {
    visit_scent(g, Scent::alarm, x, y, [&](u8& byte) {
        i16 v = byte + level;
        if (v > 200) v = 200;
        return byte = v;
    });
}

// recon: AlarmHere2 (src/simulation/pheromones.c)
void alarm_here2(Simulation& g, i16 x, i16 y, i16 level) {
    visit_scent(g, Scent::alarm, x, y, [&](u8& byte) {
        if (byte <= level) byte = level;
        return byte;
    });
}

// recon: JamScentBN (src/simulation/pheromones.c)
// recon: JamScentRN (src/simulation/pheromones.c)
// recon: JamScentBT (src/simulation/pheromones.c)
// recon: JamScentRT (src/simulation/pheromones.c)
void jam_scent(Simulation& g, Scent field, i16 x, i16 y, i16 scent) {
    visit_scent(g, field, x, y, [&](u8& byte) {
        if (byte < scent) byte = scent;
        return byte;
    });
}

// recon: DecTSmell (src/simulation/pheromones.c)
void dec_trail(Simulation& g, i16 x, i16 y, i16 red) {
    visit_scent(g, red ? Scent::red_trail : Scent::black_trail, x, y, [](u8& byte) {
        if (byte) --byte;
        return byte;
    });
}

// recon: GetSmellT (src/simulation/pheromones.c)
i16 get_smell_t(const Simulation& g, i16 x, i16 y, i16 dir, i16 red) {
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
