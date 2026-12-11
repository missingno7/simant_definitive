#include "simant/creatures.hpp"
#include "simant/life_tiles.hpp"
#include "table.hpp"

namespace simant {

// recon: InitSpider (src/simulation/spider.c)
void init_spider(Game& g) {
    auto& spider = g.creatures.spider;
    spider.burp_count = 10;
    spider.eat_count = 0;
    spider.corpse_base = 0;
    spider.cycle = 0;
    spider.cycle2 = 0;
    spider.revenge = 0;
    spider.direction = 0;
    spider.reverse = 0;
    if (g.type)
        spider.enabled = 1;
    else
        spider.enabled = 0;
    spider.x = 0x400;
    spider.y = 0x200;
    spider.command = spider.mode = 0;
    spider.target = -2;
    spider.target_life = -1;
    spider.user_y = spider.user_x = 64;
}

// recon: InitAntLions (src/simulation/yard_creatures.c)
void init_ant_lions(Game& g, i16 count) {
    i16 i;

    auto& lions = g.creatures.lions;
    lions.end = 0;
    lions.eaten = 0;
    if (count > 10) count = 10;
    for (i = 0; i < count; i++)
        add_rand_ant_lion(g);
    lions.initial = count;
}

// recon: AddRandAntLion (src/simulation/yard_creatures.c)
void add_rand_ant_lion(Game& g) {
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
void add_ant_lion(Game& g, i16 x, i16 y) {
    i16 i;
    constexpr auto ring = table<u8>({1, 2, 4, 7, 6, 5, 3, 0});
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
    if (lions.end < 9) lions.end++;
}

// recon: InitPillar (src/simulation/yard_creatures.c)
void init_pillar(Game& g) {
    i16 i;

    g.creatures.pillar_state = 0;
    g.creatures.pillar_x = 0;
    g.creatures.pillar_y = 0;
    g.creatures.pillar_segment = 0;
    g.creatures.pillar_direction = 0;
    for (i = 0; i < 6; i++)
        g.creatures.pillar_map[i] = 0;
    if (g.surface.terrain_set == 0) init_sow(g);
}

// recon: InitSow (src/simulation/yard_creatures.c)
void init_sow(Game& g) {
    i16 i;
    i16 x;
    i16 y;

    // Slot 0 survives patch changes. With an absorbing or short-period
    // stream the placement loop can repeat forever. Only fault after a
    // full return to the same draw state with no intervening placement.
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
            i--;
            start = g.sim.state();
        } else if (start == g.sim.state()) {
            throw Fault("InitSow: repeated S state with no available placement");
        }
    }
}

}  // namespace simant
