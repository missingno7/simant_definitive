#pragma once

#include "simant/engine.hpp"
#include "simant/orders.hpp"
#include "simant/decode_content.hpp"
#include "simant/yard.hpp"

namespace simant {
inline Array<i16, 64> read_sine(const char* assets) {
    const auto shared = resources::read_database(assets, "SHARED");
    return resources::decode_sine(shared);
}

inline void play(Simulation& g, unsigned step) {
    const auto& p = g.player;
    if (p.move || p.mode) return;
    if (g.type == game_type::full && !p.nest_started) {
        if (p.plane == 1) order_player(g, 1, p.x, p.y, true);
        else if (p.plane == 2 && p.y < 4) order_player(g, 2, p.x, 5, true);
        else if (p.plane == 2) queen_become_worker(g);
        return;
    }
    if (step % 128 != 0) return;
    if (p.health < 70) {
        const auto& ants = g.black.nest.ants;
        for (i16 i = 0; i < ants.end; ++i) {
            const auto x = ants.x[i], y = ants.y[i];
            if (ants.type[i] && tile_action(g, 2, x, y).command == 4) {
                order_player(g, 2, x, y, true);
                return;
            }
        }
    }
    order_player(g, 2, 32, (step & 128) ? i16{6} : i16{10}, false);
}

}  // namespace simant
