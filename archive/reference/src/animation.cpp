#include "simant/presentation.hpp"
#include "simant/black_nest.hpp"
#include "simant/yellow_ant.hpp"
#include "simant/life_tiles.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/surface_ants.hpp"

namespace simant {

// recon: AnimYellowFight (src/simulation/yellow_ant.c)
void anim_yellow_fight(Game& g, i16 plane, i16 x, i16 y, i16 dir, i16 type, i16 kind,
                       ActionInput& input) {
    // sink: native
    if (g.effects) return effect(g, "AnimYellowFight", {plane, x, y, dir, type, kind});
    auto& p = g.player;
    set_player_life(g, p.plane, p.x, p.y, p.type, p.direction, 0xff);
    edit_update_draw(g, input.edit);
    const i16 saved_type = p.type;
    // A session always uses the reference launch's first-frame cut for
    // predator deaths. Isolated DOS probes also exercise the longer path.
    // effect: artifact yellow-fight-animation
    const bool cut = input.edit.clock || g.controls.music;
    i16 count;
    if (kind == 0)
        count = 6;
    else if (input.front == Window::edit)
        count = cut ? i16{64} : i16{32};
    else
        count = 8;
    i16 tile;
    if (kind == 10) {
        tile = g.surface.terrain[x][y];
        count = 32;
    }
    i16 n = 3;
    i32 t = mac_tick(input.edit);
    for (i16 i = 0; i < count; ++i) {
        while (mac_tick(input.edit) <= t) {
            if (input.edit.clock) input.edit.clock->advance();
        } // myDelay(1)
        t = mac_tick(input.edit) + 6;
        effect(g, "myServiceSong");
        // effect: artifact yellow-fight-animation
        if (!kind && g.sim.rand2()) effect(g, "myBeginSound", {37, 0x32c8, 0x7e});
        if (kind == 10) {
            effect(g, "myBeginSound", {49, 0x55f0, 0x7f});
            // effect: artifact yellow-fight-animation
            g.surface.terrain[x][y] = g.sim.rand2() ? tile - 3 : tile;
        }
        if (kind != 0 && kind < 10 && cut) {
            if (input.edit.clock) {
                trace_audio(g, "mySongIsDone");
                break;
            }
            if (isolated_song_done(g, input)) break;
        }
        if (kind == 2) {
            // effect: rule yellow-fight-animation
            set_map(g, plane, x, y, n + 0x38);
            if (n < 5)
                ++n;
            else if (n > 3)
                --n;
        }
        // effect: rule yellow-fight-animation
        // effect: artifact yellow-fight-animation
        move_player_life(g, plane, x, y, type, g.sim.rand8());
        edit_update_draw(g, input.edit);
    }
    if (kind == 10) g.surface.terrain[x][y] = tile;
    clear_player_life(g, plane, x, y, type, p.direction);
    p.plane = plane;
    p.x = x;
    p.y = y;
    p.type = saved_type;
    p.direction = dir;
}

// recon: AnimYellowInsane (src/simulation/yellow_ant.c)
void anim_yellow_insane(Game& g, i16 plane, i16 x, i16 y, i16 dir, i16 type, ActionInput& input) {
    // sink: native
    if (g.effects) return effect(g, "AnimYellowInsane", {plane, x, y, dir, type});
    auto& p = g.player;
    // WinPrintf
    set_player_life(g, p.plane, p.x, p.y, p.type, p.direction, 0xff);
    edit_update_draw(g, input.edit);
    const i16 sx = x, sy = y, saved_type = p.type;
    const i16 count = input.front == Window::edit ? i16{32} : i16{8};
    i32 t = mac_tick(input.edit);
    for (i16 i = 0; i < count; ++i) {
        while (mac_tick(input.edit) <= t) {
            if (input.edit.clock) input.edit.clock->advance();
        } // myDelay(1)
        t = mac_tick(input.edit) + 3;
        effect(g, "myServiceSong");
        i16 d;
        if (i16(get_dis(x, y, sx, sy)) == 0 && count - i - 1 != 0) {
            // effect: artifact yellow-insane-animation
            const i16 gy = g.runtime.below(7) + y - 3; // DOS evaluates y first.
            d = get_best_dir(g, plane, x, y, g.runtime.below(7) + x - 3, gy);
        } else {
            d = get_best_dir(g, plane, x, y, sx, sy);
        }
        if (d >= 0) {
            x += g.tables.dx[d];
            y += g.tables.dy[d];
        } else {
            // effect: artifact yellow-insane-animation
            d = g.sim.rand8();
        }
        // effect: rule yellow-insane-animation
        move_player_life(g, plane, x, y, type, d);
        // WinPrintf
        edit_update_draw(g, input.edit);
    }
    clear_player_life(g, plane, x, y, type, p.direction);
    p.plane = plane;
    p.x = sx;
    p.y = sy;
    p.type = saved_type;
    p.direction = dir;
    // WinPrintf
}

}  // namespace simant
