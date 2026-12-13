#include "simant/yard.hpp"
#include "simant/world_generation.hpp"
#include <algorithm>
#include "simant/ant_lists.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/spider.hpp"
#include "simant/surface_ants.hpp"
#include "simant/yellow_ant.hpp"

namespace simant {

// recon: DoSimYard (src/simulation/yard.c)
void do_sim_yard(Simulation& g, YardInput& input) {
    auto& yard = g.yard;
    g.clocks.yard_cycle++;
    if (g.clocks.yard_cycle >= 0x400) g.clocks.yard_cycle = 0;
    if (yard.node_number < 0x26)
        sim_kid_inside(g, input);
    else
        sim_kid_outside(g, input);
    sim_bird(g);
    sim_cat(g, input);
    if (yard.for_sale == 0) sim_dog(g, input);
    sim_rain(g, input);
    sim_colonies(g, input.samples);
}

// recon: SendBoyMsg (src/simulation/yard.c)
void send_boy_msg(Simulation& g, YardInput& input, i16 message) {
    auto& yard = g.yard;
    // sink: native
    if (g.effects) return effect(g, "SendBoyMsg", {message});
    if (message <= 22) {
        // effect: rule yard-human-message
        yard.boy_message_count = g.animal_time(input.action.time) + i32{300};
        yard.boy_message = 1;
        yard.boy_message_offset = message;
        g.human_message();
    }
}

// recon: SimRain (src/simulation/yard.c)
void sim_rain(Simulation& g, YardInput& input) {
    auto& yard = g.yard;
    if (g.surface.terrain_set != 1) {
        if (yard.rain == 0) {
            if (g.controls.global_key != 0xa8) {
                if (g.runtime.below(32) != 0) return;
                if (g.runtime.below(128) != 0) return;
            }
            yard.rain = 1;
            yard.rain_count = g.sim.below(150) + 150;
            init_water(g);
            send_boy_msg(g, input, 0);
            return;
        }
        if (yard.rain_count > 0) yard.rain_count--;
        if (yard.rain_count < 1) yard.rain = 0;
    }
}

// recon: SimKidOutside (src/simulation/yard.c)
void sim_kid_outside(Simulation& g, YardInput& input) {
    identity::Watch record{g, identity::boy, 0, Cause::none};
    auto& yard = g.yard;
    i16 v;

    if (yard.foot_here != 0 && (g.clocks.yard_cycle & 3) != 0) return;
    if (yard.mowing != 0) {
        if (yard.last_mow_x != yard.boy_patch_x || yard.last_mow_y != yard.boy_patch_y)
            yard.boy_direction = get_mow_dir(g, input, yard.boy_patch_x, yard.boy_patch_y);
    } else if (--yard.boy_turn_count < 0) {
        yard.boy_direction = (g.sim.below(3) + yard.boy_direction - 1) & 3;
        yard.boy_turn_count = 4;
    }
    switch (yard.boy_here.raw()) {
    case 1:
        if (g.sim.below(900) == 0) {
            send_boy_msg(g, input, 1);
            yard.boy_here = 2;
        } else if (g.sim.below(600) == 0 || g.type == game_type::experimental ||
                   g.type == game_type::tutorial) {
            send_boy_msg(g, input, 2);
            yard.boy_here = 5;
        } else {
            // effect: artifact human-text-and-audio
            if (g.sim.below(200) == 0) send_boy_msg(g, input, g.sim.below(8) + 7);
            if (yard.rain != 0) yard.boy_here = 5;
        }
        break;
    case 2:
        if (yard.boy_patch_y < 12)
            yard.boy_direction = 2;
        else if (yard.boy_patch_y > 12)
            yard.boy_direction = 0;
        else if (yard.boy_patch_x > 3)
            yard.boy_direction = 3;
        else {
            yard.boy_here = 3;
            yard.last_mow_x = 3;
            yard.last_mow_y = 13;
            yard.mowing = 1;
            init_grass_map(g);
            yard.boy_direction = 2;
            yard.boy_x = 0x7d;
            yard.boy_y = 0xaa;
        }
        break;
    case 3:
        // effect: artifact human-text-and-audio
        if (g.sim.below(100) == 0) send_boy_msg(g, input, g.sim.below(3) + 3);
        if (g.sim.below(200) == 0) {
            send_boy_msg(g, input, 6);
            yard.boy_here = 4;
        }
        yard.last_mow_x = yard.boy_patch_x;
        yard.last_mow_y = yard.boy_patch_y;
        yard.mowing = 1;
        break;
    case 4:
        if (yard.boy_patch_y < 12)
            yard.boy_direction = 2;
        else if (yard.boy_patch_y > 12)
            yard.boy_direction = 0;
        else if (yard.boy_patch_x > 3)
            yard.boy_direction = 3;
        else {
            yard.boy_here = 5;
            yard.mowing = 0;
        }
        yard.last_mow_x = yard.boy_patch_x;
        yard.last_mow_y = yard.boy_patch_y;
        break;
    case 5:
        if (yard.boy_patch_y < 5)
            yard.boy_direction = 2;
        else if (yard.boy_patch_y > 5)
            yard.boy_direction = 0;
        else if (yard.boy_patch_x > 3)
            yard.boy_direction = 3;
        else
            yard.boy_here = 1;
        break;
    }
    yard.boy_frame =
        g.tables.dir_frame[yard.boy_direction] + g.tables.step_anim[g.clocks.yard_cycle & 3];
    if (yard.mowing != 0) {
        yard.boy_frame += 100;
        yard.boy_x += g.tables.boy_dx[yard.boy_direction];
        yard.boy_y += g.tables.boy_dy[yard.boy_direction];
    } else if (yard.boy_stand_count == 0) {
        if (g.sim.rand32() == 0) yard.boy_stand_count = 20;
        yard.boy_x += g.tables.boy_dx[yard.boy_direction];
        yard.boy_y += g.tables.boy_dy[yard.boy_direction];
    } else {
        yard.boy_stand_count--;
        yard.boy_frame = yard.boy_direction + 20;
    }
    yard.boy_patch_x = (yard.boy_x + yard.boy_y - 200) / 28;
    yard.boy_patch_y = (yard.boy_y - 38) / 10;
    if (yard.boy_patch_y < 0) yard.boy_patch_y = 0;
    if (yard.boy_patch_y > 15) yard.boy_patch_y = 15;
    if (yard.boy_patch_x < 0) yard.boy_patch_x = 0;
    if (yard.boy_patch_x > 11) yard.boy_patch_x = 11;
    if (yard.mowing == 0) {
        if (yard.boy_patch_y < 1)
            yard.boy_direction = 2;
        else if (yard.boy_patch_y > 14)
            yard.boy_direction = 0;
        if (yard.boy_patch_x > 10)
            yard.boy_direction = 3;
        else if (yard.boy_patch_y < 5) {
            if (yard.boy_patch_x < 4) yard.boy_direction = 1;
        } else if (yard.boy_patch_x < 3) {
            yard.boy_direction = 0;
            if (yard.boy_patch_y < 6) {
                if (yard.boy_here == 3)
                    yard.boy_direction = 1;
                else
                    yard.node_number = 21;
            }
        }
    }
    yard.foot_here = 0;
    yard.foot_toggle = !yard.foot_toggle ? i16{1} : i16{0};
    if (yard.boy_patch_y == yard.patch[1] && yard.boy_patch_x == yard.patch[0]) {
        yard.foot_here = 1;
        yard.foot_y = (yard.boy_y - 38) % 10;
        yard.foot_x = (yard.boy_x + yard.boy_y - 200) % 28;
        yard.foot_x = ((yard.foot_x << 2) + 6) & 0x7f;
        yard.foot_y = ((yard.foot_y + 1) * 6) & 0x3f;
        yard.mow_x = yard.foot_x + g.tables.foot_dx[yard.boy_direction & 3];
        yard.mow_y = yard.foot_y + g.tables.foot_dy[yard.boy_direction & 3];
        if (yard.boy_direction & 1) {
            if (yard.foot_toggle != 0)
                yard.foot_y += 6;
            else
                yard.foot_y -= 6;
        } else {
            if (yard.foot_toggle != 0)
                yard.foot_x += 6;
            else
                yard.foot_x -= 6;
        }
        foot_fall(g, yard.foot_x, yard.foot_y, input.action);
        if (yard.mowing != 0) mower_fall(g, yard.mow_x, yard.mow_y, input.action);
    } else if (yard.mowing != 0) {
        if ((v = yard.black[yard.boy_patch_x][yard.boy_patch_y]) != 0) {
            if ((v -= v >> 2) == 0) g.black.colonies_killed++;
            yard.black[yard.boy_patch_x][yard.boy_patch_y] = v;
        }
        if ((v = yard.red[yard.boy_patch_x][yard.boy_patch_y]) != 0) {
            if ((v -= v >> 2) == 0) g.red.colonies_killed++;
            yard.red[yard.boy_patch_x][yard.boy_patch_y] = v;
        }
    }
}

// recon: GetMowDir (src/simulation/yard.c)
i16 get_mow_dir(Simulation& g, YardInput& input, i16 x, i16 y) {
    auto& yard = g.yard;
    i16 i, ny, nx;

    for (i = 3; i >= 0; i--) {
        nx = g.tables.kid_dx[i] + x;
        ny = g.tables.kid_dy[i] + y;
        if (is_valid_yard(nx, ny) && not_mowed(g, nx, ny)) return i;
    }
    if (x > 10) return 0;
    if (y > 14) return 1;
    if (y < 1) {
        send_boy_msg(g, input, 6);
        yard.boy_here = 4;
        return 2;
    }
    return g.clocks.yard_cycle & 3;
}

// recon: NotMowed (src/simulation/yard.c)
i16 not_mowed(Simulation& g, i16 x, i16 y) {
    auto& yard = g.yard;
    i16 bit;

    bit = i16{1} << y;
    if (yard.grass[x] & bit) {
        yard.grass[x] -= bit;
        return 1;
    }
    return 0;
}

// recon: IsValidYard (src/simulation/yard.c)
i16 is_valid_yard(i16 x, i16 y) {
    if (x >= 0 && y >= 0 && x <= 11 && y <= 15) return 1;
    return 0;
}

// recon: InitGrassMap (src/simulation/yard.c)
void init_grass_map(Simulation& g) {
    auto& yard = g.yard;
    i16 i;

    yard.grass[0] = 0;
    yard.grass[1] = 0;
    yard.grass[2] = 0;
    for (i = 3; i < 12; ++i)
        yard.grass[i] = -1;
}

// recon: SimKidInside (src/simulation/yard.c)
void sim_kid_inside(Simulation& g, YardInput& input) {
    identity::Watch record{g, identity::boy, 0, Cause::none};
    auto& yard = g.yard;
    i16 x, y, frame;
    i16 i;

    if (yard.for_sale == 1) return;
    if (yard.node_number < 0 || (yard.node_number >= 22 && yard.node_number < 30))
        // stop: excluded SimKidInside.invalid-node
        throw Fault("SimKidInside.invalid-node: no length for node");
    if (yard.node_number < 30 && g.tables.node_len[yard.node_number] < ++yard.node_count) {
        yard.node_count = 0;
        switch (g.sim.below(3).raw()) {
        case 0:
            frame = g.tables.node_next0[yard.node_number];
            break;
        case 1:
            frame = g.tables.node_next1[yard.node_number];
            break;
        case 2:
            frame = g.tables.node_next2[yard.node_number];
            break;
        default:
            // stop: excluded SimKidInside.invalid-node
            throw Fault("SimKidInside.invalid-node: invalid successor draw");
        }
        yard.node_number = frame;
        switch (frame.raw()) {
        case 6:
            send_boy_msg(g, input, 21);
            break;
        case 7:
            send_boy_msg(g, input, 22);
            break;
        case 14:
            // effect: artifact human-text-and-audio
            send_boy_msg(g, input, g.sim.below(3) + 15);
            break;
        case 16:
            // effect: artifact human-text-and-audio
            send_boy_msg(g, input, g.sim.below(2) + 18);
            break;
        case 33:
            send_boy_msg(g, input, 20);
            break;
        }
    }
    if (yard.node_number < 30) {
        switch (yard.node_number.raw()) {
        case 0:
            frame = g.tables.kid_f0[yard.node_count];
            x = g.tables.kid_x0[yard.node_count];
            y = g.tables.kid_y0[yard.node_count];
            break;
        case 1:
            frame = g.tables.kid_f1[yard.node_count];
            x = g.tables.kid_x1[yard.node_count];
            y = g.tables.kid_y1[yard.node_count];
            break;
        case 2:
            frame = g.tables.kid_f2[yard.node_count];
            x = g.tables.kid_x2[yard.node_count];
            y = g.tables.kid_y2[yard.node_count];
            break;
        case 3:
            frame = g.tables.kid_f3[yard.node_count];
            x = g.tables.kid_x3[yard.node_count];
            y = g.tables.kid_y3[yard.node_count];
            break;
        case 4:
            frame = g.tables.kid_f4[yard.node_count];
            x = g.tables.kid_x4[yard.node_count];
            y = g.tables.kid_y4[yard.node_count];
            break;
        case 5:
            frame = g.tables.kid_f5[yard.node_count];
            x = g.tables.kid_x5[yard.node_count];
            y = g.tables.kid_y5[yard.node_count];
            break;
        case 6:
            frame = g.tables.kid_f6[yard.node_count];
            x = g.tables.kid_x6[yard.node_count];
            y = g.tables.kid_y6[yard.node_count];
            break;
        case 7:
            frame = g.tables.kid_f7[yard.node_count];
            x = g.tables.kid_x7[yard.node_count];
            y = g.tables.kid_y7[yard.node_count];
            break;
        case 8:
            frame = g.tables.kid_f8[yard.node_count];
            x = g.tables.kid_x8[yard.node_count];
            y = g.tables.kid_y8[yard.node_count];
            break;
        case 9:
            frame = g.tables.kid_f9[yard.node_count];
            x = g.tables.kid_x9[yard.node_count];
            y = g.tables.kid_y9[yard.node_count];
            break;
        case 10:
            frame = g.tables.kid_f10[yard.node_count];
            x = g.tables.kid_x10[yard.node_count];
            y = g.tables.kid_y10[yard.node_count];
            break;
        case 11:
            frame = g.tables.kid_f11[yard.node_count];
            x = g.tables.kid_x11[yard.node_count];
            y = g.tables.kid_y11[yard.node_count];
            break;
        case 12:
            frame = g.tables.kid_f12[yard.node_count];
            x = g.tables.kid_x12[yard.node_count];
            y = g.tables.kid_y12[yard.node_count];
            break;
        case 13:
            frame = g.tables.kid_f13[yard.node_count];
            x = g.tables.kid_x13[yard.node_count];
            y = g.tables.kid_y13[yard.node_count];
            break;
        case 14:
            frame = g.tables.kid_f14[yard.node_count];
            x = g.tables.kid_x14[yard.node_count];
            y = g.tables.kid_y14[yard.node_count];
            break;
        case 15:
            frame = g.tables.kid_f15[yard.node_count];
            x = g.tables.kid_x15[yard.node_count];
            y = g.tables.kid_y15[yard.node_count];
            break;
        case 20:
            frame = g.tables.kid_f20[yard.node_count];
            x = g.tables.kid_x20[yard.node_count];
            y = g.tables.kid_y20[yard.node_count];
            break;
        case 21:
            frame = g.tables.kid_f21[yard.node_count];
            x = g.tables.kid_x21[yard.node_count];
            y = g.tables.kid_y21[yard.node_count];
            break;
        default:
            // stop: excluded SimKidInside.invalid-node
            throw Fault("SimKidInside.invalid-node: no frame table for node");
        }
    } else if (yard.node_number < 39) {
        i = yard.node_number - 30;
        frame = g.tables.out_f[i];
        x = g.tables.out_x[i];
        y = g.tables.out_y[i];
        // stop: excluded SimKidInside.invalid-node
        if (!g.tables.out_chance[i]) throw Fault("SimKidInside.invalid-node: zero exit divisor");
        if (g.sim.below(g.tables.out_chance[i]) == 0) {
            yard.node_number = g.tables.out_next[i];
            yard.node_count = 0;
        }
    } else
        // stop: excluded SimKidInside.invalid-node
        throw Fault("SimKidInside.invalid-node: node outside indoor route");
    yard.boy_here = 0;
    if (yard.node_number == 38) yard.boy_here = yard.boy_direction = 1;
    if (yard.node_number == 20 && yard.node_count > 2) yard.boy_here = 1;
    if (yard.node_number == 21 && yard.node_count < 3) yard.boy_here = 1;
    yard.boy_x = x;
    yard.boy_y = y;
    yard.boy_frame = frame;
    // effect: rule human-text-and-audio
    if (g.graphical_yard()) {
        if ((yard.node_count == 3 && yard.node_number == 20 && frame == 900) ||
            (yard.node_count == 1 && yard.node_number == 21 && frame == 903) ||
            (yard.node_count == 6 && yard.node_number == 20 && frame == 6) ||
            (yard.node_count == 3 && yard.node_number == 21 && frame == 1))
            effect(g, "myBeginSound", {0x18, 0, 0});
    }
    yard.boy_patch_y = (yard.boy_y - 38) / 10;
    yard.boy_patch_x = (yard.boy_x + yard.boy_y - 200) / 28;
    yard.foot_here = 0;
    yard.foot_toggle = !yard.foot_toggle ? i16{1} : i16{0};
    i = (yard.patch[0] << 4) + yard.patch[1];
    if (yard.boy_patch_y != yard.patch[1] || yard.patch[0] != yard.boy_patch_x) return;
    if (i == 0 || i == 1 || i == 16 || i == 32) return;
    if (yard.boy_frame >= 0 && yard.boy_frame < 12)
        yard.boy_direction = g.tables.frame_dir[yard.boy_frame];
    else
        yard.boy_direction = 2;
    yard.foot_here = 1;
    yard.foot_y = (yard.boy_y - 38) % 10;
    yard.foot_x = (yard.boy_x + yard.boy_y - 200) % 28;
    yard.foot_x = ((yard.foot_x << 2) + 6) & 0x7f;
    yard.foot_y = ((yard.foot_y + 1) * 6) & 0x3f;
    if (yard.boy_direction & 1) {
        if (yard.foot_toggle != 0)
            yard.foot_y += 6;
        else
            yard.foot_y -= 6;
    } else {
        if (yard.foot_toggle != 0)
            yard.foot_x += 6;
        else
            yard.foot_x -= 6;
    }
    foot_fall(g, yard.foot_x, yard.foot_y, input.action);
    effect(g, "myBeginSound", {9, 0, 0x7e});
    for (x = 0; x < (g.black.adults + g.red.adults) << 3; x++) {
        i = g.sim.rand128();
        frame = g.sim.rand64();
        if (g.surface.life[i][frame] != 0) {
            g.ant_index = find_surface_ant(g, i, frame);
            if (g.ant_index >= 0) {
                dead_ant_here(g, i, frame, g.surface.ants.type[g.ant_index] & 0x80);
                life_destination(g, g.surface.life[i][frame]) = g.surface.ants.type[g.ant_index] = 0;
                identity::remove(g, identity::surface, g.ant_index, Cause::impact);
            }
        }
        if ((g.creatures.spider.x >> 4) == i && (g.creatures.spider.y >> 4) == frame)
            kill_spider(g);
    }
    if (g.type == game_type::full && g.player.plane == 1 && g.sim.rand4() == 0) yellow_death(g, 9, input.action);
}

// recon: SimBird (src/simulation/yard.c)
void sim_bird(Simulation& g) {
    identity::Watch record{g, identity::bird, 0, Cause::none};
    auto& yard = g.yard;
    i16 d;

    if (yard.bird_on != 0) {
        if (yard.bird_on == 1)
            yard.bird_x += 0x10;
        else
            yard.bird_x += 8;
        if (yard.bird_on == 1) {
            d = yard.bird_goal_y - yard.bird_y;
            if (d != 0) {
                if (((d >= 0) ? d : -d) >= 4)
                    yard.bird_y += d > 0 ? i16{4} : i16{-4};
                else
                    yard.bird_y += d > 0 ? i16{1} : i16{-1};
            }
        } else
            yard.bird_y -= 8;
        yard.bird_frame = (yard.bird_frame + 1) & 1;
        if (yard.bird_x < 0 || yard.bird_x > 0x1ff || yard.bird_y < 0 || yard.bird_y > 0xff) {
            yard.bird_on = 0;
            // effect: artifact bird-clock
            yard.bird_delay = g.clocks.iteration + i32{30};
            return;
        }
        if (yard.bird_on != 1) return;
        if (yard.bird_x < yard.bird_goal_x || yard.bird_y < yard.bird_goal_y - 4 ||
            yard.bird_y > yard.bird_goal_y + 4)
            return;
        if (g.black.swarm_count > 0) g.black.swarm_count -= (g.black.swarm_count + 7) >> 3;
        if (g.black.stored_queens > 0) {
            g.black.stored_queens -= (g.black.stored_queens + 7) >> 3;
            g.on_queen_stock();
        }
        if (g.red.swarm_count > 0) g.red.swarm_count -= (g.red.swarm_count + 7) >> 3;
        if (g.red.stored_queens > 0) g.red.stored_queens -= (g.red.stored_queens + 7) >> 3;
        // effect: rule bird-and-dog-audio
        if (g.graphical_yard()) {
            // effect: artifact bird-and-dog-audio
            if (g.sim.rand2() == 0) effect(g, "myBeginSound", {7, 0, 6});
        }
        yard.bird_on = 2;
    } else if (g.clocks.iteration > yard.bird_delay) {
        // effect: artifact bird-clock
        yard.bird_delay = g.clocks.iteration + i32{20};
        // effect: rule bird-clock
        if (yard.patch[0] >= 5 && g.sim.rand2() == 0 &&
            (g.black.swarm_count > 0 || g.red.swarm_count > 0)) {
            yard.bird_goal_x = yard.patch[0] * 0x1c - yard.patch[1] * 10 + 0xb2;
            yard.bird_goal_y = yard.patch[1] * 10 + 0x2e;
            yard.bird_on = 1;
            yard.bird_x = 0;
            yard.bird_y = g.sim.rand64() + 4;
            yard.bird_frame = 0;
        }
    }
}

// recon: SimCat (src/simulation/yard.c)
void sim_cat(Simulation& g, YardInput& input) {
    identity::Watch record{g, identity::cat, 0, Cause::none};
    auto& yard = g.yard;
    i16 newX;
    i16 newY;

    if (yard.cat_on != 0) {
        yard.cat_cycle = (yard.cat_cycle + 1) & 0xfff;
        if (yard.cat_on == 1) {
            newX = yard.cat_x + g.tables.dx[yard.cat_direction] * 4;
            newY = yard.cat_y + g.tables.dy[yard.cat_direction] * 4;
            if (g.sim.rand16() != 0 && newX >= 0xfc && newX <= 0x1ef) {
                yard.cat_x = newX;
                yard.cat_y = newY;
                yard.cat_frame++;
                if (yard.cat_direction == 2) {
                    if (yard.cat_frame >= 3) yard.cat_frame = 1;
                } else {
                    if (yard.cat_frame >= 6) yard.cat_frame = 4;
                }
            } else if (yard.cat_direction == 2) {
                yard.cat_direction = 6;
                yard.cat_frame = 4;
            } else {
                yard.cat_direction = 2;
                yard.cat_frame = 1;
            }
            // effect: artifact cat-view-branch
            if ((g.rules().always_try_meow || g.graphical_yard()) && g.sim.rand64() == 0) {
                effect(g, "myBeginSound", {0xd, 0, 5});
                // effect: rule cat-view-branch
                return;
            }
            // effect: rule cat-view-branch
            if (g.sim.rand16() == 0 && yard.cat_cycle > 100 && yard.dog_direction == 2 &&
                yard.boy_here == 0) {
                yard.cat_on = 2;
                yard.cat_cycle = 0;
                yard.cat_frame = 10;
                return;
            }
            if (yard.cat_cycle > 50) {
                if (u32(get_dis(yard.cat_x, yard.cat_y, yard.dog_x, yard.dog_y)) <= 0x960) {
                    yard.cat_on = 3;
                    yard.cat_frame = 20;
                    if (g.graphical_yard())
                        effect(g, "myBeginSound", {0xe, 0, 5});
                }
            }
        } else if (yard.cat_on == 2) {
            if (++yard.cat_frame >= 13) yard.cat_frame = 11;
            if (++yard.cat_cycle > 30) {
                yard.cat_cycle = 0;
                yard.cat_on = 1;
                yard.cat_frame = (yard.cat_direction == 2) ? i16{0} : i16{3};
            }
        } else {
            if (++yard.cat_frame >= 30) {
                yard.cat_frame = 0;
                yard.cat_on = 0;
                // effect: rule cat-clock
                yard.cat_delay = g.animal_time(input.action.time) + i32{600};
            }
        }
    } else if (g.animal_time(input.action.time) > yard.cat_delay) {
        yard.cat_delay = g.animal_time(input.action.time) + i32{200};
        // effect: rule cat-clock
        if (g.sim.rand16() == 0 || g.controls.global_key == 0x8d) {
            yard.cat_on = 1;
            yard.cat_x = 0xfc;
            yard.cat_y = 0x19;
            yard.cat_direction = 2;
            yard.cat_frame = 0;
            yard.cat_cycle = 0;
        }
    }
}

// recon: SimDog (src/simulation/yard.c)
void sim_dog(Simulation& g, YardInput& input) {
    identity::Watch record{g, identity::dog, 0, Cause::none};
    auto& yard = g.yard;
    if (--yard.dog_turn_count < 0) {
        if (yard.cat_on != 0)
            yard.dog_direction = follow_cat_dir(g);
        else if (yard.node_number < 0x26)
            yard.dog_direction = (g.sim.below(3) + yard.dog_direction - 1) & 3;
        else
            yard.dog_direction = follow_boy_dir(g, input);
        yard.dog_turn_count = 4;
    }
    if (yard.dog_direction == 1 && g.sim.below(10) == 0) {
        yard.dog_direction = g.sim.rand2() + 4;
        yard.dog_turn_count = 6;
    }
    if (yard.dog_direction > 3)
        yard.dog_frame = g.tables.dog_d[yard.dog_direction] + (g.clocks.yard_cycle & 1);
    else
        yard.dog_frame =
            g.tables.dog_d[yard.dog_direction] + g.tables.dog_c[g.clocks.yard_cycle & 3];
    yard.dog_y += g.tables.dog_b[yard.dog_direction];
    yard.dog_patch_y = (yard.dog_y - 38) / 10;
    yard.dog_x += g.tables.dog_a[yard.dog_direction];
    yard.dog_patch_x = (yard.dog_x + yard.dog_y - 200) / 28;
    if (yard.dog_patch_y < 0) yard.dog_patch_y = 0;
    if (yard.dog_patch_y > 15) yard.dog_patch_y = 15;
    if (yard.dog_patch_x < 0) yard.dog_patch_x = 0;
    if (yard.dog_patch_x > 11) yard.dog_patch_x = 11;
    if (yard.dog_patch_y < 1)
        yard.dog_direction = 2;
    else if (yard.dog_patch_y > 14)
        yard.dog_direction = 0;
    if (yard.dog_patch_x > 10)
        yard.dog_direction = 3;
    else if (yard.dog_patch_x < 4)
        yard.dog_direction = 1;
    // effect: artifact bird-and-dog-audio
    if (yard.dog_frame >= 100 && yard.dog_frame <= 103 && g.sim.below(6) == 0)
        make_bark(g, input, g.sim.rand4(), 5);
}

// recon: FollowBoyDir (src/simulation/yard.c)
i16 follow_boy_dir(Simulation& g, YardInput& input) {
    auto& yard = g.yard;
    i16 dy;
    i16 dx;
    i16 ady;
    i16 adx;

    dy = yard.dog_patch_y - yard.boy_patch_y;
    dx = yard.dog_patch_x - yard.boy_patch_x;
    if (dx < 0)
        adx = -dx;
    else
        adx = dx;
    if (dy < 0)
        ady = -dy;
    else
        ady = dy;
    // effect: rule bird-and-dog-audio
    if (adx < 1 && ady < 1 && yard.mowing != 0) make_bark(g, input, 1, 0x7f);
    if (adx < 2 && ady < 2) return g.clocks.yard_cycle & 3;
    if (dy < 0) return 2;
    if (dy > 1) return 0;
    if (dx < 0) return 1;
    if (dx > 1) return 3;
    return g.clocks.yard_cycle & 3;
}

// recon: FollowCatDir (src/simulation/yard.c)
i16 follow_cat_dir(const Simulation& g) {
    const auto& yard = g.yard;
    if (yard.dog_patch_x < 5) return 1;
    if (yard.dog_patch_x > 8) return 3;
    if (yard.dog_patch_y > 0) return 0;
    return g.clocks.yard_cycle & 3;
}

// recon: MakeBark (src/simulation/yard.c)
void make_bark(Simulation& g, YardInput& input, i16 kind, i16 level) {
    // sink: native
    if (!g.effects) effect(g, "MakeBark", {kind, level});
    auto& yard = g.yard;
    // effect: rule bird-and-dog-audio
    if ((g.rules().emit_bark_request || g.graphical_yard()) &&
        g.animal_time(input.action.time) > yard.dog_bark_delay) {
        switch (kind.raw()) {
        case 0:
        case 2: effect(g, "myBeginSound", {0x17, 0, level}); break;
        case 1: effect(g, "myBeginSound", {0x15, 0, level}); break;
        case 3: effect(g, "myBeginSound", {0x16, 0, level}); break;
        }
        const i32 now = g.animal_time(input.action.time);
        // effect: rule bird-and-dog-audio
        yard.dog_bark_delay = now + g.sim.below(30) + 60;
    }
}

// recon: FootFall (src/simulation/yard.c)
void foot_fall(Simulation& g, i16 x, i16 y, StepInput action) {
    auto& yard = g.yard;
    i16 i, j, a, x2, y2;

    effect(g, "myBeginSound", {0x23, 0, 0x14});
    if (yard.boy_direction & 1) {
        x2 = x + 16;
        y2 = y + 6;
    } else {
        x2 = x + 6;
        y2 = y + 16;
    }
    for (i = x; i < x2; i++) {
        for (j = y; j < y2; j++) {
            if (i >= 0 && i <= 127 && j >= 0 && j <= 127 && (!g.rules().clip_footprint || j < 64)) {
                // DOS tests y through 127 but addresses LifeA at 64*i+j.
                // FindInAList and DeadAntHere still take the original
                // coordinates, including when the probe reaches LifeB.
                if ((a = probe_surface_life(g, i, j)) != 0) {
                    if (is_yellow_ant(a) == 0) {
                        a = find_surface_ant(g, i, j);
                        if (a >= 0) {
                            dead_ant_here(g, i, j, g.surface.ants.type[a] & 0x80);
                            clear_surface_slot(g.surface, a);
                            identity::remove(g, identity::surface, a, Cause::impact);
                        }
                    } else
                        yellow_death(g, 5, action);
                }
            }
        }
    }
    if (g.creatures.spider.user_x >= x && g.creatures.spider.user_x < x2 &&
        g.creatures.spider.user_y >= y && g.creatures.spider.user_y < y2) {
        kill_spider(g);
        if (g.player.mode == 1) yellow_death(g, 5, action);
    }
}

// recon: MowerFall (src/simulation/yard.c)
void mower_fall(Simulation& g, i16 /*x*/, i16 /*y*/, StepInput action) {
    i16 i;

    if (g.type == game_type::tutorial) return;
    i = g.surface.ants.end;
    while (i > 0) {
        i--;
        if (g.surface.ants.type[i] != 0 && g.sim.rand4() != 0) {
            surface_destination(g, g.surface.ants.x[i], g.surface.ants.y[i]) = 0;
            clear_surface_slot(g.surface, i);
            identity::remove(g, identity::surface, i, Cause::impact);
        }
    }
    if (g.creatures.spider.enabled != 0 && g.sim.rand4() != 0) kill_spider(g);
    if (g.player.mode <= 1 && g.player.plane == 1 && g.sim.rand4() != 0) yellow_death(g, 6, action);
}

// recon: MaintainSwarm (src/simulation/yard.c)
void maintain_swarm(Simulation& g) {
    i16 n;

    n = g.black.swarm_count;
    if (n > 0) {
        if (n >= 4)
            n = g.black.swarm_count - (g.black.swarm_count >> 2);
        else
            n = g.black.swarm_count - 1;
    }
    if (g.black.stored_queens > n) n = g.black.stored_queens;
    if (n > 50) n = 50;
    g.black.swarm_count = n;

    n = g.red.swarm_count;
    if (n > 0) {
        if (n >= 4)
            n = g.red.swarm_count - (g.red.swarm_count >> 2);
        else
            n = g.red.swarm_count - 1;
    }
    if (g.red.stored_queens > n) n = g.red.stored_queens;
    if (n > 50) n = 50;
    g.red.swarm_count = n;
}

// recon: SimColonies (src/simulation/yard.c)
void sim_colonies(Simulation& g, const YardViewInput* payoff) {
    auto& yard = g.yard;
    i16 patches, b, y, r;
    i16 x;

    if (g.clocks.yard_cycle & 0x1f) return;
    yard.colony_update = 1;
    maintain_swarm(g);
    yard.black_colonies = 0;
    yard.red_colonies = 0;
    yard.house_colonies = 0;
    if (g.black.adults > 0) yard.black_colonies = 1;
    if (g.red.adults > 0) yard.red_colonies = 1;
    r = g.black.adults & 0x3ff;
    if (r > 250) r = 250;
    yard.black[yard.patch[0]][yard.patch[1]] = r;
    r = g.red.adults & 0x3ff;
    if (r > 250) r = 250;
    yard.red[yard.patch[0]][yard.patch[1]] = r;
    for (x = 0; x < 12; x++) {
        for (y = 0; y < 16; y++) {
            if (yard.patch[0] == x && yard.patch[1] == y) continue;
            b = yard.black[x][y];
            r = yard.red[x][y];
            if (b == 0 && r == 0) continue;
            if (g.type == game_type::full)
                if (x < 2 || (x == 3 && y < 5)) yard.house_colonies++;
            patches = get_nearby_patches(g, x, y);
            if (b != 0) {
                yard.black_colonies++;
                if (patches != 0)
                    b += patches;
                else
                    b++;
                if (b <= 0) {
                    g.black.colonies_killed++;
                    yard.black[x][y] = 0;
                } else if (b < 250)
                    yard.black[x][y] = b;
                else {
                    yard.black[x][y] = 250;
                    if (g.sim.below(10) == 0) reproduce(g, x, y, 0);
                }
            }
            if (r != 0) {
                yard.red_colonies++;
                if (patches != 0)
                    r -= patches;
                else
                    r++;
                if (r <= 0) {
                    g.red.colonies_killed++;
                    yard.red[x][y] = 0;
                    if (x == 11) {
                        // This changes the loop counter, including the next visited row.
                        y = 8;
                        yard.red[g.sim.below(6) + 2][0] = 20;
                    }
                } else if (r < 250)
                    yard.red[x][y] = r;
                else {
                    yard.red[x][y] = 250;
                    if (g.sim.below(10) == 0) reproduce(g, x, y, 1);
                }
            }
        }
    }
    if (g.controls.lay_down_queen == 1) {
        g.black.swarm_delay++;
        if (g.black.swarm_delay > g.sim.rand8() + 10) {
            g.black.swarm_delay = 0;
            while (g.black.stored_queens > 0) {
                reproduce(g, yard.patch[0], yard.patch[1], 0);
                g.black.stored_queens--;
            }
        }
    }
    g.red.swarm_delay++;
    if (g.red.swarm_delay > g.sim.rand8() + 10) {
        g.red.swarm_delay = 0;
        while (g.red.stored_queens > 0) {
            reproduce(g, yard.patch[0], yard.patch[1], 1);
            g.red.stored_queens--;
        }
    }
    if (g.type != game_type::full) return;
    if (yard.red_colonies == 0 && g.red.previous_colonies != 0) {
        effect(g, "myBeginSong", {0x4e22, 0x7e});
        g.on_forced_picture(10052);
        if (!yard.for_sale) g.on_forced_picture(10055);
    }
    g.black.previous_colonies = yard.black_colonies;
    g.red.previous_colonies = yard.red_colonies;
    if (yard.for_sale == 0 && yard.house_colonies > 24) {
        yard.for_sale = 1;
        yard.node_number = 0;
        yard.boy_here = 0;
        yard.boy_frame = -1;
        effect(g, "myBeginSong", {0x4e23, 0x7e});
        g.on_forced_picture(10054);
        if (yard.red_colonies) g.on_forced_picture(10053);
    }
    // effect: rule full-game-payoff-view
    if (yard.for_sale != 0 && yard.red_colonies == 0) {
        effect(g, "myBeginSong", {0x4e25, 0x7e});
        g.on_forced_picture(10057);
        g.over = 1;
        g.black_won = 1;
        g.on_payoff(payoff);
        return;
    }
    if (yard.black_colonies < 2 && g.black.castes[5] == 0 && g.black.castes[0] == 0 &&
        g.black.castes[3] == 0 && g.black.castes[4] == 0) {
        g.over = 1;
        g.black_won = 0;
        g.on_forced_picture(10056);
    }
}

// recon: GetNearbyPatches (src/simulation/yard.c)
i16 get_nearby_patches(const Simulation& g, i16 x, i16 y) {
    const auto& yard = g.yard;
    // Unsigned offsets exclude north and west. The final two entries both count self.
    i16 i, count, px, py;

    count = 0;
    for (i = 0; i < 6; i++) {
        px = g.tables.patch_x[i] + x;
        py = g.tables.patch_y[i] + y;
        if (px >= 0 && py >= 0 && px < 12 && py < 16) {
            if (yard.black[px][py] != 0) count += 3;
            if (yard.red[px][py] != 0) count -= 3;
        }
    }
    return count;
}

// recon: Reproduce (src/simulation/yard.c)
void reproduce(Simulation& g, i16 x, i16 y, i16 colony) {
    auto& yard = g.yard;
    i16 nx;
    i16 ny;

    nx = g.sim.signed_min_of_two(4) + x;
    ny = g.sim.signed_min_of_two(4) + y;
    if (nx < 0) nx = 0;
    if (nx > 11) nx = 11;
    if (ny < 0) ny = 0;
    if (ny > 15) ny = 15;
    if (x == nx && y == ny) return;
    if (colony != 0) {
        if (yard.red[nx][ny] == 0) g.red.colonies_started++;
        yard.red[nx][ny]++;
    } else {
        if (yard.black[nx][ny] == 0) g.black.colonies_started++;
        yard.black[nx][ny]++;
    }
}

// recon: StartMigrate (src/simulation/yard.c)
void start_migrate(Simulation& g, i16 x, i16 y) {
    auto& yard = g.yard;
    yard.migrate_y = (y - 0x42) / 10;
    yard.migrate_x = (x + y - 0xee) / 28;
    if (yard.migrate_x < 0 || yard.migrate_y < 0 || yard.migrate_x > 11 || yard.migrate_y > 15)
        yard.migrate_x = -1;
    // DOS still reads column -1. For a valid row this is UnCarryCaste
    // (tables.c, offsets 0x94 and 0xa4 in the same segment).
    if (yard.migrate_y < 0 || yard.migrate_y > 15)
        // stop: excluded StartMigrate.invalid
        throw Fault("StartMigrate.invalid: source row outside the column preceding YMapPopB");
    u8 population;
    if (yard.migrate_x == -1) population = u8(g.tables.uncarry[yard.migrate_y]);
    else population = yard.black[yard.migrate_x][yard.migrate_y];
    if (population == 0) yard.migrate_x = -1;
}

// recon: EndMigrate (src/simulation/yard.c)
void end_migrate(Simulation& g, i16 x, i16 y) {
    auto& yard = g.yard;
    i16 sum, half;
    i16 nx;
    i16 ny;

    if (yard.migrate_x < 0) return;
    ny = (y - 0x42) / 10;
    nx = (x + y - 0xee) / 28;
    if (nx < 0 || ny < 0 || nx > 11 || ny > 15) return;
    half = yard.black[yard.migrate_x][yard.migrate_y] >> 1;
    yard.black[yard.migrate_x][yard.migrate_y] -= half;
    sum = yard.black[nx][ny] + half;
    if (sum < 0xfb)
        yard.black[nx][ny] = sum;
    else
        yard.black[nx][ny] = 0xfa;
}

// recon: YardArea (src/ui/yard_window.c)
bool select_patch(Simulation& g, i16 x, i16 y) {
    if (!is_valid_yard(x, y)) return false;
    g.yard.selected[0] = x;
    g.yard.selected[1] = y;
    return true;
}

// recon: XferPatch (src/ui/view_commands.c)
void transfer_patch(Simulation& g, i16 x, i16 y, YardInput input) {
    auto& yard = g.yard;
    if (!select_patch(g, x, y)) return;
    if (x == yard.patch[0] && yard.patch[1] == y) return;
    auto reject = [&](i16 text) {
        effect(g, "myBeginSound", {1, 0, 0x7e});
        g.on_picture(input.action, 0, text, 1);
    };
    if (g.type != game_type::full) return reject(0x2710);
    if (yard.black_colonies <= 1 && g.black.adults <= 1) return reject(0x2712);
    if (yard.black[x][y] < 1 && (g.player.type != 0x40 || g.player.nest_started != 0))
        return reject(0x2714);

    effect(g, "myBeginSong", {0x2afa, 0x7e});
    yard.patch[0] = x;
    yard.patch[1] = y;
    g.on_transfer(input.samples);
    g.just_transferred = 1;
    g.black.stored_queens = 0;
    g.red.stored_queens = 0;
    g.black.swarm_count = 0;
    g.red.swarm_count = 0;
    g.on_queen_stock();
    g.player.nest_started = 1;
    rand_world(g, yard.seeds[y][x], yard.black[x][y], yard.red[x][y], x, y);
    if (yard.red[x][y] == 0) g.red.health = 0;
    g.on_picture(input.action, 0, (x << 4) + y > 0x24 ? i16{0x2716} : i16{0x2717}, 0);
}

// recon: ProcYardEvent (src/ui/yard_window.c)
i16 mating_flight(Simulation& g) {
    if (g.type != game_type::full) {
        effect(g, "myBeginSound", {1, 0, 0x7e});
        return 15;
    }
    i16 n = g.black.castes[3] + g.black.castes[4];
    if (g.player.type == 0x40 || g.player.type == 0x20) --n;
    if (n <= 0) {
        effect(g, "myBeginSound", {1, 0, 0x7e});
        return 5;
    }
    g.black.fly_away = 200;
    return 6;
}

// recon: ProcYardEvent (src/ui/yard_window.c)
void set_queen_mode(Simulation& g, i16 mode) {
    // stop: invalid
    if (mode != 0 && mode != 1) throw Fault("ProcYardEvent: invalid queen mode");
    g.controls.lay_down_queen = mode;
}

// recon: PlaceQueenInYard (src/ui/view_commands.c)
bool begin_placement(Simulation& g) {
    if (g.black.stored_queens < 1) return false;
    if (g.controls.lay_down_queen == 1) g.controls.lay_down_queen = 0;
    return true;
}

// recon: PlaceQueenInYard (src/ui/view_commands.c)
bool within_queen_range(const Simulation& g, i16 x, i16 y) {
    const auto& patch = g.yard.patch;
    auto bound = [](i16 i, i16 limit) { return std::clamp(i, i16{0}, limit); };
    const i16 left = bound(patch[0] - 3, 11), right = bound(patch[0] + 3, 11);
    const i16 top = bound(patch[1] - 3, 15), bottom = bound(patch[1] + 3, 15);
    return left <= x && x <= right && top <= y && y <= bottom;
}

// recon: PlaceQueenInYard (src/ui/view_commands.c)
bool place_queen(Simulation& g, i16 x, i16 y) {
    if (!begin_placement(g) || !within_queen_range(g, x, y)) return false;
    select_patch(g, x, y);
    effect(g, "myBeginSong", {0x2afb, 0x7e});
    --g.black.stored_queens;
    ++g.yard.black[x][y];
    ++g.black.colonies_started;
    g.yard.colony_update = 1;
    return true;
}

// recon: SpecialXfer (src/ui/yellow_commands.c)
void begin_relocation(Simulation& g, YardViewInput* samples) {
    const auto& patch = g.yard.patch;
    g.yard.black[patch[0]][patch[1]] = 0;
    g.on_patch_lost(samples);
    g.yard.colony_update = 1;
}

// recon: SpecialXfer (src/ui/yellow_commands.c)
i16 relocate(Simulation& g, i16 x, i16 y, YardInput input) {
    if (!is_valid_yard(x, y) || !g.yard.black[x][y]) {
        effect(g, "myBeginSound", {1, 0, 0x7e});
        return is_valid_yard(x, y) ? i16{19} : i16{10};
    }
    effect(g, "myBeginSong", {0x2afb, 0x7e});
    transfer_patch(g, x, y, input);
    return 0;
}

}  // namespace simant
