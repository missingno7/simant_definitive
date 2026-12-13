#include <string_view>

#include "check.hpp"
#include "simant/binding.hpp"
#include "simant/game.hpp"

using namespace simant;

static std::int64_t sample(ElementType type, std::size_t n) {
    const auto value = static_cast<std::int64_t>(0xe743be81u + 71u * n);
    switch (type) {
    case ElementType::I8:
        return i8::wrap(value).raw();
    case ElementType::U8:
        return u8::wrap(value).raw();
    case ElementType::I16:
        return i16::wrap(value).raw();
    case ElementType::U16:
        return u16::wrap(value).raw();
    case ElementType::I32:
        return i32::wrap(value).raw();
    case ElementType::U32:
        return u32::wrap(value).raw();
    }
    throw Fault("unknown binding type");
}

static void round_trip() {
    Game g;
    CHECK_FAULT(binding("unknown"));
    CHECK_FAULT(binding("sine_quadrant_resource").get(g, 0));
    std::size_t n = 0;
    for (const Binding& b : bindings()) {
        CHECK(!b.name.empty());
        CHECK(&binding(b.name) == &b);
        CHECK(b.count > 0);
        CHECK_FAULT(b.get(g, b.count));
        CHECK_FAULT(b.set(g, b.count, 1));
        for (std::size_t i = 0; i < b.count; ++i) {
            b.set(g, i, sample(b.type, n++));
        }
    }

    // Read only after every write so overlapping bindings cannot hide each other.
    n = 0;
    for (const Binding& b : bindings()) {
        for (std::size_t i = 0; i < b.count; ++i) {
            CHECK(b.get(g, i) == sample(b.type, n++));
        }
    }
}

static void canonical_views() {
    Game g;
    const auto& seeds = binding("YMapSeeds");
    CHECK(seeds.type == ElementType::U8 && seeds.count == 384);
    seeds.set(g, 2 * (8 * 12 + 11), 0x34);
    seeds.set(g, 2 * (8 * 12 + 11) + 1, 0x92);
    CHECK(u16(g.yard.seeds[8][11]) == 0x9234);
    binding("YMapPopB").set(g, 11 * 16 + 8, 39);
    CHECK(g.yard.black[11][8] == 39);
    CHECK(binding("YMapPopR").count == 32);
    binding("YMapPopR").set(g, 31, 5);
    binding("red_yard_population_tail").set(g, 0, 7);
    binding("red_yard_population_tail").set(g, 159, 9);
    CHECK(g.yard.red[1][15] == 5 && g.yard.red[2][0] == 7 && g.yard.red[11][15] == 9);
    binding("MapA").set(g, 65 * 64 + 12, 0x52);
    binding("PherMapRN").set(g, 37 * 32 + 15, 17);
    CHECK(g.surface.terrain[65][12] == 0x52);
    CHECK(g.red.home_scent[37][15] == 17);
    g.black.last_egg[1] = -1;
    CHECK(binding("LastBlackEgg").get(g, 2) == 255);
    CHECK(binding("LastBlackEgg").get(g, 3) == 255);
    CHECK(binding("AlistT").count == 1001 && binding("RlistX").count == 501);
    CHECK(binding("simulation_lfsr_state").type == ElementType::U16);
    CHECK(binding("runtime_lcg").type == ElementType::U32);
    CHECK(binding("Dx8").get(g, 6) == -1);
}

int main() {
    round_trip();
    canonical_views();
    return simant_test::result();
}
