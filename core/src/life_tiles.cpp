#include "simant/life_tiles.hpp"
#include "simant/digging.hpp"
#include "simant/ant_lists.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/pheromones.hpp"
#include "simant/surface_ants.hpp"
#include "simant/yellow_ant.hpp"

namespace simant {

// recon: DoAntLions (src/simulation/yard_creatures.c)
// recon: FootFall (src/simulation/yard.c)
u8 probe_surface_life(const Simulation& g, i16 x, i16 y) {
    const i16 k = 64 * x + y;
    if (k < 0) return g.red.nest.exits[(4096 + k) >> 6][k & 63];
    if (k >= 8192) return g.black.nest.life[(k - 8192) >> 6][k & 63];
    return g.surface.life[k >> 6][k & 63];
}

// recon: IsValidA (src/simulation/life_tiles.c)
i16 valid_surface(i16 x, i16 y) {
    if (x >= 0 && x <= 127 && y >= 0 && y <= 63) return 1;
    return 0;
}

// recon: IsValidB (src/simulation/life_tiles.c)
i16 valid_nest(i16 x, i16 y) {
    if (x >= 0 && x <= 63 && y >= 0 && y <= 63) return 1;
    return 0;
}

// recon: IsValidLocation (src/simulation/life_tiles.c)
i16 valid_location(i16 plane, i16 x, i16 y) {
    if (plane <= 1)
        return valid_surface(x, y);
    else
        return valid_nest(x, y);
}

// recon: GetMap (src/simulation/life_tiles.c)
i16 get_map(const Simulation& g, i16 plane, i16 x, i16 y) {
    i16 result;

    result = -1;
    if (valid_location(plane, x, y) == 1) {
        switch (plane.raw()) {
        case 0:
        case 1:
            result = g.surface.terrain[x][y];
            break;
        case 2:
            result = g.black.nest.terrain[x][y];
            break;
        case 3:
            result = g.red.nest.terrain[x][y];
            break;
        }
    }
    return result;
}

// recon: GetLife (src/simulation/life_tiles.c)
i16 get_life(const Simulation& g, i16 plane, i16 x, i16 y) {
    i16 result;

    result = -1;
    if (valid_location(plane, x, y) == 1) {
        switch (plane.raw()) {
        case 0:
        case 1:
            result = g.surface.life[x][y];
            break;
        case 2:
            result = g.black.nest.life[x][y];
            break;
        case 3:
            result = g.red.nest.life[x][y];
            break;
        }
        if (result == 0) result = -1;
    }
    return result;
}

// recon: SetMap (src/simulation/life_tiles.c)
void set_map(Simulation& g, i16 plane, i16 x, i16 y, i16 value) {
    if (valid_location(plane, x, y) == 1) {
        switch (plane.raw()) {
        case 0:
        case 1:
            g.surface.terrain[x][y] = value;
            break;
        case 2:
            g.black.nest.terrain[x][y] = value;
            break;
        case 3:
            g.red.nest.terrain[x][y] = value;
            break;
        }
        effect(g, "ZapEuMapAt", {plane, x, y});
    }
}

// recon: IsYellowAnt (src/simulation/life_tiles.c)
i16 is_yellow_ant(i16 value) {
    if (value != 0xff && value != 0xfe) return 0;
    return 1;
}

// recon: IsClearTile (src/simulation/life_tiles.c)
i16 is_clear_tile(const Simulation& g, i16 plane, i16 x, i16 y) {
    i16 result;
    i16 tile;
    i16 life;

    result = 0;
    tile = get_map(g, plane, x, y);
    if (tile >= 0) {
        life = get_life(g, plane, x, y);
        if (life < 0 || is_yellow_ant(life) == 1) {
            if (plane <= 1) {
                if (tile < 16) result = 1;
            } else {
                if (tile < 8) result = 1;
            }
        }
    }
    return result;
}

// recon: IsClear3x3 (src/simulation/life_tiles.c)
i16 is_clear_3x3(const Simulation& g, i16 plane, i16 x, i16 y) {
    i16 index;

    if (is_clear_tile(g, plane, x, y) == 1) {
        for (index = 0; index < 8; ++index) {
            if (!is_clear_tile(g, plane, x + g.tables.dx[index], y + g.tables.dy[index])) return 0;
        }
        return 1;
    }
    return 0;
}

// recon: IsItDirt (src/simulation/food_water_counts.c)
i16 is_dirt(i16 value) {
    if (value >= tile_ids::dirt_first && value <= tile_ids::dirt_last) return 1;
    return 0;
}

// recon: IsThisGrass (src/simulation/life_tiles.c)
i16 is_this_grass(i16 category, i16 tile) {
    if (category < 2) return 0;
    if (tile < tile_ids::grass_first || tile > tile_ids::grass_last) return 0;
    return 1;
}

// recon: IsItDigable (src/simulation/life_tiles.c)
i16 is_diggable(const Simulation& g, i16 plane, i16 x, i16 y) {
    i16 tile;

    if (plane >= 2 && valid_nest(x, y)) {
        tile = get_map(g, plane, x, y);
        if (is_dirt(tile)) return 1;
        if (is_this_grass(plane, tile)) return 1;
    }
    return 0;
}

// recon: SetLife (src/simulation/life_tiles.c)
void set_life(Simulation& g, i16 plane, i16 x, i16 y, i16 value) {
    if (valid_location(plane, x, y) == 1) {
        identity::overwrite(g, plane <= 1 ? identity::surface : plane, x, y);
        switch (plane.raw()) {
        case 0:
        case 1:
            g.surface.life[x][y] = value;
            break;
        case 2:
            g.black.nest.life[x][y] = value;
            if (value > 0 && is_diggable(g, plane, x, y) == 1) {
                dig_my_tile(g, plane, x, y);
                effect(g, "myBeginSound", {19, 0, 0x3f});
            }
            break;
        case 3:
            g.red.nest.life[x][y] = value;
            if (value > 0 && is_diggable(g, plane, x, y) == 1) {
                dig_my_tile(g, plane, x, y);
                effect(g, "myBeginSound", {19, 0, 0x3f});
            }
            break;
        }
        effect(g, "ZapEuMapAt", {plane, x, y});
    }
}

// recon: SetQueenTail (src/simulation/life_tiles.c)
void set_queen_tail(Simulation& g, i16 plane, i16 x, i16 y, i16 dir, i16 value) {
    if (value == 0xff) value = 0xfe;
    set_life(g, plane, x + g.tables.dx[dir ^ 4], y + g.tables.dy[dir ^ 4], value);
}

// recon: SetMyLife (src/simulation/life_tiles.c)
void set_player_life(Simulation& g, i16 plane, i16 x, i16 y, i16 type, i16 dir, i16 life) {
    if (valid_location(plane, x, y) == 1) {
        set_life(g, plane, x, y, life);
        if (type == 0x60) set_queen_tail(g, plane, x, y, dir, life);
        if (life != 0) {
            g.player.x = x;
            g.player.y = y;
            g.player.direction = dir;
            g.player.type = type;
            g.player.plane = plane;
        }
    }
}

// recon: SetMyHealth (src/simulation/life_tiles.c)
void set_player_health(Simulation& g, i16 health) {
    if (!g.controls.never_hungry)
        g.player.health = health;
    else
        g.player.health = 100;
    if (g.player.health > 0) g.player.health_countdown = 0;
    if (g.player.health > 100)
        g.player.health = 100;
    else if (g.player.health < 0)
        g.player.health = 0;
    if (g.player.health > g.player.warn_health && g.player.health >= 10)
        g.player.wants_food = 0;
    else
        g.player.wants_food = 1;
}

// recon: ResetYellowVars (src/ui/yellow_commands.c)
void reset_yellow_vars(Simulation& g, i16 plane, i16 x, i16 y) {
    identity::Watch record{g, identity::player, 0, Cause::none};
    g.player.plane = plane;
    g.player.goal_plane = plane;
    g.player.x = x;
    g.player.last_x = x;
    g.player.goal_x = x;
    g.player.y = y;
    g.player.last_y = y;
    g.player.goal_y = y;
    g.player.command = 0;
    g.player.move = 0;
    g.player.distance = 0;
    g.player.previous_distance = 0;
    g.player.steps = 0;
    g.player.crazy_count = -2;
}

// recon: GetAntIndex (src/simulation/life_tiles.c)
i16 get_ant_index(const Simulation& g, i16 list, i16 index, i16& life, i16& column, i16& attribute,
                  i16& state, i16& direction) {
    auto slot = [&](const auto& ants) -> i16 {
        if (index < 0 || index >= ants.end) return 0;
        life = ants.x[index];
        column = ants.y[index];
        attribute = ants.type[index];
        state = ants.mode[index];
        direction = ants.status[index];
        return 1;
    };
    if (list <= 1) return slot(g.surface.ants);
    if (list == 2) return slot(g.black.nest.ants);
    return slot(g.red.nest.ants);
}

// recon: SetAntIndex (src/simulation/life_tiles.c)
void set_ant_index(Simulation& g, i16 list, i16 index, i16 life, i16 column, i16 attribute, i16 state,
                   i16 direction) {
    auto slot = [&](auto& ants) {
        if (index < 0 || index >= ants.end) return;
        if (list <= 1) g.surface.displaced[index] = {};
        ants.x[index] = life;
        ants.y[index] = column;
        ants.type[index] = attribute;
        ants.mode[index] = state;
        ants.status[index] = direction;
        identity::refresh(g, list <= 1 ? identity::surface : list, index,
                          attribute ? Cause::stale_record : Cause::death);
    };
    if (list <= 1) return slot(g.surface.ants);
    if (list == 2) return slot(g.black.nest.ants);
    return slot(g.red.nest.ants);
}

// recon: FindLifeIndex (src/simulation/life_tiles.c)
i16 find_life_index(const Simulation& g, i16 list, i16 match_life, i16 match_column, i16 low, i16 high,
                    i16 mask) {
    auto search = [&](const auto& ants) {
        i16 i;
        for (i = ants.end - 1; i >= 0; i--) {
            i16 masked = ants.type[i] & mask;
            if (ants.x[i] == match_life && ants.y[i] == match_column && masked >= low &&
                masked <= high)
                break;
        }
        return i;
    };
    if (list <= 1) return search(g.surface.ants);
    if (list == 2) return search(g.black.nest.ants);
    return search(g.red.nest.ants);
}

// recon: FindAntIndex (src/simulation/life_tiles.c)
i16 find_ant_index(const Simulation& g, i16 list, i16 match_life, i16 match_column, i16 attribute) {
    auto search = [&](const auto& ants) {
        i16 i;
        for (i = ants.end - 1; i >= 0; i--) {
            if (ants.x[i] == match_life && ants.y[i] == match_column && ants.type[i] == attribute)
                break;
        }
        return i;
    };
    if (list <= 1) return search(g.surface.ants);
    if (list == 2) return search(g.black.nest.ants);
    return search(g.red.nest.ants);
}

// recon: AddAntToList (src/simulation/life_tiles.c)
i16 add_ant_to_list(Simulation& g, i16 plane, i16 x, i16 y, i16 type, i16 a, i16 b) {
    i16 added;

    added = 0;
    if (plane <= 1) {
        if (g.surface.ants.end < 1000) {
            add_surface_ant(g, x, y, type, a, b);
            added = 1;
        }
    } else if (plane == 2) {
        if (g.black.nest.ants.end < 500) {
            add_nest_ant(g, g.black.nest, x, y, type, a, b);
            added = 1;
        }
    } else if (g.red.nest.ants.end < 500) {
        add_nest_ant(g, g.red.nest, x, y, type, a, b);
        added = 1;
    }
    if (added == 1) set_life(g, plane, x, y, type);
    return added;
}

// recon: IsThisEgg (src/simulation/life_tiles.c)
i16 is_this_egg(u8 value) {
    i16 normalized;
    normalized = value;
    normalized &= 0x7f;
    if (normalized >= 1 && normalized <= 7) return 1;
    return 0;
}

// recon: IsThisPebble (src/simulation/life_tiles.c)
i16 is_this_pebble(i16 plane, i16 tile) {
    if (plane <= 1) {
        if (plane == 1 && tile >= 0x51 && tile <= 0x53) return 1;
        return 0;
    }
    if (tile >= 0x30 && tile <= 0x31) return 1;
    return 0;
}

// recon: IsItNFood (src/simulation/life_tiles.c)
i16 is_nest_food(i16 value) {
    if (value < 0x10 || value > 0x13) return 0;
    return 1;
}

// recon: ClearLife (src/simulation/life_tiles.c)
void clear_life(Simulation& g, i16 plane, i16 x, i16 y, i16 value) {
    if (valid_location(plane, x, y) == 1) {
        if (get_life(g, plane, x, y) == value) set_life(g, plane, x, y, 0);
        effect(g, "ZapEuMapAt", {plane, x, y});
    }
}

// recon: ClearMyLife (src/simulation/life_tiles.c)
void clear_player_life(Simulation& g, i16 plane, i16 x, i16 y, i16 type, i16 dir) {
    clear_life(g, plane, x, y, 0xff);
    if (type == 0x60)
        clear_life(g, plane, x + g.tables.dx[dir ^ 4], y + g.tables.dy[dir ^ 4], 0xfe);
}

// recon: MoveMyLife (src/simulation/life_tiles.c)
void move_player_life(Simulation& g, i16 plane, i16 x, i16 y, i16 type, i16 dir) {
    clear_player_life(g, g.player.plane, g.player.x, g.player.y, g.player.type, g.player.direction);
    if (!plane) plane = 1;
    set_player_life(g, plane, x, y, type, dir, 0xff);
}

// recon: DoEditAndMapUpdateDraw (src/simulation/life_tiles.c)
void edit_and_map_update_draw(Simulation& g, StepTime input) {
    // sink: native
    if (g.effects) return effect(g, "DoEditAndMapUpdateDraw");
    // DoMapUpdateDraw is empty.
    g.on_edit(input);
}

// recon: TargetAnt (src/simulation/life_tiles.c)
void target_ant(Simulation& g) {
    if (g.reject_yellow_command()) return;
    if (g.controls.tool == game_tool::spider_target) {
        end_target_mode(g);
        return;
    }
    g.controls.saved_pause = g.clocks.paused;
    g.controls.tool = game_tool::spider_target;
    pause_game(g, 1);
}

// recon: EndTargetMode (src/simulation/life_tiles.c)
void end_target_mode(Simulation& g) {
    g.controls.tool = game_tool::normal;
    pause_game(g, g.controls.saved_pause);
}

// recon: StartLifeTransfer (src/simulation/life_tiles.c)
void start_life_transfer(Simulation& g) {
    if (g.reject_yellow_command()) return;
    if (g.controls.tool == game_tool::life_transfer) {
        end_life_transfer_mode(g);
        return;
    }
    g.controls.saved_pause = g.clocks.paused;
    g.controls.tool = game_tool::life_transfer;
    pause_game(g, 1);
}

// recon: EndLifeTransferMode (src/simulation/life_tiles.c)
void end_life_transfer_mode(Simulation& g) {
    g.controls.tool = game_tool::normal;
    pause_game(g, g.controls.saved_pause);
}

// recon: ExchangeLives (src/simulation/life_tiles.c)
void exchange_lives(Simulation& g, i16 a, i16 b, i16 c, StepInput input) {
    // effect: rule tutorial-observations
    record_lesson_action(g);
    if (do_life_exchange(g, a, b, c, input.modifiers) == 1) {
        end_life_transfer_mode(g);
        effect(g, "myBeginSound", {15, 0, 0x7e});
        if (g.player.type == 0x60) {
            g.on_edit(input.time);
            trace_effect_wait(g);
            effect(g, "myBeginSong", {0x2afe, 0x7e});
        }
    } else effect(g, "myBeginSound", {1, 0, 0x7e});
}

// recon: DoLifeExchange (src/simulation/life_tiles.c)
i16 do_life_exchange(Simulation& g, i16 plane, i16 x, i16 y, std::optional<u8> modifiers) {
    i16 new_life;
    i16 t;
    i16 index;
    i16 caste;
    i16 x2;
    i16 y2;
    i16 index2;
    i16 egg;
    i16 life;
    i16 direction;
    i16 state;
    i16 attribute;
    i16 column;
    i16 life_field;
    i16 u;

    identity::Tag selected;
    const auto row = plane <= 1 ? identity::surface : plane;
    auto failed = [&]() {
        identity::retire(g, selected, Cause::capacity);
        return i16{0};
    };
    auto override_allowed = [&] {
        return !g.rules().restrict_exchange && (keyboard_flags(modifiers) & 8) &&
               (keyboard_flags(modifiers) & 3);
    };
    life = get_life(g, plane, x, y);
    if (life <= 0) {
        if (plane != 1) return 0;
        if (u32(get_dis(x * 16 + 8, y * 16 + 8, g.creatures.spider.x, g.creatures.spider.y)) >=
            0x200)
            return 0;
        if (g.rules().keep_controlled_spider && g.player.mode == 1) return 1;
        new_life = (g.player.type & 0x78) >> 3;
        egg = 0;
        if (g.player.type & 8) {
            if (new_life == 5 || new_life == 9)
                new_life = g.tables.uncarry[new_life];
            else if (new_life == 1)
                egg = g.player.egg_carried;
        }
        life = (g.player.color & 0x80) | g.player.direction | (new_life << 3);
        if (g.player.type == 0x60)
            t = 9;
        else
            t = 0;
        identity::outgoing(g);
        if (!add_ant_to_list(g, g.player.plane, g.player.x, g.player.y, life, t, egg)) return 0;
        if (g.player.type == 0x60) {
            if (!add_ant_to_list(g, g.player.plane,
                                 g.player.x + g.tables.dx[g.player.direction ^ 4],
                                 g.player.y + g.tables.dy[g.player.direction ^ 4], life + 8, t, 0))
                return 0;
            identity::released_queen(g);
        }
        set_player_life(g, g.player.plane, g.player.x, g.player.y, g.player.type,
                        g.player.direction, 0);
        g.creatures.spider.target = -2;
        g.creatures.spider.user_x = g.creatures.spider.x >> 4;
        g.creatures.spider.user_y = g.creatures.spider.y >> 4;
        g.player.mode = 1;
        g.creatures.spider.mode = 0;
        g.creatures.spider.command = 0;
        g.player.color = 0;
        identity::refresh(g, identity::spider, 0, Cause::exchange);
        reset_yellow_vars(g, plane, g.creatures.spider.user_x, g.creatures.spider.user_y);
        set_player_health(g, 100);
        return 1;
    }
    if (is_player_at(g, plane, x, y) || is_yellow_ant(life)) return 1;
    caste = (life & 0x78) >> 3;
    if (caste == 0xc) {
        x2 = x + g.tables.dx[(life ^ 4) & 7];
        y2 = y + g.tables.dy[(life ^ 4) & 7];
        new_life = get_life(g, plane, x2, y2);
    } else if (caste == 0xd) {
        x2 = x;
        y2 = y;
        new_life = life;
        x += g.tables.dx[life & 7];
        y += g.tables.dy[life & 7];
        life = get_life(g, plane, x, y);
        caste = 0xc;
    }
    index = find_ant_index(g, plane, x, y, life);
    if (caste == 0xc) index2 = find_ant_index(g, plane, x2, y2, new_life);
    if (index < 0) return 0;
    if (g.player.mode == 0) {
        i16 c;

        u = (g.player.type & 0x78) >> 3;
        egg = 0;
        if (g.player.type & 8) {
            if (u == 5 || u == 9)
                u = g.tables.uncarry[u];
            else if (u == 1)
                egg = g.player.egg_carried;
        }
        new_life = (u << 3) | g.player.direction | (life & 0x80);
        if (life & 0x80) {
            if (!override_allowed()) return 0;
        }
        c = (life & 0x78) >> 3;
        if (c <= 0 || c > 0xd || c == 0xa || c == 0xb) {
            if (!override_allowed() || !g.controls.special_actions) return 0;
        }
        if (c == 5 || c == 9)
            life = (g.tables.uncarry[(life & 0x78) >> 3] << 3) | (life & 7);
        else if (c == 1) {
            get_ant_index(g, plane, index, life_field, column, attribute, state, direction);
            g.player.egg_carried = direction;
        }
        t = (g.player.type == 0x60) ? i16{9} : i16{0};
        effect(g, "ZapEuMapAt", {g.player.plane, g.player.x, g.player.y});
        if (t)
            effect(g, "ZapEuMapAt", {g.player.plane, g.player.x + g.tables.dx[g.player.direction ^ 4],
                                     g.player.y + g.tables.dy[g.player.direction ^ 4]});
        effect(g, "ZapEuMapAt", {plane, x, y});
        if (caste == 0xc) effect(g, "ZapEuMapAt", {plane, x2, y2});
        selected = identity::take(g, row, index);
        set_ant_index(g, plane, index, 0, 0, 0, 0, 0);
        if (caste == 0xc) set_ant_index(g, plane, index2, 0, 0, 0, 0, 0);
        identity::outgoing(g);
        if (!add_ant_to_list(g, g.player.plane, g.player.x, g.player.y, new_life, t, egg)) return failed();
        if (g.player.type == 0x60) {
            if (!add_ant_to_list(
                    g, g.player.plane, g.player.x + g.tables.dx[g.player.direction ^ 4],
                    g.player.y + g.tables.dy[g.player.direction ^ 4], new_life + 8, t, 0))
                return failed();
            identity::released_queen(g);
        }
    } else {
        i16 c;

        if (life & 0x80) {
            if (!override_allowed()) return 0;
        }
        c = (life & 0x78) >> 3;
        if (c <= 0 || c > 0xd || c == 0xa || c == 0xb) {
            if (!override_allowed() || !g.controls.special_actions) return 0;
        }
        if (c == 5 || c == 9)
            life = (g.tables.uncarry[(life & 0x78) >> 3] << 3) | (life & 7);
        else if (c == 1) {
            get_ant_index(g, plane, index, life_field, column, attribute, state, direction);
            g.player.egg_carried = direction;
        }
        selected = identity::take(g, row, index);
        set_ant_index(g, plane, index, 0, 0, 0, 0, 0);
        if (caste == 0xc) set_ant_index(g, plane, index2, 0, 0, 0, 0, 0);
    }
    g.player.color = life & 0x80;
    g.player.sprite_base = 0;
    g.player.mode = 0;
    g.creatures.spider.command = 0;
    set_player_health(g, 100);
    set_player_life(g, plane, x, y, life & 0x78, life & 7, 0xff);
    if (g.player.type < 8) g.player.egg = g.player.direction;
    identity::control(g, selected, Cause::exchange);
    return 1;
}

// recon: DropMyEgg (src/simulation/life_tiles.c)
i16 drop_player_egg(Simulation& g, i16 plane, i16 x, i16 y, i16 tx, i16 ty, std::optional<u8> modifiers) {
    identity::Watch record{g, identity::player, 0, Cause::none};
    i16 i;
    i16 done;
    i16 dir;
    i16 ny;
    i16 nx;
    i16 d;

    if (g.player.type != 8) return 0;
    done = 0;
    dir = get_dir(x, y, tx, ty);
    if (dir > 0)
        dir--;
    else
        dir = g.player.direction;
    for (i = 0; !done; i++) {
        if (i >= 8) break;
        d = (g.tables.search_dirs[i] + dir) & 7;
        nx = x + g.tables.dx[d];
        ny = y + g.tables.dy[d];
        if (valid_location(plane, nx, ny)) {
            if (get_life(g, plane, nx, ny) < 0) {
                if (is_clear_tile(g, plane, nx, ny) || get_map(g, plane, nx, ny) == 0x38) done = 1;
            }
        }
    }
    if (!done) {
        d = dir;
        nx = x;
        ny = y;
        if (valid_location(plane, nx, ny)) {
            if (is_clear_tile(g, plane, nx, ny) || get_map(g, plane, nx, ny) == 0x38) done = 1;
        }
    }
    if (done) {
        identity::drop(g, identity::player, 0);
        done = add_ant_to_list(g, plane, nx, ny, g.player.egg_carried, 8, 0);
        if (!done) identity::keep_load(g);
    }
    if (done) {
        g.player.direction = d;
        if (g.rules().consume_drop || !((keyboard_flags(modifiers) & 3) && (keyboard_flags(modifiers) & 8))) {
            g.player.type = 0x10;
            g.player.egg_carried = 0xfd;
        }
        set_player_life(g, g.player.plane, g.player.x, g.player.y, g.player.type,
                        g.player.direction, 0xff);
        effect(g, "myBeginSound", {28, 0, 0x7e});
    }
    return done;
}

// recon: PickupMyRock (src/simulation/life_tiles.c)
i16 pickup_player_rock(Simulation& g, i16 plane, i16 x, i16 y) {
    identity::Watch record{g, identity::player, 0, Cause::none};
    i16 tile;
    i16 done;

    if (g.player.type != 0x10 && g.player.type != 0x30) return 0;
    done = 0;
    tile = get_map(g, plane, x, y);
    if (plane <= 1) {
        if (is_this_pebble(plane, tile)) {
            if (x < 0x40) {
                if (g.black.nest.holes[y] == x) {
                    g.black.nest.terrain[y][0] = 0x18;
                    done = 1;
                }
            } else if (g.red.nest.holes[y] == x) {
                g.red.nest.terrain[y][0] = 0x18;
                done = 1;
            }
            if (done) {
                if (g.surface.terrain_set == 0)
                    g.surface.terrain[x][y] = 0x50;
                else
                    g.surface.terrain[x][y] = g.sim.below(7) + 0x59;
            } else {
                if (g.surface.terrain_set == 0)
                    g.surface.terrain[x][y] = g.sim.rand16();
                else
                    g.surface.terrain[x][y] = 0;
                done = 1;
            }
        }
    } else if (tile == 0x30) {
        set_map(g, plane, x, y, g.sim.rand8());
        done = 1;
    } else if (tile == 0x31) {
        if (plane == 2) {
            g.black.nest.terrain[x][y] = 0x18;
            g.surface.terrain[g.black.nest.holes[x]][x] = 0x50;
        } else {
            g.red.nest.terrain[x][y] = 0x18;
            g.surface.terrain[g.red.nest.holes[x]][x] = 0x50;
        }
        done = 1;
    }
    if (done) {
        if (g.player.type == 0x10)
            g.player.type = 0x28;
        else
            g.player.type = 0x48;
        effect(g, "myBeginSound", {30, 0, 0x7e});
    }
    return done;
}

// recon: FindEggAt (src/simulation/life_tiles.c)
i16 find_egg_at(const Simulation& g, i16& index, i16 plane, i16 x, i16 y) {
    i16 i;
    i16 life;
    i16 direction;
    i16 state;
    i16 column;
    i16 life_field;

    life = get_life(g, plane, x, y);
    if (is_this_egg(life) && !is_yellow_ant(life)) {
        index = find_ant_index(g, plane, x, y, life);
        return life;
    }
    i = find_life_index(g, plane, x, y, 1, 7, 0x7f);
    if (i >= 0) {
        get_ant_index(g, plane, i, life_field, column, life, state, direction);
        index = i;
        return life;
    }
    index = -1;
    return -1;
}

// recon: FindLifeAt (src/simulation/life_tiles.c)
i16 find_life_at(const Simulation& g, i16& index, i16 plane, i16 x, i16 y) {
    i16 i;
    i16 life;
    i16 direction;
    i16 state;
    i16 column;
    i16 life_field;

    life = get_life(g, plane, x, y);
    if (life >= 0 && !is_yellow_ant(life)) {
        index = find_ant_index(g, plane, x, y, life);
        return life;
    }
    i = find_life_index(g, plane, x, y, 1, 0x7f, 0x7f);
    if (i >= 0) {
        get_ant_index(g, plane, i, life_field, column, life, state, direction);
        index = i;
        return life;
    }
    index = -1;
    return -1;
}

// recon: EatMyFood (src/simulation/life_tiles.c)
void eat_player_food(Simulation& g, i16 kind, StepInput input) {
    auto message = [&](i16 index, i16 duration) {
        g.on_prompt(index, duration, input.time);
    };
    switch (kind.raw()) {
    case 0:
        effect(g, "myBeginSound", {44, 0, 0x7e});
        g.on_default_prompt();
        break;
    case 1:
        g.on_eating(input);
        g.clear_message_delay();
        message(11, 120);
        break;
    case 2:
        message(12, 120);
        break;
    case 3:
        effect(g, "myBeginSound", {44, 0, 0x7e});
        trace_effect_wait(g);
        effect(g, "myBeginSound", {10, 0, 0x7e});
        g.clear_message_delay();
        message(13, 180);
        break;
    }
    if (kind != 2) {
        if (g.player.health + 100 > 100 && kind != 1 && g.black.adults - 1 > 0) {
            g.black.health += g.player.health / (g.black.adults - 1);
            if (g.black.health > 100) g.black.health = 100;
        }
        set_player_health(g, 100);
    } else if (g.player.health > 10)
        set_player_health(g, g.player.health - 10);
}

// recon: PickupMyEgg (src/simulation/life_tiles.c)
i16 pickup_player_egg(Simulation& g, i16 plane, i16 x, i16 y) {
    identity::Watch record{g, identity::player, 0, Cause::none};
    i16 egg;
    i16 index;

    if (g.player.type == 0x10 || g.player.health < 10) {
        g.player.egg_carried = 0xfd;
        identity::discard(g, identity::player, 0);
        egg = find_egg_at(g, index, plane, x, y);
        if (egg >= 0) {
            const auto row = plane <= 1 ? identity::surface : plane;
            if (g.player.health >= 10) identity::pickup(g, row, index, identity::player, 0);
            else identity::remove(g, row, index, Cause::predation);
            set_ant_index(g, plane, index, 0, 0, 0, 0, 0);
            if (x != g.player.x || y != g.player.y) set_life(g, plane, x, y, 0);
            if (g.player.health >= 10) {
                effect(g, "myBeginSound", {28, 0, 0x7e});
                g.player.egg_carried = egg;
                g.player.type = 8;
            } else
                g.player.food_kind = 3;
            return 1;
        }
    }
    return 0;
}

// recon: TileCanBeMovedOn (src/simulation/life_tiles.c)
i16 tile_can_be_moved_on(const Simulation& g, i16 plane, i16 x, i16 y, i16 from_plane, i16 from_x,
                         i16 from_y, i16 digging) {
    i16 dig;
    i16 ok;
    i16 tile;

    if (plane <= 1) {
        if (x >= 0 && x <= 127 && y >= 0 && y <= 63) {
            dig = g.surface.terrain[x][y];
            if (!g.surface.terrain_set)
                ok = dig <= 0x53 ? i16{1} : i16{0};
            else
                ok = dig <= 0x90 ? i16{1} : i16{0};
        } else
            ok = 0;
    } else if (x >= 0 && x <= 63 && y >= 0 && y <= 63) {
        if (plane == 2)
            tile = g.black.nest.terrain[x][y];
        else
            tile = g.red.nest.terrain[x][y];
        if (tile <= 0x18 || (tile >= 0x30 && tile <= 0x31)) {
            ok = 1;
            dig = 0;
        } else if (digging && ((tile >= 0x20 && tile <= 0x2e) || (tile >= 0x1c && tile <= 0x1f))) {
            ok = 1;
            dig = 1;
        } else
            ok = 0;
        if (ok && y <= 1 && from_plane == plane) {
            if (!digging) {
                if (y == 0) {
                    if (from_x != x || from_y != y) ok = 0;
                } else if (from_x != x && !from_y)
                    ok = 0;
            } else if (dig) {
                if (from_x != x)
                    ok = 0;
                else if (y == 0) {
                    if (plane == 2)
                        tile = g.black.nest.terrain[x][y + 1];
                    else
                        tile = g.red.nest.terrain[x][y + 1];
                    if (tile >= 0x20 && tile <= 0x2e) ok = 0;
                }
            } else if (y == 0 && (from_x != x || from_y != y))
                ok = 0;
        }
    } else
        ok = 0;
    return ok;
}

// recon: IsNotBarrier (src/simulation/life_tiles.c)
i16 is_not_barrier(const Simulation& g, i16 x) {
    if (!g.surface.terrain_set) return x <= 0x50 ? i16{1} : i16{0};
    return x <= 0x5f ? i16{1} : i16{0};
}

// recon: IsNotObstacle (src/simulation/life_tiles.c)
i16 is_not_obstacle(const Simulation& g, i16 plane, i16 x, i16 y) {
    i16 tile;
    i16 ok;

    tile = get_map(g, plane, x, y);
    if (tile < 0)
        ok = 0;
    else if (plane <= 1) {
        if (!g.surface.terrain_set)
            ok = tile <= 0x53 ? i16{1} : i16{0};
        else
            ok = is_not_barrier(g, tile);
    } else if (tile <= 0x18 || is_this_pebble(plane, tile))
        ok = 1;
    else
        ok = 0;
    return ok;
}

// recon: IsItYellow (src/simulation/life_tiles.c)
i16 is_player_at(const Simulation& g, i16 plane, i16 x, i16 y) {
    i16 life;

    if (!is_same_plane(g, plane)) return 0;
    if (g.rules().bound_player_probe && (plane == 2 || plane == 3) && !valid_nest(x, y)) return 0;
    if (g.player.mode == 1) {
        if (plane > 1) return 0;
        if (u32(get_dis(x * 16 + 8, y * 16 + 8, g.creatures.spider.x, g.creatures.spider.y)) <
            0x200)
            return 1;
        return 0;
    }
    switch (plane.raw()) {
    case 0:
    case 1:
        life = surface_life_byte(g, x, y);
        break;
    case 2:
        life = nest_life_byte(g, Side::black, x, y);
        break;
    case 3:
        life = nest_life_byte(g, Side::red, x, y);
        break;
    default:
        // stop: excluded IsItYellow.invalid-plane
        throw Fault("IsItYellow.invalid-plane: unsupported plane");
    }
    return is_yellow_ant(life);
}

// recon: IsLessThanHole (src/simulation/life_tiles.c)
i16 is_less_than_hole(const Simulation& g, i16 x) {
    if (!g.surface.terrain_set) return x < 0x50 ? i16{1} : i16{0};
    return x < 0x59 ? i16{1} : i16{0};
}

// recon: IsSamePlane (src/simulation/life_tiles.c)
i16 is_same_plane(const Simulation& g, i16 plane) {
    if (!plane) plane = 1;
    if (g.player.plane == plane) return 1;
    return 0;
}

// recon: IsThisFood (src/simulation/life_tiles.c)
i16 is_this_food(const Simulation& g, i16 category, i16 tile) {
    if (category <= 1) return is_surface_food(g, tile);
    return is_nest_food(tile);
}

// recon: IsItFoodAt (src/simulation/life_tiles.c)
i16 is_food_at(const Simulation& g, i16 plane, i16 x, i16 y) {
    i16 tile;

    tile = get_map(g, plane, x, y);
    if (tile < 0) return 0;
    if (plane <= 1) return is_surface_food(g, tile);
    return is_nest_food(tile);
}

// recon: DropMyFood (src/simulation/life_tiles.c)
i16 drop_player_food(Simulation& g, i16 plane, i16 x, i16 y, i16 tx, i16 ty, std::optional<u8> modifiers) {
    identity::Watch record{g, identity::player, 0, Cause::none};
    i16 i;
    i16 dir;
    i16 done;
    i16 tile;
    i16 nx;
    i16 ny;
    i16 d;

    if (g.player.type != 0x18 && g.player.type != 0x38) return 0;
    done = 0;
    dir = get_dir(x, y, tx, ty);
    if (dir > 0)
        dir--;
    else
        dir = g.player.direction;
    for (i = 0; !done; i++) {
        if (i >= 8) break;
        d = (g.tables.search_dirs[i] + dir) & 7;
        nx = x + g.tables.dx[d];
        ny = y + g.tables.dy[d];
        if (valid_location(plane, nx, ny)) {
            if (get_life(g, plane, nx, ny) < 0) {
                tile = get_map(g, plane, nx, ny);
                if (is_this_food(g, plane, tile) && (tile & 3) < 3) {
                    tile++;
                    done = 1;
                } else if (is_clear_tile(g, plane, nx, ny) || tile == 0x38) {
                    tile = 0x10;
                    done = 1;
                }
            }
        }
    }
    if (!done) {
        d = dir;
        nx = x;
        ny = y;
        if (valid_location(plane, nx, ny)) {
            tile = get_map(g, plane, nx, ny);
            if (is_this_food(g, plane, tile) && (tile & 3) < 3) {
                tile++;
                done = 1;
            } else if (is_clear_tile(g, plane, nx, ny) || tile == 0x38) {
                tile = 0x10;
                done = 1;
            }
        }
    }
    if (done) {
        g.player.direction = d;
        if (plane <= 1)
            drop_surface_food(g, nx, ny);
        else {
            set_map(g, plane, nx, ny, tile);
            if (plane == 2)
                g.black.food++;
            else
                g.red.food++;
        }
        if (g.rules().consume_drop || !((keyboard_flags(modifiers) & 3) && (keyboard_flags(modifiers) & 8)))
            g.player.type &= 0xf7;
        effect(g, "myBeginSound", {29, 0, 0x7e});
    }
    return done;
}

// recon: DropPebble (src/simulation/life_tiles.c)
void drop_pebble(Simulation& g, i16 plane, i16 x, i16 y) {
    i16 tile;

    if (plane <= 1) {
        if (is_hole_at(g, plane, x, y)) {
            if (x < 0x40 && g.black.nest.holes[y] == x)
                g.black.nest.terrain[y][0] = 0x31;
            else if (g.red.nest.holes[y] == x)
                g.red.nest.terrain[y][0] = 0x31;
        }
        tile = 0x51;
    } else if (is_hole_at(g, plane, x, y)) {
        g.surface.terrain[plane == 2 ? g.black.nest.holes[x] : g.red.nest.holes[x]][x] = 0x51;
        tile = 0x31;
    } else
        tile = 0x30;
    set_map(g, plane, x, y, tile);
}

// recon: DropMyRock (src/simulation/life_tiles.c)
i16 drop_player_rock(Simulation& g, i16 plane, i16 x, i16 y, i16 tx, i16 ty, std::optional<u8> modifiers) {
    identity::Watch record{g, identity::player, 0, Cause::none};
    i16 tile;
    i16 i;
    i16 dir;
    i16 done;
    i16 ny;
    i16 nx;
    i16 d;

    if (g.player.type != 0x28 && g.player.type != 0x48) return 0;
    done = 0;
    dir = get_dir(x, y, tx, ty);
    if (dir > 0)
        dir--;
    else
        dir = g.player.direction;
    for (i = 0; !done; i++) {
        if (i >= 8) break;
        d = (g.tables.search_dirs[i] + dir) & 7;
        nx = x + g.tables.dx[d];
        ny = y + g.tables.dy[d];
        if (valid_location(plane, nx, ny)) {
            if (get_life(g, plane, nx, ny) < 0) {
                if (is_clear_tile(g, plane, nx, ny))
                    done = 1;
                else {
                    tile = get_map(g, plane, nx, ny);
                    if (!is_this_food(g, plane, tile) && !is_this_pebble(plane, tile) &&
                        (is_hole_at(g, plane, nx, ny) || tile == 0x38))
                        done = 1;
                }
            }
        }
    }
    if (!done) {
        d = dir;
        nx = x;
        ny = y;
        if (valid_location(plane, nx, ny)) {
            if (is_clear_tile(g, plane, nx, ny))
                done = 1;
            else {
                tile = get_map(g, plane, nx, ny);
                if (!is_this_food(g, plane, tile) && !is_this_pebble(plane, tile) &&
                    (is_hole_at(g, plane, nx, ny) || tile == 0x38))
                    done = 1;
            }
        }
    }
    if (done) {
        g.player.direction = d;
        drop_pebble(g, plane, nx, ny);
        if (g.rules().consume_drop || !((keyboard_flags(modifiers) & 3) && (keyboard_flags(modifiers) & 8))) {
            if (g.player.type == 0x28 || g.player.type == 0x48) g.player.type -= 0x18;
        }
        effect(g, "myBeginSound", {30, 0, 0x7e});
    }
    return done;
}

// recon: PickupMyFood (src/simulation/life_tiles.c)
i16 pickup_player_food(Simulation& g, i16 plane, i16 x, i16 y) {
    identity::Watch record{g, identity::player, 0, Cause::none};
    i16 eat;
    i16 tile;

    if (!is_food_at(g, plane, x, y)) return 0;
    if (g.player.wants_food)
        eat = 1;
    else if (g.player.type == 0x10 || g.player.type == 0x30)
        eat = 0;
    else
        return 0;
    if (plane <= 1) {
        pickup_surface_food(g, x, y);
        if (!eat) {
            g.player.scent = 200;
            g.player.distance =
                u32(get_dis(x, y, g.black.nest.last_hole[0], g.black.nest.last_hole[1]));
            g.player.previous_distance = g.player.distance + 1;
            jam_scent(g, Scent::black_trail, x, y, g.player.scent);
        }
    } else {
        tile = get_map(g, plane, x, y);
        if (tile == 0x10)
            tile = g.sim.rand8();
        else
            tile--;
        set_map(g, plane, x, y, tile);
        if (plane == 2) {
            if (g.black.food > 0) g.black.food--;
        } else if (g.red.food > 0)
            g.red.food--;
    }
    if (eat)
        g.player.food_kind = 0;
    else {
        effect(g, "myBeginSound", {29, 0, 0x7e});
        g.player.type += 8;
    }
    return 1;
}

// recon: DropMyObject (src/simulation/life_tiles.c)
i16 drop_player_object(Simulation& g, i16 first, i16 second, i16 third, i16 fourth, i16 fifth,
                       std::optional<u8> modifiers) {
    switch (g.player.type.raw()) {
    case 8:
        return drop_player_egg(g, first, second, third, fourth, fifth, modifiers);
    case 0x18:
    case 0x38:
        return drop_player_food(g, first, second, third, fourth, fifth, modifiers);
    case 0x28:
    case 0x48:
        return drop_player_rock(g, first, second, third, fourth, fifth, modifiers);
    }
    return 0;
}

// recon: PickupMyObject (src/simulation/life_tiles.c)
i16 pickup_player_object(Simulation& g, i16 plane, i16 x, i16 y) {
    i16 result;

    if (g.player.type & 8) return 0;
    result = pickup_player_egg(g, plane, x, y);
    if (result == 0) {
        result = pickup_player_rock(g, plane, x, y);
        if (result == 0) result = pickup_player_food(g, plane, x, y);
    }
    return result;
}

// recon: IsLiftable (src/simulation/life_tiles.c)
i16 is_liftable(const Simulation& g, i16 plane, i16 x, i16 y) {
    i16 tile;
    i16 egg_index;
    i16 egg;

    egg = find_egg_at(g, egg_index, plane, x, y);
    tile = get_map(g, plane, x, y);
    return (is_this_food(g, plane, tile) || is_this_pebble(plane, tile) || is_this_egg(egg))
               ? i16{1}
               : i16{0};
}

// recon: TryMyDropOrLift (src/simulation/life_tiles.c)
i16 try_player_drop_or_lift(Simulation& g, i16 plane, i16 x, i16 y, StepInput input) {
    i16 dir;
    i16 result;

    if (g.player.type & 8)
        result = drop_player_object(g, plane, g.player.x, g.player.y, x, y, input.modifiers)
                     ? i16{1}
                     : i16{-1};
    else if (!pickup_player_object(g, plane, x, y)) {
        if ((g.controls.special_actions || (g.player.type == 0x40 && !g.player.nest_started)) &&
            g.player.plane == 1 && g.player.x == x && g.player.y == y) {
            if (dig_my_new_hole(g, x, y)) {
                enter_nest(g, input.time);
                g.on_track(input.time);
                result = 1;
            } else
                result = -1;
        } else
            result = 0;
    } else {
        dir = get_dir(g.player.x, g.player.y, x, y);
        if (dir > 0)
            move_player_life(g, g.player.plane, g.player.x, g.player.y, g.player.type, dir - 1);
        g.on_edit(input.time);
        if (g.player.food_kind >= 0) {
            // Keep the original switch fall-through for direct vectors.
            // No in-game writer can supply an unsupported delayed action.
            if (g.player.food_kind > 3)
                // stop: excluded EatMyFood.invalid-kind
                throw Fault("EatMyFood.invalid-kind: unsupported MeFoodInType");
            eat_player_food(g, g.player.food_kind, input);
            g.player.food_kind = -1;
        }
        result = 1;
    }
    return result;
}

// recon: IsItAHole (src/simulation/life_tiles.c)
i16 is_hole_at(const Simulation& g, i16 plane, i16 x, i16 y) {
    if (plane <= 1) return is_surface_hole(g, x, y);
    if (y > 0) return 0;
    if (get_map(g, plane, x, y) == tile_ids::nest_hole) return 1;
    return 0;
}

}  // namespace simant
