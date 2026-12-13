#include "simant/controls.hpp"
#include "simant/ant_lists.hpp"
#include "simant/digging.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/surface_ants.hpp"
#include "simant/world_generation.hpp"

namespace simant {
namespace {

// recon: AddSomeAnts (src/ui/view_commands.c)
void add_some(Simulation& g, i16 kind, StepInput a) {
    const i16 count = g.surface.ants.end;
    if (count < 1000) {
        i16 amount = 32;
        if (g.controls.special_actions == 1) amount = 1000 - count;
        if (kind == 1) add_black_ants(g, amount);
        else add_red_ants(g, amount);
    }
    full_count(g, a);
}

// recon: KillSomeAnts (src/ui/view_commands.c)
void kill_some(Simulation& g, i16 kind, StepInput a) {
    compact_surface_list(g);
    full_count(g, a);
    auto& ants = g.surface.ants;
    i16 n = 0;
    for (i16 i = ants.end - 1; i >= 0; --i) {
        const i16 type = ants.type[i];
        if (kind == 1) {
            if (type & 0x80) continue;
            dead_ant_here(g, ants.x[i], ants.y[i], 0);
        } else {
            if (!(type & 0x80) || is_player_at(g, 1, ants.x[i], ants.y[i])) continue;
            dead_ant_here(g, ants.x[i], ants.y[i], 1);
        }
        clear_surface_slot(g.surface, i);
        identity::remove(g, identity::surface, i, Cause::edit);
        if (++n > 50) break;
    }
    compact_surface_list(g);
    full_count(g, a);
}

// recon: SubtractFood (src/ui/view_commands.c)
void subtract_food(Simulation& g) {
    for (i16 row = 0; row < 128; ++row)
        for (i16 col = 0; col < 64; ++col)
            if (is_surface_food(g, g.surface.terrain[row][col]) == 1)
                g.surface.terrain[row][col] = g.sim.rand16();
    g.surface.food = 0;
}

// recon: CheatKeys (src/ui/cheats.c)
void toggle(Simulation& g, i16& flag, i16* health = nullptr) {
    flag = flag ? i16{0} : i16{1};
    if (flag && health) *health = 100;
    effect(g, "myBeginSound", {flag ? 2 : 1, 0, 0x7e});
}

// recon: MysteryButton (src/ui/view_commands.c)
bool mystery(Simulation& g, StepInput a) {
    const i16 r = g.runtime.below(15);
    switch (r.raw()) {
    case 0: case 1: case 2:
        for (i16 i = 0; i < 2; ++i) add_some(g, r == 2 ? i16{1} : i16{0}, a);
        break;
    case 3: case 4:
        for (i16 i = 0; i < 2; ++i) kill_some(g, r - 3, a);
        break;
    case 5: add_food(g, 150, 1); break;
    case 6:
        effect(g, "myBeginSoundReverse", {32, 0, 0x7e});
        subtract_food(g);
        break;
    case 7: effect(g, "myBeginSoundList", {0}); break;
    case 8: case 9:
        for (i16 i = 0; i < 32; ++i) make_new_hole(g, r == 8 ? Side::red : Side::black, i * 2);
        break;
    case 10:
        g.controls.always_healthy = g.black.health = g.red.health = 0;
        break;
    case 11: toggle(g, g.controls.invincible); break;
    case 12: {
        auto& reverse = g.creatures.spider.reverse;
        reverse = reverse ? i16{0} : i16{1};
        break;
    }
    case 13: return true;
    case 14:
        g.creatures.spider.command = 8;
        effect(g, "myBeginSound", {2, 0x2b77, 0x7e});
        break;
    }
    return false;
}

}  // namespace

// recon: CheatKeys (src/ui/cheats.c)
// recon: MapToYellowAnt (src/ui/map_window.c)
// recon: ProcMapEvent (src/ui/map_window.c)
bool special_command(Simulation& g, Cheat cheat, i16 side, StepInput a) {
    auto& o = g.controls;
    auto& p = g.player;
    switch (cheat) {
    case Cheat::add_ants: case Cheat::remove_ants:
        // stop: invalid
        if (side != 0 && side != 1) throw Fault("MapToYellowAnt: invalid color");
        if (cheat == Cheat::add_ants) add_some(g, side, a);
        else kill_some(g, side, a);
        break;
    case Cheat::add_food: add_food(g, 150, 1); break;
    case Cheat::remove_food:
        effect(g, "myBeginSound", {32, 0, 0x7e});
        subtract_food(g);
        break;
    case Cheat::mystery: return mystery(g, a);
    case Cheat::red_queen_stock:
        effect(g, "myBeginSound", {10, 0, 0x7e});
        g.red.stored_queens += 10;
        break;
    case Cheat::restore_player_health: case Cheat::reduce_player_health:
        effect(g, "myBeginSound", {1, 0, 0x7e});
        set_player_health(g, cheat == Cheat::restore_player_health ? i16{100} : i16{1});
        break;
    case Cheat::money_message: return true;
    case Cheat::riddle_messages: return true;
    case Cheat::open_black_nest: case Cheat::open_red_nest:
        for (i16 i = 0; i < 64; ++i)
            make_new_hole(g, cheat == Cheat::open_black_nest ? Side::black : Side::red, i);
        break;
    case Cheat::create_black_queen: case Cheat::create_red_queen: {
        if (g.rules().require_queen_space && (!valid_nest(p.x, p.y) || p.x > 61)) return false;
        // CheatKeys.queen-right-edge also admits surface and retained Experimental coordinates.
        if (!valid_surface(p.x, p.y))
            // stop: invalid
            throw Fault("CheatKeys.queen-right-edge: player outside surface");
        make_queen(g, cheat == Cheat::create_black_queen ? Side::black : Side::red, p.x + 2, p.y, 2);
        break;
    }
    case Cheat::black_eggs: case Cheat::red_eggs: {
        const bool black = cheat == Cheat::black_eggs;
        for (i16 i = 0; i < 16; ++i) {
            // MSC pushes the type, y and x arguments right to left.
            const i16 life = g.runtime.below(6) + (black ? i16{1} : i16{129});
            const i16 y = g.tables.dy[g.sim.rand8()] + p.y;
            const i16 x = g.tables.dx[g.sim.rand8()] + p.x;
            place_egg(g, black ? Side::black : Side::red, x, y, life);
        }
        break;
    }
    case Cheat::restore_black_health: g.black.health = 100; break;
    case Cheat::restore_red_health: g.red.health = 100; break;
    case Cheat::kill_red_colony: g.red.health = 0; break;
    case Cheat::kill_black_colony: o.always_healthy = g.black.health = 0; break;
    case Cheat::black_queen_stock:
        g.black.stored_queens += 10;
        g.on_queen_stock();
        effect(g, "myBeginSound", {41, 0, 0x7e});
        break;
    case Cheat::invincible_toggle: toggle(g, o.invincible); break;
    case Cheat::reverse_spider_toggle: toggle(g, g.creatures.spider.reverse); break;
    case Cheat::black_yard_population: case Cheat::mixed_yard_population: {
        const bool mixed = cheat == Cheat::mixed_yard_population;
        effect(g, "myBeginSound", {mixed ? 1 : 2, 0, 0x7e});
        for (i16 x = 0; x < 12; ++x)
            for (i16 y = 0; y < 16; ++y) {
                if (!mixed || !g.sim.rand2()) {
                    g.yard.black[x][y] += mixed ? i16{1} : i16{4};
                    ++g.black.colonies_started;
                } else {
                    ++g.yard.red[x][y];
                    ++g.red.colonies_started;
                }
            }
        break;
    }
    case Cheat::payoff_animation: return true;
    case Cheat::hunger_toggle: toggle(g, o.never_hungry, &p.health); break;
    case Cheat::colony_health_toggle: toggle(g, o.always_healthy, &g.black.health); break;
    // stop: invalid
    default: throw Fault("CheatKeys: invalid cheat");
    }
    return false;
}

}  // namespace simant
