#pragma once

#include "simant/engine.hpp"
#include "simant/orders.hpp"
#include "simant/session_resources.hpp"
#include "simant/yard.hpp"

namespace simant {
inline void start_session(Game& g, i16 type, EngineSeeds seeds) {
    Command start{Command::Kind::new_game, type};
    start.startup = SessionSeeds{seeds.simulation, seeds.runtime, {}};
    start.startup->startup_ticks.fill(seeds.generation);
    submit(g, start);
    if (g.clocks.speed != 1) throw Fault("expected Normal");
}

inline void found_colony(Simulation& g) { queen_become_worker(g, {}); }
inline void found_colony(Game& g) { submit(g, {Command::Kind::queen_become_worker}); }

// Use deferred orders in both worlds. The synchronous founding command needs
// the session's action samples on the DOS side.
template<class World>
void play(World& g, unsigned step) {
    const auto& p = g.player;
    if (p.move || p.mode) return;
    if (g.type == game_type::full && !p.nest_started) {
        if (p.plane == 1) order_player(g, 1, p.x, p.y, true);
        else if (p.plane == 2 && p.y < 4) order_player(g, 2, p.x, 5, true);
        else if (p.plane == 2) found_colony(g);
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
