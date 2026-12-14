#include <simant/engine.hpp>
#include <algorithm>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

using namespace simant;
void play(Engine&, unsigned, const std::function<void(Engine&, const Command*)>&);

namespace {
struct Boundary {
    unsigned step;
    std::optional<Command> command;
    std::uint64_t hash;
    std::vector<Event> events;
    std::vector<AudioRequest> audio;
    std::vector<Transition> transitions;
};

void replay(Engine game, std::span<const Boundary> log, unsigned interval, bool batch) {
    for (const auto& b : log) {
        const auto start = game.state().step;
        if (start > b.step) throw std::runtime_error("Missed input boundary");
        const auto count = b.step - start;
        if (batch && count) {
            // Carry partial credit into a single multi-step call, leaving none at the boundary.
            if (game.advance(1, interval)) throw std::runtime_error("Early step");
            game.advance(count * interval - 1, interval);
        } else {
            for (unsigned i = 0; i < count; ++i) game.advance(interval, interval);
        }
        if (game.state().step != b.step || game.state_hash() != b.hash ||
            game.take_events() != b.events || game.take_audio() != b.audio ||
            game.take_transitions() != b.transitions)
            throw std::runtime_error("Replay diverged at step " + std::to_string(b.step));
        if (b.command) {
            const auto prior = game.can(*b.command);
            if (game.apply(*b.command) != prior || prior != Admission::allowed)
                throw std::runtime_error("Replay command refused");
        }
    }
}
} // namespace

void run(const SineTable& sine) {
    for (auto type : {GameType::quick, GameType::full}) {
        const bool quick = type == GameType::quick;
        const EngineSeeds seeds{quick ? 15u : 2u, 12345, 305419896};
        const unsigned limit = quick ? 3072 : 1024;
        Engine original(type, seeds, sine);
        std::vector<Boundary> log;
        std::vector<std::byte> save;
        std::size_t resume = 0;
        unsigned inputs = 0, longest = 0;
        play(original, limit, [&](Engine& g, const Command* c) {
            const auto step = g.state().step;
            if (!log.empty()) longest = std::max(longest, step - log.back().step);
            log.push_back({step, {}, g.state_hash(), g.take_events(), g.take_audio(), g.take_transitions()});
            if (c) {
                log.back().command = *c;
                ++inputs;
            } else if (step == limit / 2) {
                save = g.save();
                resume = log.size();
            }
        });
        if (!inputs || longest < 16 || !resume || resume >= log.size())
            throw std::runtime_error("Missing replay coverage");
        replay(Engine(type, seeds, sine), log, Engine::normal, false);
        replay(Engine(type, seeds, sine), log, 21, true);
        auto loaded = Engine::load(save, sine);
        if (auto* error = std::get_if<LoadError>(&loaded))
            throw std::runtime_error("Native load error " + std::to_string(int(*error)));
        auto& restored = std::get<Engine>(loaded);
        if (restored.state_hash() != log[resume-1].hash || restored.save() != save)
            throw std::runtime_error("Restored boundary differs");
        replay(std::move(restored), std::span(log).subspan(resume), 3, true);
        std::cout << inputs << " orders, " << log.size() << " boundaries, longest batch "
                  << longest << ", save at " << log[resume-1].step << '\n';
    }
}
