#include <algorithm>
#include <vector>

#include "check.hpp"
#include "simant/rng.hpp"

using namespace simant;

// The recurrence is a bijection on 16-bit states with exactly four cycles, of lengths 1
// (zero), 7, 8191 and 57337 (simant_recon rng.json, implementation S).
static void sim_rng_cycle_structure() {
    std::vector<bool> seen(1u << 16, false);
    std::vector<unsigned> lengths;
    for (unsigned start = 0; start < (1u << 16); ++start) {
        if (seen[start]) {
            continue;
        }
        SimRng rng{u16::wrap(start)};
        unsigned length = 0;
        do {
            seen[rng.state().raw()] = true;
            ++length;
            rng.rand2();
        } while (rng.state().raw() != start);
        lengths.push_back(length);
    }
    std::sort(lengths.begin(), lengths.end());
    CHECK((lengths == std::vector<unsigned>{1, 7, 8191, 57337}));
}

static void sim_rng_step_and_reductions() {
    SimRng rng{u16{0x8001}};
    // 0x8001 << 1 = 0x0002 with carry, XOR 0x1BF5 = 0x1BF7.
    CHECK(rng.rand256().raw() == 0xF7);
    CHECK(rng.state().raw() == 0x1BF7);
    // 0x1BF7 << 1 = 0x37EE without carry; 0x37EE = 14318, and 14318 % 10 = 8.
    CHECK(rng.below(10).raw() == 8);
    CHECK(rng.state().raw() == 0x37EE);

    // The range is divided as unsigned: -1 is 65535, and 0x6FDC % 65535 = 0x6FDC.
    CHECK(rng.below(-1).raw() == 0x6FDC);

    SimRng zero;
    CHECK(zero.below(7).raw() == 0);
    CHECK(zero.state().raw() == 0);
    CHECK_FAULT(zero.below(0));
}

static void sim_rng_two_draw_helpers_consume_fixed_counts() {
    const SimRng start{u16{0x3751}};
    SimRng plain = start;
    const i16 a = plain.below(100);
    const i16 b = plain.below(100);
    const i16 smaller = a < b ? a : b;
    const i16 larger = a < b ? b : a;

    SimRng rng = start;
    CHECK(rng.min_of_two(100) == smaller);
    CHECK(rng == plain);

    rng = start;
    CHECK(rng.max_of_two(100) == larger);
    CHECK(rng == plain);

    rng = start;
    const i16 sign = plain.rand2();
    const i16 expected = sign ? i16(-smaller) : smaller;
    CHECK(rng.signed_min_of_two(100) == expected);
    CHECK(rng == plain);
}

// The published first outputs of the Microsoft C `rand` from its initial state.
static void runtime_rng_matches_microsoft_c_sequence() {
    RuntimeRng rng;
    const int expected[] = {41, 18467, 6334, 26500, 19169};
    for (const int value : expected) {
        CHECK(rng.rand().raw() == value);
    }

    RuntimeRng seeded{u32{0xDEADBEEF}};
    seeded.seed(1);
    CHECK(seeded == RuntimeRng{});
    CHECK(seeded.below(10).raw() == 41 % 10);
    CHECK_FAULT(seeded.below(0));
}

int main() {
    sim_rng_cycle_structure();
    sim_rng_step_and_reductions();
    sim_rng_two_draw_helpers_consume_fixed_counts();
    runtime_rng_matches_microsoft_c_sequence();
    return simant_test::result();
}
