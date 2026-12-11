#include "simant/food_water_counts.hpp"
#include "simant/ant_lists.hpp"
#include "simant/tutorial.hpp"

namespace simant {

// recon: FullCount (src/simulation/food_water_counts.c)
void full_count(Game& g) {
    count_ants(g);
    count_update(g);
}

// recon: CountUpdate (src/simulation/food_water_counts.c)
void count_update(Game& g) {
    feedback(g);
}

}  // namespace simant
