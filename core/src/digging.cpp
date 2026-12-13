#include "simant/digging.hpp"
#include "simant/life_tiles.hpp"

namespace simant {

// recon: CanBeHouseHole (src/simulation/digging.c)
i16 can_be_house_hole(i16 v) {
    if (v == 0) return 0x86;
    if (v == 2) return 0x8a;
    if (v == 3) return 0x8a;
    if (v >= 0x5e) {
        if (v < 0x62) return v + 0x22;
        if (v == 0x66) return 0x85;
        if (v == 0x68) return 0x84;
    }
    return 0;
}

// recon: HoleBorder (src/simulation/digging.c)
void hole_border(Simulation& g, i16 x, i16 y) {
    i16 i;
    i16 nx;
    i16 ny;

    for (i = 0; i < 8; i++) {
        ny = g.tables.dy[i] + y;
        nx = g.tables.dx[i] + x;
        if (nx < 0 || nx > 127 || ny < 0 || ny > 63) continue;
        if (g.surface.terrain[nx][ny] < tile_ids::yard_hole)
            g.surface.terrain[nx][ny] = g.tables.hole_border[i];
    }
}

// recon: RIsItDirt (src/simulation/digging.c)
i16 smoothing_solid(i16 v) {
    if (v < tile_ids::dirt_first) return 0;
    if (v > tile_ids::smooth_dry_last && v < 0x4f) return 0;
    return 1;
}

// recon: SmoothEdgesR (src/simulation/digging.c)
// recon: SmoothEdgesB (src/simulation/digging.c)
void smooth_edges(Simulation& g, Nest& nest, i16 x, i16 y) {
    i16 v;
    i16 bits;

    if (x < 0 || x > 63 || y > 63 || (g.rules().skip_negative_row && y < 0)) return;
    if (y == 0) {
        if (nest.terrain[x][y] < 0x30) nest.terrain[x][y] = tile_ids::nest_hole;
        return;
    }
    // DigTileThem at row zero smooths row -1. The original addresses
    // column * 64 - 1, but still uses y == -1 for the neighbour tests.
    auto cell = [&](i16 column) -> u8& {
        // SmoothEdges.negative-row. At column zero the preceding byte
        // belongs to the last column of the preceding terrain grid.
        if (y == -1 && column == 0) {
            if (&nest == &g.black.nest) return g.surface.terrain[127][63];
            if (&nest == &g.red.nest) return g.black.nest.terrain[63][63];
            // stop: invalid
            throw Fault("SmoothEdges.negative-row: unknown nest");
        }
        if (y == -1) return nest.terrain[column - 1][63];
        return nest.terrain[column][y];
    };
    v = cell(x);
    if (v < tile_ids::dirt_first) return;
    if (v > tile_ids::smooth_dry_last && v < 0x4f) return;
    v = v > 0x4d ? i16{0x2f} : i16{0};
    bits = 0;
    if (y < 2)
        bits = 1;
    else if (smoothing_solid(nest.terrain[x][y - 1]))
        bits = 1;
    if (x > 0x3e)
        bits |= 2;
    else if (smoothing_solid(cell(x + 1)))
        bits |= 2;
    if (y > 0x3e)
        bits |= 4;
    else if (smoothing_solid(nest.terrain[x][y + 1]))
        bits |= 4;
    if (x < 1)
        bits |= 8;
    else if (smoothing_solid(cell(x - 1)))
        bits |= 8;
    if (bits)
        cell(x) = bits + v + 0x1f;
    else if (v == 0)
        cell(x) = g.sim.rand8();
    else
        cell(x) = 0x4e;
}

// recon: DigTileB (src/simulation/digging.c)
// recon: DigTileR (src/simulation/digging.c)
// CheatKeys.queen-right-edge. Only the addressed byte changes tables.
// Counts, smoothing and exit neighbour tests keep the original coordinates.
static u8& dig_terrain(Simulation& g, Nest& nest, i16 x, i16 y) {
    if (x < 64) return nest.terrain[x][y];
    // stop: invalid
    if (x > 129) throw Fault("CheatKeys.queen-right-edge: terrain beyond last column");
    if (&nest == &g.black.nest) {
        if (x < 128) return g.red.nest.terrain[x - 64][y];
        return g.black.nest.exits[x - 128][y];
    }
    if (x < 128) return g.black.nest.exits[x - 64][y];
    return g.red.nest.exits[x - 128][y];
}

// recon: FixExitMapB (src/simulation/digging.c)
// recon: FixExitMapR (src/simulation/digging.c)
static u8& dig_exit(Simulation& g, Nest& nest, i16 x, i16 y) {
    if (x < 64) return nest.exits[x][y];
    // stop: invalid
    if (x > 129) throw Fault("CheatKeys.queen-right-edge: exit beyond last column");
    if (&nest == &g.black.nest) {
        if (x < 128) return g.red.nest.exits[x - 64][y];
        return g.surface.life[x - 128][y];
    }
    return g.surface.life[x - 64][y];
}

// recon: FixExitMapR (src/simulation/digging.c)
// recon: FixExitMapB (src/simulation/digging.c)
void fix_exit_map(Simulation& g, Nest& nest, i16 x, i16 y) {
    i16 i;
    i16 nx;
    i16 ny;
    i16 best;

    auto& exit = dig_exit(g, nest, x, y);
    if (y < 2) {
        if (dig_terrain(g, nest, x, y) == tile_ids::nest_hole)
            exit = 0xff;
        else
            exit = 0xfe;
        return;
    }
    best = 0;
    for (i = 0; i < 8; i++) {
        nx = g.tables.dx[i] + x;
        ny = g.tables.dy[i] + y;
        if (nx < 0 || nx > 63 || ny < 0 || ny > 63) continue;
        if (nest.exits[nx][ny] > best) best = nest.exits[nx][ny];
    }
    if (best)
        exit = best - 1;
    else
        exit = 0;
}

// recon: DigTileB (src/simulation/digging.c)
// recon: DigTileR (src/simulation/digging.c)
// recon: DigTileThemB (src/simulation/digging.c)
// recon: DigTileThemR (src/simulation/digging.c)
static void count_dig(Nest& nest, i16 x, i16 y) {
    nest.total_x += x;
    nest.total_y += y;
    ++nest.dug;
    if (nest.dug > 0) {
        nest.center_x = nest.total_x / nest.dug;
        nest.center_y = nest.total_y / nest.dug;
    }
}

// recon: DigTileB (src/simulation/digging.c)
// recon: DigTileR (src/simulation/digging.c)
// recon: DigTileThemB (src/simulation/digging.c)
// recon: DigTileThemR (src/simulation/digging.c)
static void finish_dig(Simulation& g, Nest& nest, i16 x, i16 y) {
    smooth_edges(g, nest, x, y - 1);
    smooth_edges(g, nest, x + 1, y);
    smooth_edges(g, nest, x, y + 1);
    smooth_edges(g, nest, x - 1, y);
    fix_exit_map(g, nest, x, y);
}

// recon: DigTileB (src/simulation/digging.c)
// recon: DigTileR (src/simulation/digging.c)
void dig_tile(Simulation& g, Side side, i16 x, i16 y) {
    Nest& nest = side == Side::black ? g.black.nest : g.red.nest;
    auto& tile = dig_terrain(g, nest, x, y);
    if (is_dirt(tile)) {
        tile = g.sim.rand8();
        count_dig(nest, x, y);
        if (side == Side::black && y > 0x35 && g.sim.below(64) == 0) {
            tile = 0x14;
            dig_tile(g, Side::red, x, y);
            dig_terrain(g, g.red.nest, x, y) = 0x14;
        }
    }
    finish_dig(g, nest, x, y);
}

// recon: MakeNewHoleB (src/simulation/digging.c)
// recon: MakeNewHoleR (src/simulation/digging.c)
void make_new_hole(Simulation& g, Side side, i16 x) {
    Nest& nest = side == Side::black ? g.black.nest : g.red.nest;
    const i16 start = g.sim.below(31);
    for (i16 i = 0; i < 34; ++i) {
        const i16 offset = (start + i) % 32;
        // The nest column x is the surface row. Only the horizontal scan mirrors.
        const i16 y = side == Side::black ? offset + 2 : 0x7e - offset;
        if (g.surface.terrain_set) {
            const i16 tile = can_be_house_hole(g.surface.terrain[y][x]);
            if (!tile) continue;
            g.surface.terrain[y][x] = tile;
        } else {
            if (!is_clear_3x3(g, 1, y, x)) continue;
            g.surface.terrain[y][x] = tile_ids::yard_hole;
        }
        nest.last_hole[0] = y;
        nest.last_hole[1] = x;
        nest.last_exit[0] = x;
        nest.last_exit[1] = 0;
        if (!g.surface.terrain_set) hole_border(g, y, x);
        nest.holes[x] = y;
        dig_tile(g, side, x, 1);
        break;
    }
}

// recon: DigTileThemB (src/simulation/digging.c)
// recon: DigTileThemR (src/simulation/digging.c)
i16 dig_tile_them(Simulation& g, Side side, i16 x, i16 y) {
    Nest& nest = side == Side::black ? g.black.nest : g.red.nest;
    // DigTileThem.row-zero is excluded in play but the direct row-zero
    // vectors still require the hole and smoothing calls below.
    if (y == 0 && (x < 0 || x > 63))
        // stop: excluded DigTileThem.row-zero
        throw Fault("DigTileThem.row-zero: column outside nest");
    if (y < 0x3f && !is_dirt(nest.terrain[x][y + 1])) return 0;
    if (y > 2 && !is_dirt(nest.terrain[x][y - 1])) return 0;
    if (x == 0 || x > 0x3e) return 0;
    if (y == 0) {
        nest.terrain[x][y] = tile_ids::nest_hole;
        make_new_hole(g, side, x);
    } else {
        nest.terrain[x][y] = g.sim.rand8();
    }
    count_dig(nest, x, y);
    finish_dig(g, nest, x, y);
    return 1;
}

// recon: DigMyTile (src/simulation/digging.c)
void dig_my_tile(Simulation& g, i16 plane, i16 x, i16 y) {
    if (is_diggable(g, plane, x, y)) {
        const Side side = plane == 2 ? Side::black : Side::red;
        if (y <= 1) {
            Nest& nest = side == Side::black ? g.black.nest : g.red.nest;
            nest.terrain[x][0] = tile_ids::nest_hole;
            make_new_hole(g, side, x);
            if (y != 1) return;
        }
        dig_tile(g, side, x, y);
    }
}

// recon: DigOutRNest (src/simulation/world_generation.c)
// recon: DigOutBNest (src/simulation/world_generation.c)
void dig_out_nest(Simulation& g, Side side, i16 count) {
    const Nest& nest = side == Side::black ? g.black.nest : g.red.nest;
    i16 dir, y, x, new_x, new_y;

    dir = 4;
    y = 1;
    x = 0x20;
    dig_tile(g, side, x, y);
    for (; count != 0; count--) {
        dir = (g.sim.below(5) + dir - 3) & 7;
        new_x = x + g.tables.dx[dir];
        new_y = y + g.tables.dy[dir];
        if (new_x < 1) {
            new_x = 1;
            dir = 2;
        } else if (new_x > 0x3e) {
            new_x = 0x3e;
            dir = 6;
        }
        if (new_y < 2) {
            new_y = 1;
            dir = 4;
        } else if (new_y > 0x3e) {
            new_y = 0x3e;
            dir = 0;
        }
        if (dig_tile_them(g, side, new_x, new_y) == 1) {
            x = new_x;
            y = new_y;
            if (y == 1 && nest.holes[x] == 0) make_new_hole(g, side, new_x);
        }
    }
}

// recon: DigMyNewHole (src/simulation/digging.c)
i16 dig_my_new_hole(Simulation& g, i16 x, i16 y) {
    i16 result = 0;
    if (x >= 1 && x <= 127 && y >= 1 && y <= 63) {
        if (g.surface.terrain_set) {
            if (g.surface.terrain[x][y] < 0xc8) result = 1;
        } else
            result = is_clear_3x3(g, 1, x, y);
        if (result == 1) create_new_hole(g, x, y);
    }
    return result;
}

// recon: CreateNewHole (src/simulation/digging.c)
void create_new_hole(Simulation& g, i16 x, i16 y) {
    if (x < 1 || x >= 0x7f || y < 1 || y >= 0x3f) return;
    if (g.surface.terrain_set)
        g.surface.terrain[x][y] = 0x59;
    else {
        g.surface.terrain[x][y] = tile_ids::yard_hole;
        hole_border(g, x, y);
    }
    const Side side = x < 0x40 ? Side::black : Side::red;
    Nest& nest = side == Side::black ? g.black.nest : g.red.nest;
    nest.holes[y] = x;
    dig_tile(g, side, y, 1);
    nest.last_hole[0] = x;
    nest.last_hole[1] = y;
    nest.last_exit[0] = y;
    nest.last_exit[1] = 0;
}

// recon: FloodNestB (src/simulation/digging.c)
void flood_black_nest(Simulation& g) {
    auto& map = g.black.nest.terrain;
    for (i16 x = 0; x < 64; x++) {
        for (i16 y = 3; y < 64; y++) {
            i16 v = map[x][y];
            if (v >= 0x20 && v <= 0x2d)
                map[x][y] += 0x31;
            else if (map[x][y] <= 0x13)
                map[x][y] = 0x50;
        }
    }
}

}  // namespace simant
