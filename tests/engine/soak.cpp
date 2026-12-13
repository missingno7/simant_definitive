#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string_view>
#include <vector>

#include "script.hpp"
#include "roster.hpp"

using namespace simant;

namespace {
using Count = std::uint64_t;
struct Totals {
    Count spider_kills{}, fights{}, births{}, food_found{}, red_attacks{};
    Count steps{}, birds{}, cats{}, rain{}, deaths{}, wins{}, losses{}, win_steps{}, loss_steps{}, faults{};
};

// A refill and pickups can happen in one step. Sample stock at draw
// boundaries too, so the refill does not mask the subsequent decrease.
struct Stock : DrawSink {
    const Simulation& game;
    i16 last;
    Count pickups{};

    explicit Stock(const Simulation& g) : game(g), last(g.surface.food) {}
    void sample() {
        const auto now = game.surface.food;
        if (last > now) pickups += static_cast<unsigned>((last - now).raw());
        last = now;
    }
    void record(Draw) override { sample(); }
};

// More than one egg may occupy the same cell. Follow slots across the
// scheduled stable compaction instead of treating the life map as a list.
struct Eggs {
    std::vector<i16> ripe;
    void before(const Nest& nest, bool compact) {
        ripe.clear();
        const auto& a = nest.ants;
        i16 slot = 0;
        for (i16 i = 0; i < a.end; ++i) {
            if (compact && !a.type[i]) continue;
            if (a.mode[i] == 8 && (a.type[i] & 15) == 7) ripe.push_back(slot);
            ++slot;
        }
    }
    Count hatched(const Nest& nest) const {
        Count n = 0;
        for (auto i : ripe)
            if (nest.ants.type[i] && nest.ants.mode[i] != 8) ++n;
        return n;
    }
};

template<class World, class Step>
void run(World& g, Step step, Totals& stats, unsigned limit, unsigned& n) {
    simant_test::Roster roster;
    roster.check(g);
    Stock stock(g);
    g.sim.trace(&stock);
    Eggs black, red;
    while (n < limit && !g.over) {
        play(g, n);
        const bool bird = g.yard.bird_on != 0, cat = g.yard.cat_on != 0, rain = g.yard.rain != 0;
        const bool attacking = g.forced_attacks != 0;
        const auto feeding = g.creatures.spider.mode == 3;
        const auto food = g.surface.food;
        const bool hatch = ((g.clocks.cycle + 1) & 31) == 0 || g.clocks.cycle == 4096;
        if (hatch) {
            black.before(g.black.nest, ((g.clocks.cycle + 1) & 127) == 32);
            red.before(g.red.nest, ((g.clocks.cycle + 1) & 127) == 96);
        }
        if (!step()) throw Fault("unexpected idle step");
        roster.check(g);
        stock.sample();
        // GstrR only decrements an existing attack. Only StartAttack can
        // change a zero counter to a positive one on this single patch.
        if (!attacking && g.forced_attacks) ++stats.red_attacks;
        // This script never arms the laser. A successful capture enters
        // feeding and consumes the first of 50 ticks in the same step.
        if (!feeding && g.creatures.spider.mode == 3 && g.creatures.spider.eat_count == 49)
            ++stats.spider_kills;
        // PickupFoodA saturates at zero. If stock stays empty, observe
        // the carrier write shared by the three surface pickup paths.
        if (!food && !g.surface.food) {
            const auto& ants = g.surface.ants;
            for (i16 i = 0; i < ants.end; ++i)
                if (ants.type[i] && ants.mode[i] == 3 && ants.status[i] == 200) ++stats.food_found;
        }
        if (hatch) stats.births += black.hatched(g.black.nest) + red.hatched(g.red.nest);
        ++n;
        ++stats.steps;
        if (!bird && g.yard.bird_on) ++stats.birds;
        if (!cat && g.yard.cat_on) ++stats.cats;
        if (!rain && g.yard.rain) ++stats.rain;
        g.audio.clear();
    }
    g.sim.trace(nullptr);
    stats.food_found += stock.pickups;
    stats.fights += u32(g.black.lost + g.red.lost).raw();
    for (const auto* c : {&g.black, &g.red})
        stats.deaths += u32(c->eaten + c->expired + c->killed).raw();
    if (g.over) {
        if (g.black_won) { ++stats.wins; stats.win_steps += n; }
        else { ++stats.losses; stats.loss_steps += n; }
        std::cout << (g.black_won ? "win@" : "loss@") << n;
    } else std::cout << "open@" << n;
}

void report(const Totals& a, const Totals& b) {
    std::cout << "\nevent | product | DOS Normal (count, per 1000 steps)\n";
    auto row = [&](const char* label, auto field) {
        std::cout << label;
        for (const auto* t : {&a, &b}) {
            const auto count = t->*field;
            std::cout << " | " << count;
            if (t->steps) std::cout << " (" << 1000.0 * static_cast<double>(count) /
                                                 static_cast<double>(t->steps) << ")";
        }
        std::cout << '\n';
    };
    auto total = [&](const char* label, auto field) {
        std::cout << label << " | " << a.*field << " | " << b.*field << '\n';
    };
    total("steps", &Totals::steps);
    row("bird visits", &Totals::birds);
    row("cat appearances", &Totals::cats);
    row("rain starts", &Totals::rain);
    row("spider kills", &Totals::spider_kills);
    row("fights", &Totals::fights);
    row("deaths", &Totals::deaths);
    row("births", &Totals::births);
    row("food found", &Totals::food_found);
    row("red attacks", &Totals::red_attacks);
    total("wins", &Totals::wins);
    total("sum of win steps", &Totals::win_steps);
    total("losses", &Totals::losses);
    total("sum of loss steps", &Totals::loss_steps);
    total("faults", &Totals::faults);
}

}  // namespace

