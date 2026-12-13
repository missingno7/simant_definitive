#include "check.hpp"
#include "simant/surface_ants.hpp"
#include "simant/world_generation.hpp"

using namespace simant;

int main() {
    Simulation g;
    // Controlled table input as in test_world_generation. No original data
    // or loader is needed to exercise generation and the complete step order.
    for (i16 i = 0; i < 64; ++i) g.sine[i] = i * 512;
    g.runtime = RuntimeRng(424242);
    generate_game(g, game_type::quick);
    CHECK(g.black.queens && g.red.queens);
    const auto initial = g.sim;
    constexpr i16 steps = 128;
    for (i16 i = 1; i <= steps; ++i) {
        // Explicit animal clock samples, independent of any pass driver.
        g.clocks.iteration = i;
        YardInput input{};
        input.action.time.mac = i * 9;
        do_ant_sim(g, input);
        CHECK(g.clocks.game_time == i);
    }
    CHECK(g.sim != initial);
    CHECK(g.history.count > 0);
    return simant_test::result();
}
