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
        add_ants(g, kind == 1 ? Side::black : Side::red, amount);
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
    play_sound(g, flag ? AudioCue::accept : AudioCue::reject);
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
        play_sound(g, AudioCue::add_food);
        subtract_food(g);
        break;
    case 7: break;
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
        play_sound(g, AudioCue::accept);
        break;
    }
    return false;
}

}  // namespace

// recon: CheatKeys (src/ui/cheats.c)
// recon: MapToYellowAnt (src/ui/map_window.c)
// recon: ProcMapEvent (src/ui/map_window.c)
bool special_command(Simulation& g, SpecialAction action, i16 side, StepInput a) {
    auto& o = g.controls;
    auto& p = g.player;
    switch (action) {
    case SpecialAction::add_ants: case SpecialAction::remove_ants:
        if (side != 0 && side != 1) throw Fault("MapToYellowAnt: invalid color");
        if (action == SpecialAction::add_ants) add_some(g, side, a);
        else kill_some(g, side, a);
        break;
    case SpecialAction::add_food: add_food(g, 150, 1); break;
    case SpecialAction::remove_food:
        play_sound(g, AudioCue::add_food);
        subtract_food(g);
        break;
    case SpecialAction::mystery: return mystery(g, a);
    case SpecialAction::red_queen_stock:
        play_sound(g, AudioCue::food_or_wall_action);
        g.red.stored_queens += 10;
        break;
    case SpecialAction::restore_player_health: case SpecialAction::reduce_player_health:
        play_sound(g, AudioCue::reject);
        set_player_health(g, action == SpecialAction::restore_player_health ? i16{100} : i16{1});
        break;
    case SpecialAction::money_message: return true;
    case SpecialAction::riddle_messages: return true;
    case SpecialAction::open_black_nest: case SpecialAction::open_red_nest:
        for (i16 i = 0; i < 64; ++i)
            make_new_hole(g, action == SpecialAction::open_black_nest ? Side::black : Side::red, i);
        break;
    case SpecialAction::create_black_queen: case SpecialAction::create_red_queen: {
        // The entire queen must fit through the head at x + 2.
        if (!valid_nest(p.x, p.y) || p.x > 61) return false;
        make_queen(g, action == SpecialAction::create_black_queen ? Side::black : Side::red, p.x + 2, p.y, 2);
        break;
    }
    case SpecialAction::black_eggs: case SpecialAction::red_eggs: {
        const bool black = action == SpecialAction::black_eggs;
        for (i16 i = 0; i < 16; ++i) {
            // MSC pushes the type, y and x arguments right to left.
            const i16 life = g.runtime.below(6) + (black ? i16{1} : i16{129});
            const i16 y = g.tables.dy[g.sim.rand8()] + p.y;
            const i16 x = g.tables.dx[g.sim.rand8()] + p.x;
            place_egg(g, black ? Side::black : Side::red, x, y, life);
        }
        break;
    }
    case SpecialAction::restore_black_health: g.black.health = 100; break;
    case SpecialAction::restore_red_health: g.red.health = 100; break;
    case SpecialAction::kill_red_colony: g.red.health = 0; break;
    case SpecialAction::kill_black_colony: o.always_healthy = g.black.health = 0; break;
    case SpecialAction::black_queen_stock:
        g.black.stored_queens += 10;
        play_sound(g, AudioCue::rain);
        break;
    case SpecialAction::invincible_toggle: toggle(g, o.invincible); break;
    case SpecialAction::reverse_spider_toggle: toggle(g, g.creatures.spider.reverse); break;
    case SpecialAction::black_yard_population: case SpecialAction::mixed_yard_population: {
        const bool mixed = action == SpecialAction::mixed_yard_population;
        play_sound(g, mixed ? AudioCue::reject : AudioCue::accept);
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
    case SpecialAction::payoff_animation: return true;
    case SpecialAction::hunger_toggle: toggle(g, o.never_hungry, &p.health); break;
    case SpecialAction::colony_health_toggle: toggle(g, o.always_healthy, &g.black.health); break;
    default: throw Fault("CheatKeys: invalid action");
    }
    return false;
}

}  // namespace simant
