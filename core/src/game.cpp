#include "simant/world_generation.hpp"

#include "table.hpp"

namespace simant {

// recon: InitSimVars (src/simulation/world_generation.c)
void init_sim_vars(Game& game) {
    game.clocks.speed = 1;  // Normal
    game.player.warn_health = 30;
    game.warn_black_health = 30;
    game.controls.experimental_tool = 0;  // Magnify
    game.red.swarm_count = 0;
    game.black.swarm_count = 0;
    game.red.stored_queens = 0;
    game.black.stored_queens = 0;
}

// recon: initStuff (src/resources/game_strings.c)
// Load-time data from src/simulation/{tables,digging,food_water_counts}.c and src/ui/edit_view.c.
// The caller supplies decoded sine words and seeds, never a clock.
Game::Game() {
    view.balloons.spider.index = -1;
    tables.dx = table<i8>({0, 1, 1, 1, 0, -1, -1, -1});
    tables.dy = table<i8>({-1, -1, 0, 1, 1, 1, 0, -1});
    tables.search_dirs = table<i8>({0, 1, -1, 2, -2, 3, -3, 4});
    tables.uncarry = table<i8>({0, 2, 2, 2, 4, 2, 6, 6, 8, 6, 10, 11, 12, 13, 14, 15});
    tables.red_hatch_castes = table<i8>({2, 2, 2, 2, 2, 6, 6, 6, 4, 4, 8, 8, 2, 2, 2, 6,
                                         4, 8, 2, 2, 2, 2, 6, 6, 2, 2, 2, 2, 2, 6, 6, 6,
                                         2, 2, 2, 2, 2, 2, 6, 6, 2, 2, 2, 2, 2, 2, 2, 6});
    // food_water_counts.c uses unsigned offsets, including 255.
    tables.food_dx = table<u8>({0, 1, 0, 255});
    tables.food_dy = table<u8>({255, 0, 1, 0});
    tables.hole_border = table<u8>({0x19, 0x1a, 0x1c, 0x1f, 0x1e, 0x1d, 0x1b, 0x18});
    tables.sow = table<u8>({0x72, 0x73, 0x71, 0x70, 0x72, 0x73, 0x71, 0x70});
    tables.rocks5 = table<u8>(
        {0,    0x5b, 0x54, 0x55, 0,    0x5b, 0x5c, 0x5c, 0x56, 0,    0x5a, 0x5c, 0x5c, 0x5e, 0x55,
         0x59, 0x5d, 0x5c, 0x5c, 0x56, 0,    0x59, 0x58, 0x58, 0x57, 0,    0,    0x5b, 0x54, 0x55,
         0,    0x5b, 0x5c, 0x5c, 0x56, 0x5b, 0x5c, 0x5c, 0x5f, 0x57, 0x5a, 0x5f, 0x58, 0x57, 0,
         0x59, 0x57, 0,    0,    0,    0,    0,    0x5b, 0x54, 0x55, 0x5b, 0x54, 0x5c, 0x5f, 0x57,
         0x5a, 0x5f, 0x58, 0x57, 0,    0x59, 0x57, 0,    0,    0,    0,    0,    0,    0,    0,
         0,    0,    0,    0,    0,    0x5b, 0x54, 0x54, 0x54, 0x55, 0x59, 0x5d, 0x5c, 0x5c, 0x56,
         0,    0x59, 0x5d, 0x5c, 0x56, 0,    0,    0x59, 0x58, 0x57, 0x5b, 0x54, 0x54, 0x54, 0x55,
         0x59, 0x5d, 0x5c, 0x5f, 0x57, 0,    0x5a, 0x5c, 0x56, 0,    0x5b, 0x5c, 0x5f, 0x57, 0,
         0x59, 0x58, 0x57, 0,    0,    0,    0,    0x5b, 0x54, 0x55, 0,    0x5b, 0x5c, 0x5f, 0x57,
         0x5b, 0x5c, 0x5c, 0x56, 0,    0x59, 0x5d, 0x5c, 0x5e, 0x55, 0,    0x59, 0x58, 0x58, 0x57});
    tables.rocks3 = table<u8>({0x5b, 0x54, 0x55, 0x5a, 0x5c, 0x56, 0x59, 0x58, 0x57, 0x5b, 0x55,
                               0,    0x59, 0x5e, 0x55, 0,    0x59, 0x57, 0x5b, 0x54, 0x55, 0x59,
                               0x58, 0x57, 0,    0,    0,    0x5b, 0x55, 0,    0x59, 0x57, 0,
                               0,    0,    0,    0x5b, 0x55, 0,    0x5a, 0x56, 0,    0x59, 0x57,
                               0,    0x5b, 0x55, 0,    0x5a, 0x5e, 0x55, 0x59, 0x58, 0x57});
    tables.speed_tail = table<u8>({0x15, 0, 7, 0, 0, 0, 0xff, 0xff, 0, 1, 2, 3});
    tables.map_mode_tail = table<u8>({1, 0});
    tables.dirty_tail = table<u8>(
        {1,    0, 2,    0, 7,    0, 9,    0, 0x0a, 0, 0x0b, 0, 0x0d, 0,   0x0e, 0, 0x0f, 0, 0x11, 0,
         0x12, 0, 0x13, 0, 0x14, 0, 0x17, 0, 0x15, 0, 0x16, 0, 0x17, 0,   0x18, 0, 0x18, 0, 0x1a, 0,
         0x1b, 0, 0x1c, 0, 0x1d, 0, 0x1e, 0, 0x20, 0, 0x23, 0, 0x24, 0,   0x25, 0, 0x26, 0, 0x28, 0,
         0x2a, 0, 0x2d, 0, 0x2c, 0, 0x2f, 0, 0x31, 0, 0x29, 0, 0xff, 0xff});
    tables.edit_modes = table<i16>({0, 0, 1, 2});
    controls.ideal_caste = table<i16>({0x3c, 0x28, 0, 0, 4, 6, 2});
    controls.activity.defaults = table<i16>({i16(u16{0x9999}), 0x3333, 0x3333});
    controls.activity.presets[0] = table<u16>({0x9999, 0x3333, 0x3333});
    controls.activity.presets[1] = table<u16>({0xffff, 0, 0});
    controls.activity.presets[2] = table<u16>({0, 0xffff, 0});
    controls.activity.presets[3] = table<u16>({0, 0, 0xffff});
    controls.caste.defaults = table<i16>({0, i16(u16{0x9999}), 0x6666});
    controls.caste.presets[0] = table<u16>({0, 0x9999, 0x6666});
    controls.caste.presets[1] = table<u16>({0x7fff, 0x3fff, 0x3fff});
    controls.caste.presets[2] = table<u16>({0, 0xffff, 0});
    controls.caste.presets[3] = table<u16>({0, 0, 0xffff});

    controls.caste.automatic = 1;
    controls.caste.show_percent = 1;

    // OverlayOutsideTiles (src/platform/block_helpers.c), before InitSimVars.
    surface.barrier = 0x50;
    init_sim_vars(*this);
}

}  // namespace simant
