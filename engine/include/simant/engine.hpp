#pragma once

#include <utility>

#include "simant/step.hpp"

namespace simant {

struct EngineSeeds {
    u32 generation;
    u16 simulation;
    u32 runtime;
};

class Engine {
  public:
    Engine(i16 type, EngineSeeds seeds, const Array<i16, 64>& sine);

    // Walk or perform the contextual action at a local cell.
    // Returns true only for the request to center on the player.
    bool order(Location cell, bool interact);
    bool step(LessonInput lesson = {});
    std::vector<Event> take_events() { return std::exchange(game_.events, {}); }
    std::vector<AudioRequest> take_audio() { return std::exchange(game_.audio, {}); }
    std::optional<Decision> pending() const;
    bool choose_patch(std::uint64_t id, int x, int y);
    bool acknowledge(std::uint64_t id);
    bool over() const { return game_.over != 0; }
    bool black_won() const { return game_.black_won != 0; }
    // Elapsed logical Mac ticks. A shorter interval runs the same steps faster.
    static constexpr std::uint32_t normal = 9;
    std::uint64_t advance(std::uint32_t elapsed, std::uint32_t interval = normal);
    std::uint64_t state_hash() const;
    std::vector<Individual> individuals() const { return identity::individuals(game_); }
    std::optional<Individual> individual(IndividualId id) const;
    std::vector<Transition> take_transitions() { return identity::drain(game_); }

  private:
    friend struct EngineTestAccess;
    Simulation game_;
    std::uint64_t remainder_{};
    bool finish_step(LessonInput, const Pending*);
    bool running() const;
};

}  // namespace simant
