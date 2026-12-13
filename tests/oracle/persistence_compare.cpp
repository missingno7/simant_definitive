#include "../../reference/src/session_internal.hpp"
// Driver for persistence_compare.py. Inputs are resources, seeds, scenario
// parameters and (for capture tests) a save file, never DOS comparison results.
#include <iostream>
#include <string>

#include "simant/binding.hpp"
#include "simant/random.hpp"
#include "simant/session.hpp"
#include "simant/world_generation.hpp"
#include "simant/presentation.hpp"

namespace {
using namespace simant;

std::int64_t number() {
    std::int64_t n;
    if (!(std::cin >> n)) throw Fault("missing driver input");
    return n;
}

Game recipient() {
    Game g;
    for (auto& sample : g.sine) sample = i16::wrap(number());
    auto& v = g.view;
    v.display_mode = 8;
    for (auto& edge : v.edit_rect) edge = i16::wrap(number());
    for (auto& size : v.knob_size) size = i16::wrap(number());
    auto& b = v.balloons;
    for (auto* list : {&v.prompts, &b.spider.messages, &b.black.messages, &b.red.messages,
                       &b.eggs.messages, &b.queens.messages, &b.resting.messages, &v.advice})
        *list = {u32::wrap(number()), i16::wrap(number())};
    return g;
}

void dump(const Game& g) {
    for (const auto& b : bindings()) {
        std::cout << b.name << ' ' << static_cast<int>(b.type);
        for (std::size_t i = 0; i < b.count; ++i) std::cout << ' ' << b.get(g, i);
        std::cout << '\n';
    }
    std::cout << "-\n";
}

void emit(const SaveBytes& bytes) {
    for (auto value : bytes) std::cout << static_cast<int>(value) << ' ';
    std::cout << '\n';
}

struct Trace : DrawSink {
    std::string draws;
    void record(Draw d) override {
        draws += d.stream;
        if (d.stream == 'S') {
            draws += d.masked ? 'm' : 'r';
            draws += std::to_string(d.parameter);
        }
    }
};

void step(Game& g) {
    if (!begin_pass(g)) throw Fault("unexpected idle pass");
    finish_pass(g);
}

// Mutation control. Read the seed grid one byte late, keeping stream length.
void shift_seeds(SaveBytes& bytes) {
    for (std::size_t i = 45328; i < 45712; ++i) bytes[i] = bytes[i + 1];
}

void continuation(Game g, std::string_view mode) {
    const auto steps = number();
    SessionSeeds seeds{u16::wrap(number()), u32::wrap(number()), {}};
    for (auto& tick : seeds.startup_ticks) tick = u32::wrap(number());
    // Compare binding elements directly using coverage from the independent
    // decoder. A symmetric error in save() and load() cannot hide a mismatch.
    struct Range { const Binding* b; std::size_t start, end; };
    std::vector<Range> ranges;
    std::string name;
    std::size_t first, end;
    while (std::cin >> name >> first >> end) ranges.push_back({&binding(name), first, end});
    Game fresh = g;
    start_quick(g, seeds);
    apply_command(g, {Command::Kind::speed, 1});
    const int split = mode == "later" ? 37 : 0;
    for (int i = 0; i < split; ++i) step(g);
    // Same startup inputs and logical clock as start_quick, stopping at the
    // chooser. No generated world or live state is copied to the recipient.
    seed_sim(fresh, seeds.startup_ticks[0]);
    seed_runtime(fresh, seeds.startup_ticks[1], seeds.startup_ticks[2]);
    auto& clock = fresh.schedule.clock;
    i32 logo = clock.tick;
    do {
        clock.advance();
    } while (!clock.waited_enough(logo, 72));
    clock.wait_dialog(40);
    clock.wait_dialog(15);
    clock.charged = 0;
    // The logical-v2 seed installation is scheduled only at step one.
    if (!split) {
        fresh.schedule.first_step = true;
        fresh.schedule.first_sim = seeds.simulation;
        fresh.schedule.first_runtime = seeds.runtime;
    }
    auto bytes = save(g);
    if (mode == "mutate") shift_seeds(bytes);
    load(fresh, bytes);
    apply_command(fresh, {Command::Kind::pause});
    for (int n = split + 1; n <= steps; ++n) {
        if (!begin_pass(g) || !begin_pass(fresh)) throw Fault("unexpected pause");
        for (auto [b, start, stop] : ranges) {
            for (std::size_t i = start; i < stop; ++i) {
                if (b->get(g, i) == b->get(fresh, i)) continue;
                std::cout << n << ' ' << b->name << ' ' << i << ' '
                          << b->get(g, i) << ' ' << b->get(fresh, i) << '\n';
                return;
            }
        }
        finish_pass(g);
        finish_pass(fresh);
    }
    std::cout << "equal\n";
}

void compare(Game g, int type, int steps, bool full, bool mutate) {
    g.runtime = RuntimeRng(424242);
    g.schedule.clock.tick = 1000;
    if (type >= 0) {
        g.schedule.windows = {Window::edit, Window::map, Window::behavior, Window::caste};
        edit_changed(g);
        new_game(g, i16::wrap(type));
    }
    for (int i = 0; i < steps; ++i) step(g);
    if (full) {
        add_black_ants(g, 1000);
        auto& ants = g.surface.ants;
        if (ants.end != 1000) throw Fault("failed to fill list");
        ants.x[1000] = 125;
        ants.y[1000] = 63;
        ants.type[1000] = 19;
    }
    std::cout << g.schedule.clock.tick.raw() << '\n';
    dump(g);
    auto bytes = save(g);
    if (mutate) shift_seeds(bytes);
    emit(bytes);
    const auto length = number();
    if (length >= 0) {
        bytes.resize(static_cast<std::size_t>(length));
        for (auto& v : bytes) v = static_cast<std::uint8_t>(number());
    }
    Trace trace;
    g.sim.trace(&trace);
    g.runtime.trace(&trace);
    try {
        load(g, bytes);
    } catch (const Fault& ex) {
        if (!std::string_view(ex.what()).starts_with("LoadGame: short read")) throw;
    }
    dump(g);
    auto again = save(g);
    if (mutate) shift_seeds(again);
    emit(again);
    std::cout << trace.draws << '\n';
}
}  // namespace

int main(int argc, char** argv) try {
    std::ios::sync_with_stdio(false);
    if (argc == 2) continuation(recipient(), argv[1]);
    else if (argc == 5) compare(recipient(), std::stoi(argv[1]), std::stoi(argv[2]),
                                std::stoi(argv[3]) != 0, std::stoi(argv[4]) != 0);
    else throw Fault("invalid arguments");
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
