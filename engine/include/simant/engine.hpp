#pragma once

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

    // Direct access for admitted core operations until semantic commands land.
    Simulation& simulation() { return game_; }
    const Simulation& simulation() const { return game_; }
    bool step();
    // Elapsed logical Mac ticks. A shorter interval runs the same steps faster.
    static constexpr std::uint32_t normal = 9;
    std::uint64_t advance(std::uint32_t elapsed, std::uint32_t interval = normal);
    std::uint64_t state_hash() const;
    std::vector<Individual> individuals() const { return identity::individuals(game_); }
    std::optional<Individual> individual(IndividualId id) const;
    std::vector<Transition> take_transitions() { return identity::drain(game_); }

  private:
    struct Product final : Simulation {
        Product();
        i32 theme_time;
        i16 theme;
        i32 animal_time(StepTime) const override;
        i32 lesson_time(StepTime) const override;
        u32 audio_tick() const override;
        void on_theme(StepTime) override;
    } game_;
    std::uint32_t remainder_{};
    bool running() const;
};

}  // namespace simant
