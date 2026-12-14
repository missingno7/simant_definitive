#include <simant/engine.hpp>
#include <functional>
#include <iostream>
#include <stdexcept>

using namespace simant;
void play(Engine&, unsigned, const std::function<void(Engine&, const Command*)>&);

void run(const SineTable& sine) {
    for (auto type : {GameType::quick, GameType::full}) {
        const bool quick = type == GameType::quick;
        Engine game(type, {quick ? 15u : 2u, 12345, 305419896}, sine);
        int walks = 0, pickups = 0, returns = 0, recruits = 0, answers = 0;
        int delivered = 0;
        std::optional<IndividualId> dropping;
        play(game, quick ? 3072 : 1024, [&](Engine& g, const Command* c) {
            g.take_events();
            g.take_audio();
            g.take_transitions();
            if (dropping) {
                const auto ant = g.individual(*dropping);
                if (ant && ant->load == Load::none && ant->cell.plane == Plane::black_nest)
                    ++delivered;
                dropping.reset();
            }
            if (!c) return;
            walks += std::holds_alternative<Walk>(*c);
            pickups += std::holds_alternative<PickUp>(*c);
            returns += std::holds_alternative<Drop>(*c);
            if (std::holds_alternative<Drop>(*c)) {
                const auto ant = g.individual(g.state().player.body).value();
                if (ant.load == Load::food) dropping = ant.id;
            }
            recruits += std::holds_alternative<Recruit>(*c);
            answers += g.pending().has_value();
        });
        std::cout << (type == GameType::quick ? "Quick " : "Full ")
                  << (!game.over() ? "limit" : game.black_won() ? "won" : "lost")
                  << " at " << game.state().step << ", walks " << walks << ", pickups " << pickups
                  << ", drops " << returns << ", recruits " << recruits << ", answers " << answers << std::endl;
        if (!walks || !pickups || !delivered || !recruits || game.pending() || (quick && !answers))
            throw std::runtime_error("Incomplete foraging scenario");
    }
}
