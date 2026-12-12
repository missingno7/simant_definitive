#include "simant/random.hpp"
#include "simant/presentation.hpp"

namespace simant {

// recon: GetRRandSeed (src/simulation/random.c)
u32 get_runtime_seed(u32 sample) { return sample; }

// recon: SetRRandSeed (src/simulation/random.c)
// The original entry returns immediately, without touching either stream.
void set_runtime_seed() {}

// recon: SeedSRand (src/simulation/random.c)
void seed_sim(Game& g, u32 tick) {
    g.sim.seed(u16(tick) ^ 0x3751);
}

// recon: SeedSRand (src/simulation/random.c)
void seed_sim(Game& g) {
    seed_sim(g, u32::wrap(reply(g, "TickCount")));
}

// recon: SeedRRand (src/simulation/random.c)
static void warm_runtime(Game& g, std::optional<u32> tick) {
    i16 count = g.sim.rand128();
    if (!tick) tick = u32::wrap(reply(g, "TickCount"));
    g.runtime.seed(u16(*tick));
    for (i16 i = 0; i < count; i++) g.runtime.rand();
}

// recon: SeedRRand (src/simulation/random.c)
void seed_runtime(Game& g, u32 sim_tick, u32 runtime_tick) {
    seed_sim(g, sim_tick);
    warm_runtime(g, runtime_tick);
}

// recon: SeedRRand (src/simulation/random.c)
void seed_runtime(Game& g) {
    seed_sim(g);
    warm_runtime(g, std::nullopt);
}

}  // namespace simant
