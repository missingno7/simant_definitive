#include "simant/random.hpp"
#include "simant/presentation.hpp"

namespace simant {

// recon: SeedSRand (src/simulation/random.c)
void seed_sim(Game& g) {
    seed_sim(g, u32::wrap(reply(g, "TickCount")));
}

// recon: SeedRRand (src/simulation/random.c)
void seed_runtime(Game& g) {
    seed_sim(g);
    warm_runtime(g, std::nullopt);
}

}  // namespace simant
