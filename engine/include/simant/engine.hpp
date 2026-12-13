#pragma once

#include <memory>
#include "simant/audio.hpp"
#include "simant/state.hpp"

namespace simant {

struct Simulation;
struct Pending;

class Engine {
  public:
    Engine(GameType, EngineSeeds, const SineTable&);
    ~Engine();
    Engine(const Engine&);
    Engine& operator=(const Engine&);
    Engine(Engine&&) noexcept;
    Engine& operator=(Engine&&) noexcept;

    // Synchronous commands between steps. Refusal changes neither state nor outputs.
    Admission can(const Command&) const;
    Admission apply(const Command&);
    bool step();
    // Logical ticks per step. A shorter interval runs the same steps faster.
    static constexpr std::uint32_t normal = 9;
    std::uint64_t advance(std::uint32_t elapsed, std::uint32_t interval = normal);
    std::uint64_t state_hash() const;

    // Independent values describing the same boundary until the next command or step.
    GameState state() const;
    Statistics statistics() const;
    YardMap yard() const;
    std::optional<CellInfo> inspect(Location) const;
    std::optional<Decision> pending() const;
    bool over() const;
    bool black_won() const;
    std::vector<Individual> individuals() const;
    std::optional<Individual> individual(IndividualId id) const;
    std::vector<Event> take_events();
    std::vector<AudioRequest> take_audio();
    std::vector<Transition> take_transitions();

  private:
    friend struct EngineTestAccess;
    std::unique_ptr<Simulation> game_;
    std::uint64_t remainder_{};
    bool finish_step(const Pending*);
    bool running() const;
    void answer(const Patch*);
};

}  // namespace simant
