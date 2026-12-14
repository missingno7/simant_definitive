#include "simant/spider.hpp"
#include "simant/black_nest.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/surface_ants.hpp"
#include "simant/world_generation.hpp"

namespace simant {

// recon: InitSpider (src/simulation/spider.c)
void init_spider(Simulation& g) {
    identity::Watch record{g, identity::spider, 0, Cause::none};
    auto& spider = g.creatures.spider;
    identity::remove(g, identity::spider, 0, Cause::generation);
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

// recon: MoveSpider (src/simulation/spider.c)
void move_spider(Simulation& g) {
    identity::Watch record{g, identity::spider, 0, Cause::none};
    auto& spider = g.creatures.spider;
    auto& ants = g.surface.ants;
    auto& p = g.player;
    i16 x;
    i16 y;
    i16 d;
    i16 r;
    // Coordinates are in sixteenths of a tile.
    spider.cycle2 = (spider.cycle2 + 1) & 0x3ff;
    x = spider.x >> 4;
    y = spider.y >> 4;
    if (p.mode == 1 && spider.mode != 2 && spider.mode != 3) {
        if (spider.command == 7) {
            spider.target = spider_found_ant(g);
            if (spider.target != -2) {
                spider.mode = 2;
                if (spider.target >= 0)
                    spider.target_life = ants.type[spider.target];
                else
                    spider.target_life = 0xff;
                return;
            }
        } else if (spider.command == 8)
            spider_scan(g);
        d = i16(u32(get_dis(p.x, p.y, spider.user_x, spider.user_y)));
        if (d < 1) {
            spider.cycle = 2;
            return;
        }
        r = get_best_dir(g, 1, p.x, p.y, spider.user_x, spider.user_y);
        if (r == -1) return;
        if (r == -2) {
            r = get_dir(p.x, p.y, spider.user_x, spider.user_y) - 1;
            if (r < 0) return;
        }
        spider.direction = g.tables.turn[spider.direction][r];
        if (p.command && d > 2) {
            spider.x += 5 * g.tables.spider_x[spider.direction];
            spider.y += 5 * g.tables.spider_y[spider.direction];
            spider.cycle = (spider.cycle + 2) & 0x3ff;
        } else {
            spider.x += g.tables.spider_x[spider.direction];
            spider.y += g.tables.spider_y[spider.direction];
            spider.cycle = (spider.cycle + 1) & 0x3ff;
        }
        p.x = spider.x >> 4;
        p.y = spider.y >> 4;
        return;
    }
    if (!spider.enabled) {
        if (!g.type) return;
        if (g.sim.below(300)) return;
        spider.x = g.sim.below(0x400) + 0x200;
        spider.mode = spider.enabled = 1;
        spider.reverse = 0;
        if (g.sim.below(2)) {
            spider.y = 1;
            spider.direction = 4;
        } else {
            spider.y = 0x3ff;
            spider.direction = 0;
        }
        return;
    }
    if (!(spider.cycle2 & 3) && spider.mode < 5) {
        r = scan_for_ants(g);
        if (r > 8) {
            kill_spider(g);
            if (p.mode != 1) {
                notify(g, Picture{TextKey::spider_killed, PictureKey::none, false}, subject(g, identity::spider), cell_at(1, x, y));
                if (spider.revenge < 5) spider.revenge++;
                if (spider.revenge < 3) return;
                if (spider.revenge >= 5)
                    spider.command = 8;
                else
                    spider.command = 7;
                if (spider.revenge >= 6 && !g.sim.rand2()) {
                    spider.revenge = 0;
                    spider.command = 0;
                }
                return;
            }
            p.mode = 0;
            yellow_death(g, 3);
            return;
        }
        if (r > 4) spider.mode = 4;
    }
    if (spider.mode < 4 && spider.command == 8) spider_scan(g);
    switch (spider.mode.raw()) {
    case 0: // idle
        spider.cycle = 2;
        if (!g.sim.below(150)) spider.mode = 1;
        if ((spider.target = spider_found_ant(g)) != -2) {
            spider.mode = 2;
            if (spider.target >= 0)
                spider.target_life = ants.type[spider.target];
            else
                spider.target_life = 0xff;
            return;
        }
        if (!g.sim.below(30)) spider.direction = g.tables.turn[spider.direction][g.sim.below(8)];
        if (spider.command == 8) spider_scan(g);
        break;
    case 1: // wander
        if (spider.reverse) {
            spider.x -= g.tables.spider_x[spider.direction];
            spider.y -= g.tables.spider_y[spider.direction];
            spider.cycle = (spider.cycle - 1) & 0x3ff;
        } else {
            spider.x += g.tables.spider_x[spider.direction];
            spider.y += g.tables.spider_y[spider.direction];
            spider.cycle = (spider.cycle + 1) & 0x3ff;
        }
        if (!g.sim.below(20)) spider.direction = g.tables.turn[spider.direction][g.sim.below(8)];
        if ((spider.target = spider_found_ant(g)) != -2) {
            spider.mode = 2;
            if (spider.target >= 0)
                spider.target_life = ants.type[spider.target];
            else
                spider.target_life = 0xff;
            return;
        }
        if (!g.sim.below(50)) {
            spider.mode = 0;
            spider.cycle = 2;
        }
        break;
    case 2: // pursue
        if (spider.target >= 0) {
            if ((ants.type[spider.target] ^ spider.target_life) & 0xf0) {
                spider.mode = 0;
                spider.target = -2;
                if (p.mode != 1) return;
                y = spider.y >> 4;
                x = spider.x >> 4;
                spider.user_y = y;
                spider.user_x = x;
                p.x = x;
                p.y = y;
                if (spider.command == 6) spider.command = 0;
                return;
            }
        } else if (p.plane > 1) {
            spider.mode = 0;
            spider.target = -2;
            return;
        }
        if (spider.target < 0)
            d = spider_distance(x, y, p.x, p.y);
        else
            d = spider_distance(x, y, ants.x[spider.target], ants.y[spider.target]);
        if (d > 64 && p.mode != 1) {
            spider.mode = 0;
            spider.target = -2;
            return;
        }
        if (d < 2) {
            spider.mode = 3;
            spider.x = (spider.x & u16{0xfff0}) + 8;
            spider.y = (spider.y & u16{0xfff0}) + 8;
            goto eat;
        }
        if (spider.target < 0)
            d = get_dir(x, y, p.x, p.y);
        else
            d = get_dir(x, y, ants.x[spider.target], ants.y[spider.target]);
        spider.direction = g.tables.turn[spider.direction][d - 1];
        play_sound(g, AudioCue::spider_move);
        if (spider.reverse) {
            spider.x -= 5 * g.tables.spider_x[spider.direction];
            spider.y -= 5 * g.tables.spider_y[spider.direction];
            spider.cycle = (spider.cycle - 2) & 0x3ff;
        } else {
            spider.x += 5 * g.tables.spider_x[spider.direction];
            spider.y += 5 * g.tables.spider_y[spider.direction];
            spider.cycle = (spider.cycle + 2) & 0x3ff;
        }
        if (p.mode == 1) {
            p.x = spider.x >> 4;
            p.y = spider.y >> 4;
        }
        break;
    case 3: // feed
    eat:
        if (p.mode == 1) {
            p.x = spider.x >> 4;
            p.y = spider.y >> 4;
            if (spider.command == 6) spider.command = 0;
        }
        if (spider.target != -2) {
            if (spider.target >= 0) {
                if (!((u8(spider.target_life) ^ ants.type[spider.target]) & 0xf0)) {
                    if (spider.target_life & 0x80) {
                        g.red.eaten++;
                        spider.corpse_base = 4;
                    } else {
                        g.black.eaten++;
                        spider.corpse_base = 0;
                    }
                    surface_destination(g, ants.x[spider.target], ants.y[spider.target]) = 0;
                    clear_surface_slot(g.surface, spider.target);
                    identity::remove(g, identity::surface, spider.target, Cause::predation);
                } else {
                    spider.target = -2;
                    goto done;
                }
            } else {
                move_player_life(g, p.plane, (g.tables.seat_x[spider.direction] + x) & 0x7f,
                                 (g.tables.seat_y[spider.direction] + y) & 0x3f, p.type,
                                 p.direction);
                identity::refresh(g, identity::player, 0, Cause::predation);
                yellow_death(g, 1);
                if (g.pending) {
                    g.pending->x = x;
                    g.pending->y = y;
                    return;
                }
                spider.corpse_base = 0;
            }
            spider.target = -2;
            spider.eat_count = spider.command >= 7 ? i16{11} : i16{50};
        }
        d = (g.tables.seat_x[spider.direction] + x) & 0x7f;
        r = (g.tables.seat_y[spider.direction] + y) & 0x3f;
        if (!g.surface.terrain_set && g.surface.terrain[d][r] < 0x18)
            g.surface.terrain[d][r] = g.sim.rand4() + spider.corpse_base + 0x10;
        if (spider.eat_count > 0) {
            spider.eat_count--;
            if (spider.eat_count % 10 == 0 && g.sim.rand2()) {
                (void)g.sim.rand256(); // Feeding rolls pitch even when effects are muted.
                play_sound(g, AudioCue::eat);
            }
            break;
        }
        // The feeding countdown resets independently of chatter.
        if (--spider.burp_count == 0) {
            spider.burp_count = 10;
            notify(g, SpiderMealCycle{}, subject(g, identity::spider), cell_at(1, x, y));
        }
        dead_ant_here(g, d, r, spider.corpse_base);
    done:
        spider.mode = 0;
        if (p.mode == 1) {
            if (spider.command == 6) spider.command = 0;
            spider.user_x = x;
            spider.user_y = y;
        }
        break;
    case 4: // evade
        spider.direction = g.tables.turn[spider.direction][g.sim.below(8)];
        if (spider.reverse) {
            spider.x -= 5 * g.tables.spider_x[spider.direction];
            spider.y -= 5 * g.tables.spider_y[spider.direction];
            spider.cycle = (spider.cycle - 2) & 0x3ff;
        } else {
            spider.x += 5 * g.tables.spider_x[spider.direction];
            spider.y += 5 * g.tables.spider_y[spider.direction];
            spider.cycle = (spider.cycle + 2) & 0x3ff;
        }
        if (!g.sim.below(50)) {
            spider.mode = 0;
            spider.cycle = 2;
        }
        break;
    case 5: // dying
        if (--spider.death_count == 0) {
            spider.mode = spider.enabled = 0;
            identity::remove(g, identity::spider, 0, Cause::death);
            drop_surface_food(g, x, y);
            drop_surface_food(g, x, y);
            drop_surface_food(g, x, y);
            return;
        }
        if (g.sim.below(1000) < spider.death_count) {
            if (spider.death_count > 400)
                spider.cycle = g.sim.below(3) + 1;
            else
                spider.cycle = g.sim.below(2) + 2;
        }
        break;
    }
    if (!valid_surface(spider.x >> 4, spider.y >> 4)) {
        spider.enabled = 0;
        if (p.mode == 1) {
            p.mode = 0;
            yellow_death(g, 4);
            if (g.pending) return;
        }
    }
    // MoveSpider.invalid-house. The final read can only disable the spider.
    // Skip it if still disabled, and use the new globals after YellowDeath.
    if (spider.enabled && g.surface.terrain_set &&
        g.surface.terrain[spider.x >> 4][spider.y >> 4] > 0x90)
        spider.enabled = 0;
}

// recon: MoveSpider (src/simulation/spider.c)
void finish_spider(Simulation& g, const Pending& wait) {
    // Crowding returns immediately. The other paths finish on the new patch.
    if (wait.decision.cause == DeathCause::spider_overwhelmed) return;
    identity::Watch record{g, identity::spider};
    auto& spider = g.creatures.spider;
    if (wait.decision.cause == DeathCause::spider) {
        spider.corpse_base = 0;
        spider.target = -2;
        spider.eat_count = 50;
        const i16 x = (g.tables.seat_x[spider.direction] + wait.x) & 127;
        const i16 y = (g.tables.seat_y[spider.direction] + wait.y) & 63;
        if (!g.surface.terrain_set && g.surface.terrain[x][y] < 24)
            g.surface.terrain[x][y] = g.sim.rand4() + 16;
        --spider.eat_count;
    }
    if (spider.enabled && g.surface.terrain_set &&
        g.surface.terrain[spider.x >> 4][spider.y >> 4] > 0x90)
        spider.enabled = 0;
}

// recon: ScanForAnts (src/simulation/spider.c)
i16 scan_for_ants(const Simulation& g) {
    auto& spider = g.creatures.spider;
    i16 x;
    i16 y;
    i16 count;
    i16 i;
    i16 j;
    i16 tx;
    i16 ty;
    x = spider.x >> 4;
    y = spider.y >> 4;
    count = 0;
    for (i = -1; i < 3; i++)
        for (j = -1; j < 3; j++) {
            ty = y + j;
            tx = x + i;
            if (tx >= 0 && tx <= 127 && ty >= 0 && ty <= 63 && g.surface.life[tx][ty]) count++;
        }
    return count;
}

// recon: KillSpider (src/simulation/spider.c)
void kill_spider(Simulation& g) {
    identity::Watch record{g, identity::spider, 0, Cause::none};
    auto& spider = g.creatures.spider;
    spider.mode = 5;
    spider.death_count = 500;
    spider.cycle = 0;
}

// recon: SFoundAnt (src/simulation/spider.c)
i16 spider_found_ant(const Simulation& g) {
    auto& spider = g.creatures.spider;
    auto& ants = g.surface.ants;
    auto& p = g.player;
    i16 sx;
    i16 sy;
    i16 x;
    i16 y;
    i16 i;
    i16 life;
    i16 n;
    sx = spider.x >> 4;
    sy = spider.y >> 4;
    x = sx;
    y = sy;
    if (spider.command == 7) {
        for (i = ants.end - 1; i >= 0; i--)
            if (ants.type[i] && u32(get_dis(sx, sy, ants.x[i], ants.y[i])) <= 800) return i;
        if (p.mode == 0 && p.plane == 1 && u32(get_dis(sx, sy, p.x, p.y)) <= 800) return -1;
        return -2;
    }
    for (i = 0; i < 20; i++) {
        y += g.tables.dy[spider.direction];
        x += g.tables.dx[spider.direction];
        if (!valid_surface(x, y)) return -2;
        if (u32(get_dis(sx, sy, x, y)) > 400) return -2;
        life = g.surface.life[x][y];
        if (life) {
            if (is_yellow_ant(life)) return -1;
            if ((n = find_ant_index(g, 1, x, y, life)) >= 0) return n;
        }
    }
    return -2;
}

// recon: SpiderScan (src/simulation/spider.c)
i16 spider_scan(Simulation& g) {
    auto& spider = g.creatures.spider;
    // A dying spider cannot hunt or fire.
    if (spider.mode == 5) return -1;
    i16 dir = ((spider.direction - 2) & 7) << 5;
    i16 sx = spider.x >> 4;
    i16 sy = spider.y >> 4;
    i16 found = -1;
    i16 r;
    [[maybe_unused]] i16 killed = 0;
    i16 pass;
    i16 a;
    i16 x;
    i16 y;
    i16 life;
    for (pass = 0; pass < 2; pass++) {
        for (a = dir - 32; a < dir + 32; a++) {
            r = g.sim.below(12) + 1;
            x = i16(frac_cos(g, a) * i32(r) / i32{32767}) + sx;
            y = i16(frac_sin(g, a) * i32(r) / i32{32767}) + sy;
            if (x >= 0 && x <= 127 && y >= 0 && y <= 63 && (life = g.surface.life[x][y]) != 0 &&
                (found = find_ant_index(g, 1, x, y, life)) >= 0) {
                notify(g, LaserHit{spider.x.raw(), spider.y.raw()},
                       subject(g, identity::surface, found), cell_at(1, x, y));
                if (g.sim.rand4()) {
                    life_destination(g, g.surface.life[x][y]) = 0;
                    clear_surface_slot(g.surface, found);
                    identity::remove(g, identity::surface, found, Cause::predation);
                    dead_ant_here(g, x, y, life & 0x80);
                    killed++;
                }
                return found;
            }
        }
    }
    return found;
}

// recon: SGetDis (src/simulation/spider.c)
i16 spider_distance(i16 x1, i16 y1, i16 x2, i16 y2) {
    i16 dx = y2 - y1;
    i16 dy = x2 - x1;
    if (dy < 0) dy = -dy;
    if (dx < 0) dx = -dx;
    dx += dy;
    return dx;
}

}  // namespace simant
