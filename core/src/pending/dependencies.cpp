#include "simant/digging.hpp"
#include "simant/life_tiles.hpp"
#include "simant/surface_ants.hpp"
#include "simant/tutorial.hpp"
#include "simant/yellow_ant.hpp"

namespace simant {

// recon: IsItFood (src/simulation/surface_ants.c)
i16 is_surface_food(const Game& g, i16 tile) {
    if (g.surface.terrain_set == 0) {
        if (tile < 0x48 || tile > 0x4b) return 0;
        return 1;
    }
    if (tile < 0x18 || tile > 0x27) return 0;
    return 1;
}

// recon: IsItHole (src/simulation/surface_ants.c)
i16 is_surface_hole(const Game& g, i16 x, i16 y) {
    if (!valid_surface(x, y)) return 0;
    const i16 tile = g.surface.terrain[x][y];
    if (!g.surface.terrain_set) return tile == 0x50 ? i16{1} : i16{0};
    if (tile < 0x80 || tile > 0x8f) return 0;
    return 1;
}

// recon: EnterNest (src/simulation/yellow_ant.c)
void enter_nest(Game& g) {
    if (!g.effects) throw Fault("EnterNest: missing TryAntTheme clock inputs");
    effect(g, "TryAntTheme");
    auto& p = g.player;
    if (p.drop_alarm) {
        // recon: SetAlarmDropState (src/ui/yellow_commands.c), state=0, quiet=1
        p.drop_alarm = 0;
        effect(g, "win_SetObjSelectedState", {0x10, 0});
        g.view.scent_layer = -1;
        effect(g, "InvalEuMap", {0, 0, g.view.edit_columns, g.view.edit_rows});
    }
    clear_player_life(g, p.plane, p.x, p.y, p.type, p.direction);
    p.plane = p.x > 0x40 ? i16{3} : i16{2};
    p.x = p.y;
    p.y = p.type == 0x60 ? i16{2} : i16{1};
    p.direction = 4;
    dig_my_tile(g, p.plane, p.x, p.y);
    set_player_life(g, p.plane, p.x, p.y, p.type, p.direction, 0xff);
}

// recon: CountUpdate (src/simulation/food_water_counts.c)
// Feedback runs outside the function-vector simulation boundary.
void feedback(Game& g) {
    if (!g.effects) throw Fault("CountUpdate: missing Feedback hook");
    effect(g, "Feedback");
}

}  // namespace simant
