#include "simant/world_generation.hpp"

#include "simant/table.hpp"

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
// Load-time data from src/simulation/{tables,digging,food_water_counts,surface_ants}.c
// and src/ui/edit_view.c.
// The caller supplies decoded sine words and seeds, never a clock.
Game::Game() {
    // recon: YellowEatPnt (src/simulation/tables.c)
    view.eating_offset = table<i16>({72, 62});
    view.eating_tail = table<u8>({3, 1, 3, 3, 2, 2, 4, 5, 6, 1, 4, 4, 6, 0});
    // recon: HistGraphColors (src/simulation/tables.c)
    history.graph_colors = table<u8>({
        0x0F, 0x00, 0x08, 0x00, 0x0D, 0x00, 0x09, 0x00, 0x0A, 0x00, 0x03, 0x00, 0x02, 0x00, 0x04, 0x00,
        0x0B, 0x00, 0x05, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x55, 0x00, 0x00, 0x5B, 0x54,
        0x00, 0x57, 0x00, 0x56, 0x59, 0x58, 0x5A, 0x5C, 0x00, 0x1B, 0x1A, 0x1F, 0x1D, 0x18, 0x1A, 0x1F,
        0x1C, 0x1B, 0x19, 0x1F, 0x1E, 0x18, 0x19, 0x1F});
    controls.experiment_subtypes = table<i8>({-1, 0, 0, 0, 0, 0, 0, -1});
    history.graphs.fill(-32768); // shownGraphs (src/ui/history_window.c)
    view.balloons.spider.index = -1;
    tables.dx = table<i8>({0, 1, 1, 1, 0, -1, -1, -1});
    tables.dy = table<i8>({-1, -1, 0, 1, 1, 1, 0, -1});
    // src/simulation/tables.c and the local movement tables in yard.c.
    tables.boy_dx = table<i8>({4, 6, -4, -6});
    tables.boy_dy = table<i8>({-4, 0, 4, 0});
    tables.caste_modes = table<i8>({8, 1, 0, 3, 14, 5, 0, 3, 14, 5, 0, 0, 9, 9, 10, 0});
    tables.soldier_modes[0] = table<i8>({7, 7, 7, 7, 7, 7, 7, 7});
    tables.soldier_modes[1] = table<i8>({1, 2, 2, 2, 2, 2, 2, 2});
    tables.soldier_modes[2] = table<i8>({2, 2, 2, 4, 4, 2, 2, 2});
    tables.soldier_modes[3] = table<i8>({2, 4, 4, 4, 4, 4, 4, 2});
    tables.soldier_modes[4] = table<i8>({2, 2, 2, 2, 2, 2, 2, 2});
    tables.soldier_modes[5] = table<i8>({2, 2, 2, 2, 2, 2, 2, 2});
    tables.worker_modes[0] = table<i8>({1, 2, 7, 7, 7, 7, 7, 7});
    tables.worker_modes[1] = table<i8>({4, 1, 1, 1, 4, 2, 2, 2});
    tables.worker_modes[2] = table<i8>({13, 13, 13, 4, 4, 4, 2, 2});
    tables.worker_modes[3] = table<i8>({13, 13, 4, 4, 4, 4, 4, 2});
    tables.worker_modes[4] = table<i8>({1, 1, 1, 2, 2, 2, 2, 2});
    tables.worker_modes[5] = table<i8>({1, 2, 2, 2, 2, 2, 2, 2});
    tables.dx9 = table<i8>({0, 0, 1, 1, 1, 0, -1, -1, -1, 0});
    tables.dy9 = table<i8>({0, -1, -1, 0, 1, 1, 1, 0, -1, 0});
    tables.spider_x = table<i8>({0, 3, 4, 3, 0, -3, -4, -3});
    tables.spider_y = table<i8>({-4, -3, 0, 3, 4, 3, 0, -3});
    tables.seat_x = table<i8>({0, 1, 1, 1, 0, -1, -1, -1});
    tables.seat_y = table<i8>({-1, -1, 0, 1, 1, 1, 0, -1});
    tables.turn[0] = table<i8>({0, 1, 1, 1, 7, 7, 7, 7});
    tables.turn[1] = table<i8>({0, 1, 2, 2, 2, 2, 0, 0});
    tables.turn[2] = table<i8>({1, 1, 2, 3, 3, 3, 3, 1});
    tables.turn[3] = table<i8>({2, 2, 2, 3, 4, 4, 4, 4});
    tables.turn[4] = table<i8>({3, 3, 3, 3, 4, 5, 5, 5});
    tables.turn[5] = table<i8>({6, 6, 4, 4, 4, 5, 6, 6});
    tables.turn[6] = table<i8>({7, 7, 7, 5, 5, 5, 6, 7});
    tables.turn[7] = table<i8>({0, 0, 0, 0, 6, 6, 6, 7});
    tables.turn[8] = table<i8>({0, 1, -2, 3, -4, 5, -6, 7});
    tables.caste_choices = table<u8>({2, 0, 6, 0, 4, 0, 8, 0});
    tables.mode_choices = table<u8>({2,  0,  4,  0,  1,  0,  7, 0,  12, 0,  6,  0,  0, 10, 0, 20,
                                     0,  70, 20, 10, 0,  30, 0, 0,  5,  20, 30, 30, 0, 0,  0, 10,
                                     60, 20, 0,  0,  10, 20, 0, 50, 0,  0,  0,  0,  0, 60, 0, 0});
    tables.dog_a = table<i8>({3, 4, -3, -4, 0, 0});
    tables.dog_b = table<i8>({-3, 0, 3, 0, 0, 0});
    tables.dog_c = table<i8>({0, 1, 2, 1});
    tables.dog_d = table<i8>({0, 3, 6, 9, 100, 102});
    tables.node_len =
        table<i8>({3, 3, 18, 18, 3, 3, 10, 10, 5, 5, 3, 3, 4, 4, 3, 3, 0, 0, 0, 0, 7, 4});
    tables.kid_f0 = table<u8>({4, 5, 4, 3});
    tables.kid_x0 = table<u8>({135, 141, 147, 153});
    tables.kid_y0 = table<u8>({60, 60, 60, 60});
    tables.kid_f1 = table<u8>({9, 10, 11, 10});
    tables.kid_x1 = table<u8>({150, 144, 138, 132});
    tables.kid_y1 = table<u8>({60, 60, 60, 60});
    tables.kid_f2 = table<u8>({6, 7, 8, 7, 6, 7, 8, 7, 6, 7, 8, 7, 6, 7, 8, 7, 6, 7, 8, 0});
    tables.kid_x2 = table<u8>({154, 150, 147, 143, 140, 136, 133, 129, 126, 122,
                               119, 115, 111, 108, 104, 101, 97,  94,  91,  0});
    tables.kid_y2 = table<u8>(
        {60, 64, 68, 72, 76, 80, 84, 88, 92, 96, 100, 104, 108, 112, 116, 120, 124, 128, 132, 0});
    tables.kid_f3 = table<u8>({0, 1, 2, 1, 0, 1, 2, 1, 0, 1, 2, 1, 0, 1, 2, 1, 0, 1, 2, 0});
    tables.kid_x3 = table<u8>({91,  94,  97,  101, 104, 108, 111, 115, 119, 122,
                               126, 129, 133, 136, 140, 143, 147, 150, 154, 0});
    tables.kid_y3 = table<u8>(
        {132, 128, 124, 120, 116, 112, 108, 104, 100, 96, 92, 88, 84, 80, 76, 72, 68, 64, 60, 0});
    tables.kid_f4 = table<u8>({4, 5, 4, 3});
    tables.kid_x4 = table<u8>({65, 71, 77, 83});
    tables.kid_y4 = table<u8>({130, 130, 130, 130});
    tables.kid_f5 = table<u8>({9, 10, 11, 10});
    tables.kid_x5 = table<u8>({80, 74, 68, 62});
    tables.kid_y5 = table<u8>({130, 130, 130, 130});
    tables.kid_f6 = table<u8>({7, 6, 7, 8, 7, 6, 7, 8, 7, 9, 22, 0});
    tables.kid_x6 = table<u8>({84, 80, 76, 72, 68, 64, 60, 56, 52, 46, 44, 0});
    tables.kid_y6 = table<u8>({134, 138, 142, 146, 150, 154, 158, 162, 166, 166, 166, 0});
    tables.kid_f7 = table<u8>({22, 3, 0, 1, 2, 1, 0, 1, 2, 1, 0, 0});
    tables.kid_x7 = table<u8>({44, 46, 52, 56, 60, 64, 69, 73, 78, 82, 86, 0});
    tables.kid_y7 = table<u8>({166, 166, 166, 162, 158, 154, 150, 146, 142, 138, 134, 0});
    tables.kid_f8 = table<u8>({4, 5, 4, 3, 4, 5});
    tables.kid_x8 = table<u8>({159, 165, 171, 177, 183, 189});
    tables.kid_y8 = table<u8>({60, 60, 60, 60, 60, 60});
    tables.kid_f9 = table<u8>({10, 11, 10, 9, 10, 11});
    tables.kid_x9 = table<u8>({189, 183, 177, 171, 165, 159});
    tables.kid_y9 = table<u8>({60, 60, 60, 60, 60, 60});
    tables.kid_f10 = table<u8>({0, 1, 2, 1});
    tables.kid_x10 = table<u8>({164, 168, 172, 176});
    tables.kid_y10 = table<u8>({56, 52, 48, 44});
    tables.kid_f11 = table<u8>({6, 7, 8, 7});
    tables.kid_x11 = table<u8>({176, 172, 168, 164});
    tables.kid_y11 = table<u8>({44, 48, 52, 56});
    tables.kid_f12 = table<u8>({3, 4, 5, 4, 3, 0});
    tables.kid_x12 = table<u8>({182, 188, 194, 200, 206, 0});
    tables.kid_y12 = table<u8>({44, 44, 44, 44, 44, 0});
    tables.kid_f13 = table<u8>({9, 10, 11, 10, 9, 0});
    tables.kid_x13 = table<u8>({206, 200, 194, 188, 182, 0});
    tables.kid_y13 = table<u8>({44, 44, 44, 44, 44, 0});
    tables.kid_f14 = table<u8>({0, 1, 2, 1});
    tables.kid_x14 = table<u8>({196, 200, 204, 208});
    tables.kid_y14 = table<u8>({56, 52, 48, 44});
    tables.kid_f15 = table<u8>({6, 7, 8, 7});
    tables.kid_x15 = table<u8>({208, 204, 200, 196});
    tables.kid_y15 = table<u8>({44, 48, 52, 56});
    tables.kid_f20 = table<i16>({6, 7, 8, 900, 901, 902, 6, 7});
    tables.kid_x20 = table<u8>({192, 189, 186, 172, 172, 172, 174, 175});
    tables.kid_y20 = table<u8>({60, 64, 68, 73, 73, 73, 93, 99});
    tables.kid_f21 = table<i16>({0, 903, 900, 1, 2});
    tables.kid_x21 = table<u8>({172, 172, 172, 186, 189, 0});
    tables.kid_y21 = table<u8>({93, 73, 73, 68, 64, 0});
    tables.node_next0 =
        table<u8>({10, 30, 6, 1, 3, 31, 32, 5, 14, 2, 33, 1, 34, 33, 34, 20, 0, 0, 0, 0, 38, 14});
    tables.node_next1 =
        table<u8>({8, 30, 6, 10, 3, 31, 32, 3, 14, 1, 33, 2, 34, 11, 34, 20, 0, 0, 0, 0, 38, 14});
    tables.node_next2 =
        table<u8>({2, 30, 5, 8, 6, 31, 32, 3, 20, 10, 12, 8, 15, 12, 13, 9, 0, 0, 0, 0, 38, 14});
    tables.out_f = table<i16>({-1, -1, 200, 20, 201, -1, 0, 0, 7});
    tables.out_x = table<u8>({0, 0, 45, 176, 207, 0, 0, 0, 176, 0});
    tables.out_y = table<u8>({0, 0, 166, 44, 47, 0, 0, 0, 104, 0});
    tables.out_chance = table<u8>({40, 40, 35, 8, 8, 6, 0, 0, 10, 0});
    tables.out_next = table<u8>({0, 4, 7, 12, 15, 14, 0, 0, 38, 0});
    tables.frame_dir = table<u8>({0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3});
    tables.step_anim = table<i8>({0, 1, 2, 1});
    tables.dir_frame = table<i8>({0, 3, 6, 9});
    tables.foot_dx = table<i16>({-10, 25, -10, -33});
    tables.foot_dy = table<i16>({-33, -10, 25, -10});
    tables.kid_dx = table<i8>({0, 1, 0, -1});
    tables.kid_dy = table<i8>({-1, 0, 1, 0});
    tables.patch_x = table<u8>({0, 1, 0, 255, 0, 0});
    tables.patch_y = table<u8>({255, 0, 1, 0, 0, 0});
    tables.search_dirs = table<i8>({0, 1, -1, 2, -2, 3, -3, 4});
    tables.uncarry = table<i8>({0, 2, 2, 2, 4, 2, 6, 6, 8, 6, 10, 11, 12, 13, 14, 15});
    tables.red_hatch_castes = table<i8>({2, 2, 2, 2, 2, 6, 6, 6, 4, 4, 8, 8, 2, 2, 2, 6,
                                         4, 8, 2, 2, 2, 2, 6, 6, 2, 2, 2, 2, 2, 6, 6, 6,
                                         2, 2, 2, 2, 2, 2, 6, 6, 2, 2, 2, 2, 2, 2, 2, 6});
    tables.carrying = table<i16>({0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0});
    tables.combat_level = table<u8>({0, 0, 0, 0, 2, 0, 1, 1, 2, 1, 0, 0, 3, 3, 0, 0});
    tables.combat_odds = table<u8>({5, 2, 7, 3, 8, 5, 9, 4, 3, 1, 5, 2, 7, 6, 8, 5});
    // food_water_counts.c uses unsigned offsets, including 255.
    tables.food_dx = table<u8>({0, 1, 0, 255});
    tables.food_dy = table<u8>({255, 0, 1, 0});
    tables.hole_border = table<u8>({0x19, 0x1a, 0x1c, 0x1f, 0x1e, 0x1d, 0x1b, 0x18});
    // File-local arrays in red_nest.c, world_generation.c, yard_creatures.c and map_patches.c.
    tables.nest_fight_mode = table<u8>({1, 1, 1, 3, 0, 5, 2, 3, 0, 5, 0, 0, 9, 9, 10, 0});
    tables.tutorial_black = table<i8>({
        2, 4, 6, 5, 7, 4, 2, 2, 3, 6, 1, 7, 4, 5, 3,
        1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0});
    tables.tutorial_red = table<i8>({
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 4, 6, 3, 4, 6, 5, 6, 3, 0, 4, 3, 2, 5});
    tables.tutorial_x = table<i8>({
        0, 1, 2, 5, 7, 2, 2, 7, 8, 6, 3, 7, 7, 10, 11,
        6, 8, 10, 11, 9, 10, 11, 9, 10, 11, 9, 10, 10, 10, 11});
    tables.tutorial_y = table<i8>({
        0, 0, 0, 0, 0, 1, 2, 2, 2, 3, 4, 4, 5, 5, 5,
        6, 6, 6, 6, 7, 7, 7, 8, 8, 8, 9, 9, 10, 11, 11});
    tables.lion_ring = table<u8>({1, 2, 4, 7, 6, 5, 3, 0});
    tables.knob = table<u8>({0x40, 0x41, 0x41, 0x41, 0x42, 0x43, 0x4e, 0x4e, 0x4e, 0x44,
                              0x43, 0x4e, 0x4c, 0x4e, 0x44, 0x43, 0x4e, 0x4e, 0x4e, 0x44,
                              0x46, 0x47, 0x47, 0x47, 0x49});
    tables.penny = table<u8>({0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30});
    tables.clip = table<u8>({0x00, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x00});
    tables.plug_v = table<u8>({0x6b, 0x6c, 0x6c, 0x6c, 0x6d, 0x71, 0x78, 0x64, 0x78, 0x72,
                                0x71, 0x79, 0x74, 0x79, 0x72, 0x6e, 0x6f, 0x6f, 0x6f, 0x70});
    tables.plug_h = table<u8>({0x6b, 0x6c, 0x6c, 0x6d, 0x71, 0x76, 0x77, 0x72, 0x71, 0x64,
                                0x64, 0x72, 0x71, 0x76, 0x77, 0x72, 0x6e, 0x6f, 0x6f, 0x70});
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
