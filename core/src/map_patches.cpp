#include "simant/map_patches.hpp"
#include "simant/creatures.hpp"
#include "simant/step.hpp"

namespace simant {

// recon: OverlayTileSet (src/ui/edit_view.c)
// recon: edit_load_terrain_tiles (src/ui/edit_view.c)
// Tile uploads are presentation. The selected terrain and movement
// threshold are simulation state. Call only when the set changes.
void select_terrain(Simulation& g, i16 id) {
    // sink: native
    if (g.effects) {
        effect(g, "OverlayTileSet", {0, id});
        return;
    }
    // effect: artifact terrain-resource-setup
    if (id == 1001) {
        g.surface.terrain_set = 1;
        // effect: rule terrain-resource-setup
        g.surface.barrier = 0x90;
    } else if (id == 1000) {
        g.surface.terrain_set = 0;
        g.surface.barrier = 0x50;
    } else {
        // stop: invalid
        throw Fault("OverlayTileSet: unknown terrain ID");
    }
}

// recon: FillMap (src/simulation/map_patches.c)
void fill_map(Simulation& g, i16 x1, i16 x2, i16 y1, i16 y2, i16 tile) {
    i16 x, y;

    for (x = x1; x <= x2; x++)
        for (y = y1; y <= y2; y++) {
            // FillMapLegs can begin a leg at row -1. MapA immediately
            // follows the seed bytes (src/simulation/maps_lists.c).
            // FillMapLegs.negative-row is excluded in play. Keep the
            // direct vector for -1 and identify unsupported earlier rows.
            // stop: excluded FillMapLegs.negative-row
            if (y < -1) throw Fault("FillMapLegs.negative-row: row before -1");
            if (y == -1 && x == 0) {
                auto& seed = g.yard.seeds[15][11];
                seed = (u16(seed) & 0xff) | (u16(tile) << 8);
            } else if (y == -1)
                g.surface.terrain[x - 1][63] = tile;
            else
                g.surface.terrain[x][y] = tile;
        }
}

// recon: FillMapLegs (src/simulation/map_patches.c)
void fill_map_legs(Simulation& g, i16 x1, i16 x2, i16 y1, i16 y2, i16 tile) {
    i16 x, y;

    fill_map(g, x1, x2, y1, y2, tile);
    for (x = x1; x <= x2; x++)
        for (y = y1; y <= y2; y++)
            if (g.sim.below(20) == 0) g.surface.terrain[x][y] = g.sim.below(5) + 0x38;
    fill_map(g, x1, x1 + 3, y1, y1 + 3, 0xc0);
    fill_map(g, x2 - 3, x2, y1, y1 + 3, 0xc0);
    fill_map(g, x1, x1 + 3, y2 - 3, y2, 0xc0);
    fill_map(g, x2 - 3, x2, y2 - 3, y2, 0xc0);
}

// recon: TileFrame1 (src/simulation/map_patches.c)
void tile_frame1(Simulation& g, i16 x1, i16 x2, i16 y1, i16 y2) {
    fill_map(g, x1, x2, y1, y1, 0x54);
    fill_map(g, x1, x2, y2, y2, 0x51);
    fill_map(g, x1, x1, y1, y2, 0x5a);
    fill_map(g, x2, x2, y1, y2, 0x5b);
    g.surface.terrain[x1][y1] = 0x53;
    g.surface.terrain[x2][y1] = 0x55;
    g.surface.terrain[x1][y2] = 0x50;
    g.surface.terrain[x2][y2] = 0x52;
}

// recon: TileFrame2 (src/simulation/map_patches.c)
void tile_frame2(Simulation& g, i16 x1, i16 x2, i16 y1, i16 y2) {
    fill_map(g, x1, x2, y1, y1, 0x51);
    fill_map(g, x1, x2, y2, y2, 0x54);
    fill_map(g, x1, x1, y1, y2, 0x5b);
    fill_map(g, x2, x2, y1, y2, 0x5a);
    g.surface.terrain[x1][y1] = 0x56;
    g.surface.terrain[x2][y1] = 0x58;
    g.surface.terrain[x1][y2] = 0x57;
    g.surface.terrain[x2][y2] = 0x59;
}

// recon: MakeKnob (src/simulation/map_patches.c)
void make_knob(Simulation& g, i16 x, i16 y) {
    const auto& stamp = g.tables.knob;
    i16 i, j;

    for (i = 0; i < 5; i++)
        for (j = 0; j < 5; j++)
            g.surface.terrain[x + i][y + j] = stamp[j * 5 + i];
}

// recon: MakePenny (src/simulation/map_patches.c)
void make_penny(Simulation& g, i16 x, i16 y) {
    const auto& stamp = g.tables.penny;
    i16 i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            g.surface.terrain[x + i][y + j] = stamp[j * 3 + i];
}

// recon: MakeClip (src/simulation/map_patches.c)
void make_clip(Simulation& g, i16 x, i16 y) {
    const auto& stamp = g.tables.clip;
    i16 i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            if (stamp[j * 3 + i]) g.surface.terrain[x + i][y + j] = stamp[j * 3 + i];
}

// recon: MakePlugV (src/simulation/map_patches.c)
void make_plug_v(Simulation& g, i16 x, i16 y) {
    const auto& stamp = g.tables.plug_v;
    i16 i, j;

    for (i = 0; i < 5; i++)
        for (j = 0; j < 4; j++)
            g.surface.terrain[x + i][y + j] = stamp[j * 5 + i];
}

// recon: MakePlugH (src/simulation/map_patches.c)
void make_plug_h(Simulation& g, i16 x, i16 y) {
    const auto& stamp = g.tables.plug_h;
    i16 i, j;

    for (i = 0; i < 4; i++)
        for (j = 0; j < 5; j++)
            g.surface.terrain[x + i][y + j] = stamp[j * 4 + i];
}

// recon: MakeOutletV (src/simulation/map_patches.c)
void make_outlet_v(Simulation& g, i16 x, i16 y) {
    fill_map(g, x, x + 8, y, y + 12, 0x63);
    tile_frame1(g, x, x + 8, y, y + 12);
    make_plug_v(g, x + 2, y + 2);
    make_plug_v(g, x + 2, y + 7);
    g.surface.terrain[x + 4][y + 6] = 0x65;
}

// recon: MakeOutletH (src/simulation/map_patches.c)
void make_outlet_h(Simulation& g, i16 x, i16 y) {
    fill_map(g, x, x + 12, y, y + 8, 0x63);
    tile_frame1(g, x, x + 12, y, y + 8);
    make_plug_h(g, x + 2, y + 2);
    make_plug_h(g, x + 7, y + 2);
    g.surface.terrain[x + 6][y + 4] = 0x65;
}

// recon: MakeSink (src/simulation/map_patches.c)
void make_sink(Simulation& g) {
    fill_map(g, 0x25, 0x5b, 0x1a, 0x38, 1);
    fill_map(g, 0x29, 0x44, 0x21, 0x35, 0xc2);
    fill_map(g, 0x2a, 0x44, 0x23, 0x35, 0xc1);
    tile_frame2(g, 0x28, 0x44, 0x20, 0x35);
    fill_map(g, 0x49, 0x58, 0x21, 0x35, 0xc2);
    fill_map(g, 0x4a, 0x58, 0x23, 0x35, 0xc1);
    tile_frame2(g, 0x48, 0x58, 0x20, 0x35);
    tile_frame1(g, 0x25, 0x5b, 0x1a, 0x38);
    make_knob(g, 0x2c, 0x1b);
    make_knob(g, 0x3c, 0x1b);
    g.surface.terrain[0x3e][0x1d] = 0x4d;
    make_knob(g, 0x34, 0x1b);
    make_knob(g, 0x34, 0x24);
    fill_map(g, 0x34, 0x38, 0x1d, 0x26, 0x4e);
    fill_map(g, 0x34, 0x34, 0x1d, 0x26, 0x43);
    fill_map(g, 0x38, 0x38, 0x1d, 0x26, 0x44);
    g.surface.terrain[0x34][0x28] = 0x45;
    g.surface.terrain[0x38][0x28] = 0x48;
    fill_map(g, 0x36, 0x38, 0x29, 0x2a, 0xc2);
    fill_map(g, 0x39, 0x3a, 0x23, 0x2a, 0xc2);
}

// recon: MakeKitchenWall (src/simulation/map_patches.c)
void make_kitchen_wall(Simulation& g) {
    i16 x, y;

    fill_map(g, 0, 0x7f, 0, 0x17, 0x62);
    fill_map(g, 0, 0x7f, 0x18, 0x3f, 0);
    for (y = 0; y < 0x18; y += 8)
        for (x = 0; x < 128; x++)
            g.surface.terrain[x][y] = 0x68;
    for (x = 0; x < 128; x += 8)
        for (y = 0; y < 0x18; y++)
            if (g.surface.terrain[x][y] == 0x62)
                g.surface.terrain[x][y] = 0x66;
            else
                g.surface.terrain[x][y] = 0x67;
    for (x = 0; x < 128; x++)
        if (g.surface.terrain[x][0x17] == 0x62)
            g.surface.terrain[x][0x17] = 0x68;
        else
            g.surface.terrain[x][0x17] = 0x69;
    make_outlet_v(g, 0x24, 2);
    make_outlet_v(g, 0x54, 2);
    g.surface.drop_direction = 2;
}

// recon: MakeLint2 (src/simulation/map_patches.c)
void make_lint(Simulation& g, i16 x1, i16 x2, i16 y1, i16 y2) {
    i16 x, y;

    for (x = x1; x <= x2; x++)
        for (y = y1; y <= y2; y++)
            if (g.sim.below(200) == 0) g.surface.terrain[x][y] = g.sim.below(2) + 0x3e;
}

// recon: CarpetFloorR (src/simulation/map_patches.c)
void carpet_floor_r(Simulation& g) {
    fill_map(g, 0, 0x69, 0, 0x3f, 3);
    make_lint(g, 0, 0x69, 0, 0x3f);
    fill_map(g, 0x6a, 0x6a, 0, 0x3f, 0x7c);
    fill_map(g, 0x68, 0x69, 0, 0x3f, 0x7b);
    fill_map(g, 0x6a, 0x7f, 0, 0x3f, 0x64);
    make_outlet_h(g, 0x71, 0x23);
    g.surface.drop_direction = 3;
}

// recon: CarpetFloorL (src/simulation/map_patches.c)
void carpet_floor_l(Simulation& g) {
    fill_map(g, 0, 0x14, 0, 0x3f, 0x64);
    fill_map(g, 0x15, 0x15, 0, 0x3f, 0x7a);
    fill_map(g, 0x16, 0x17, 0, 0x3f, 0x7b);
    fill_map(g, 0x17, 0x7f, 0, 0x3f, 3);
    make_lint(g, 0x17, 0x7f, 0, 0x3f);
    make_outlet_h(g, 2, 0x19);
    g.surface.drop_direction = 1;
}

// recon: FloorTiles (src/simulation/map_patches.c)
void floor_tiles(Simulation& g) {
    i16 x, y;

    for (x = 0; x < 128; x++)
        for (y = 0; y < 64; y++)
            if (((x >> 4) + (y >> 4)) & 1)
                g.surface.terrain[x][y] = 0;
            else
                g.surface.terrain[x][y] = 1;
    for (y = 0; y < 64; y += 16)
        for (x = 0; x < 128; x++)
            if ((x + y) & 0x10)
                g.surface.terrain[x][y] = 0x60;
            else
                g.surface.terrain[x][y] = 0x61;
    for (x = 0; x < 128; x += 16)
        for (y = 0; y < 64; y++)
            if (g.surface.terrain[x][y] < 2) {
                if ((x + y) & 0x10)
                    g.surface.terrain[x][y] = 0x5e;
                else
                    g.surface.terrain[x][y] = 0x5f;
            } else {
                if ((x + y) & 0x10)
                    g.surface.terrain[x][y] = 0x5d;
                else
                    g.surface.terrain[x][y] = 0x5c;
            }
    g.surface.drop_direction = 0;
}

// recon: AddRock3 (src/simulation/map_patches.c)
void add_rock3(Simulation& g, i16 x, i16 y, i16 shape) {
    i16 i, j, t, k;

    k = shape * 3;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            if (g.tables.rocks3[(k + j) * 3 + i] && g.surface.terrain[x + i][y + j] > 0x10) return;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            if ((t = g.tables.rocks3[(k + j) * 3 + i]) != 0) g.surface.terrain[x + i][y + j] = t;
}

// recon: AddRock5 (src/simulation/map_patches.c)
void add_rock5(Simulation& g, i16 x, i16 y, i16 shape) {
    i16 i, j, t, k;

    k = shape * 5;
    for (i = 0; i < 5; i++)
        for (j = 0; j < 5; j++)
            if (g.tables.rocks5[(k + j) * 5 + i] && g.surface.terrain[x + i][y + j] > 0x10) return;
    for (i = 0; i < 5; i++)
        for (j = 0; j < 5; j++)
            if ((t = g.tables.rocks5[(k + j) * 5 + i]) != 0) g.surface.terrain[x + i][y + j] = t;
}

// recon: AddRocks (src/simulation/map_patches.c)
void add_rocks(Simulation& g) {
    const i16 n = g.sim.below(3) + 2;
    // DOS draws y before x even when the rock is rejected.
    for (i16 i = 0; i < n; ++i) {
        for (i16 shape = 0; shape < 6; ++shape) {
            const i16 y = g.sim.below(0x3a);
            const i16 x = g.sim.below(0x7a);
            add_rock5(g, x, y, shape);
        }
    }
    for (i16 i = 0; i < n * 2; ++i) {
        for (i16 shape = 0; shape < 6; ++shape) {
            const i16 y = g.sim.below(0x3c);
            const i16 x = g.sim.below(0x7c);
            add_rock3(g, x, y, shape);
        }
    }
}

// recon: MakeHousePatch (src/simulation/map_patches.c)
void make_house_patch(Simulation& g, i16 n) {
    if (g.surface.terrain_set != 1) {
        g.surface.tileset_id = 1001;
        select_terrain(g, 1001);
    }
    init_ant_lions(g, 0);
    init_pillar(g);
    switch (n.raw()) {
    case 0:
        make_kitchen_wall(g);
        make_sink(g);
        break;
    case 2:
    case 3:
    case 17:
    case 18:
    case 19:
    case 33:
    case 34:
    case 35:
        floor_tiles(g);
        break;
    case 4:
    case 10:
    case 11:
    case 13:
    case 14:
        carpet_floor_l(g);
        break;
    case 5:
        carpet_floor_l(g);
        fill_map(g, 0x18, 0x46, 0x14, 0x3f, 2);
        make_penny(g, 0x28, 0x2d);
        break;
    case 6:
        carpet_floor_l(g);
        fill_map(g, 0x18, 0x46, 0, 0x3f, 2);
        make_penny(g, 0x20, 0x14);
        make_clip(g, 0x26, 0x37);
        break;
    case 7:
        carpet_floor_l(g);
        fill_map(g, 0x18, 0x46, 0, 0x14, 2);
        make_clip(g, 0x2a, 0x0a);
        break;
    case 8:
        carpet_floor_l(g);
        fill_map_legs(g, 0x18, 0x36, 0x0f, 0x2d, 2);
        make_clip(g, 0x1c, 0x22);
        break;
    case 9:
        fill_map(g, 0, 0x7f, 0, 0x3f, 3);
        g.surface.drop_direction = 2;
        break;
    case 12:
        carpet_floor_l(g);
        fill_map_legs(g, 0x2d, 0x5f, 8, 0x2e, 2);
        break;
    case 15:
        carpet_floor_l(g);
        fill_map_legs(g, 0x32, 0x64, 0x0a, 0x2d, 2);
        make_penny(g, 0x4b, 0x22);
        break;
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
        carpet_floor_r(g);
        break;
    case 36:
    case 37:
        fill_map(g, 0, 0x7f, 0, 0x3f, 0);
        g.surface.drop_direction = 2;
        break;
    default:
        make_kitchen_wall(g);
        break;
    }
}

// recon: MakeYardPatch (src/simulation/map_patches.c)
void make_yard_patch(Simulation& g) {
    i16 row, col, i, t;

    if (g.surface.terrain_set != 0) {
        g.surface.tileset_id = 1000;
        select_terrain(g, 1000);
    }
    for (row = 0; row < 128; row++)
        for (col = 0; col < 64; col++)
            g.surface.terrain[row][col] = g.sim.rand16();
    add_rocks(g);
    init_ant_lions(g, g.sim.rand4() + 1);
    init_pillar(g);
    for (i = 0; i < 20; i++) {
        row = g.sim.below(0x7d) + 1;
        col = g.sim.below(0x3d) + 1;
        if (g.surface.terrain[row][col] < 0x18 && g.surface.terrain[row + 1][col] < 0x18 &&
            g.surface.terrain[row][col + 1] < 0x18 && g.surface.terrain[row + 1][col + 1] < 0x18) {
            g.surface.terrain[row][col] = 0x20;
            g.surface.terrain[row + 1][col] = 0x21;
            g.surface.terrain[row][col + 1] = 0x22;
            g.surface.terrain[row + 1][col + 1] = 0x23;
        }
    }
    for (i = 0; i < 30; i++) {
        row = g.sim.below(0x7d) + 1;
        col = g.sim.below(0x3d) + 1;
        if (g.surface.terrain[row][col] < 0x18 && g.surface.terrain[row + 1][col] < 0x18) {
            t = (g.sim.below(2) + 0x12) << 1;
            g.surface.terrain[row][col] = t;
            g.surface.terrain[row + 1][col] = t + 1;
        }
    }
    for (i = 0; i < 100; i++) {
        row = g.sim.below(0x7d) + 1;
        col = g.sim.below(0x3d) + 1;
        if (g.surface.terrain[row][col] < 0x18) g.surface.terrain[row][col] = 0x28;
    }
    for (i = 0; i < 128; i++) {
        row = g.sim.below(0x7d) + 1;
        col = g.sim.below(0x3d) + 1;
        if (g.surface.terrain[row][col] < 0x18) g.surface.terrain[row][col] = 0x51;
    }
}

// recon: MakeMap (src/simulation/map_patches.c)
void make_map(Simulation& g, i16 x, i16 y) {
    i16 n;

    n = (x << 4) + y;
    if (n > 0x25)
        make_yard_patch(g);
    else
        make_house_patch(g, n);
}

}  // namespace simant