int main(int argc, char** argv) {
    const bool spread = argc == 2 && std::string_view(argv[1]) == "--spread";
    if (argc > 2 || (argc == 2 && !spread && std::string_view(argv[1]) != "--smoke")) {
        std::cerr << "usage: engine_soak [--smoke|--spread]\n";
        return 2;
    }
    const auto* assets = std::getenv("SIMANT_ASSETS");
    if (!assets) { std::cerr << "Set SIMANT_ASSETS for the paired soak\n"; return 77; }
    Game ready;
    resources::prepare_session(ready, assets);
    Array<i16, 64> sine;
    for (std::size_t i = 0; i < sine.size(); ++i) sine[i] = ready.sine[i].value();
    const bool smoke = argc == 2 && !spread;
#ifdef SIMANT_TEST_VISITS
    // Same seeds as the paired smoke test, through the full anchor horizon.
    const unsigned games = 2;
#else
    const unsigned games = smoke ? 2 : 200;
#endif
    const unsigned limit = smoke ? 128 : 4096;
    std::cout << std::fixed << std::setprecision(4);
    int status = 0;
    for (unsigned batch = 0; batch < (spread ? 5u : 2u); ++batch) {
        const i16 type = !spread && batch == 0 ? game_type::quick : game_type::full;
        const auto offset = spread ? (batch + 1) * games : 0;
        if (spread) std::cout << "Full indices " << offset + 1 << "-" << offset + games << '\n';
        Totals product, reference;
        std::cout << (type == 1 ? "Quick" : "Full") << " seed | product | DOS Normal\n";
        for (unsigned id = 1; id <= games; ++id) {
            const u32 seed = u32::wrap(2654435761u * (id + offset));
            const EngineSeeds seeds{seed, u16(seed), seed};
            std::cout << seed.raw();
            for (auto* totals : {&product, &reference}) {
                unsigned n = 0;
                std::cout << " | ";
                try {
                    if (totals == &product) {
                        Engine engine(type, seeds, sine);
                        run(engine.simulation(), [&] { return engine.step(); }, product, limit, n);
                    } else {
                        Game g = ready;
                        identity::begin(g);
                        start_session(g, type, seeds);
                        run(g, [&] {
                            const bool advanced = begin_pass(g);
                            if (!g.over) finish_pass(g);
                            return advanced;
                        }, reference, limit, n);
                    }
                } catch (const Fault& e) {
                    ++totals->faults;
                    std::cout << "fault@" << n << " " << e.what();
                    status = 1;
                }
            }
            std::cout << '\n';
        }
        report(product, reference);
    }
    return status;
}
