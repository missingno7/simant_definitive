#pragma once
#include <simant/engine.hpp>
#include <cstdio>

namespace simant_test {
using namespace simant;
inline bool refused(Engine& game, const Command& command, Admission reason) {
    auto before = game;
    const auto hash = game.state_hash();
    const auto query = game.can(command);
    if (query != reason)
        std::fprintf(stderr, "Command %zu returned %d, expected %d\n", command.index(), int(query), int(reason));
    const auto applied = game.apply(command);
    const bool events = game.take_events() == before.take_events();
    const bool audio = game.take_audio() == before.take_audio();
    const bool transitions = game.take_transitions() == before.take_transitions();
    return reason != Admission::allowed && query == reason && applied == query &&
           game.state_hash() == hash && events && audio && transitions;
}
}  // namespace simant_test
