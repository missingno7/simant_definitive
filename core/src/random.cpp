#include "simant/random.hpp"

namespace simant {

// recon: SeedSRand (src/simulation/random.c)
void seed_sim(Game& g, u32 tick) {
    g.sim = SimRng(u16(tick) ^ 0x3751);
}

// recon: SeedRRand (src/simulation/random.c)
void seed_runtime(Game& g, u32 sim_tick, u32 runtime_tick) {
    seed_sim(g, sim_tick);
    i16 count = g.sim.rand128();
    g.runtime.seed(u16(runtime_tick));
    for (i16 i = 0; i < count; i++) g.runtime.rand();
}

}  // namespace simant
