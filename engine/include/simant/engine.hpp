#pragma once

#include <cstddef>
#include <memory>
#include <span>
#include <stdexcept>
#include <utility>
#include <variant>
#include "simant/audio.hpp"
#include "simant/state.hpp"

namespace simant {

struct Simulation;
struct Pending;

enum class LoadError {
    bad_magic, unsupported_version, wrong_size, bad_checksum, different_content,
    invalid_encoding, invalid_world, invalid_list, invalid_order, invalid_actor,
    invalid_identity, invalid_decision
};

// An unsupported scenario or a zero advance interval throws std::invalid_argument.
// Command refusals return Admission, invalid saves return LoadError, and missing
// observations return nullopt. Undrained output makes save throw std::logic_error.
// Internal invariant violations also throw std::logic_error. Allocation errors propagate.
// After a move the source may be destroyed or assigned a new game.
class Engine {
  public:
    Engine(GameType, EngineSeeds, const SineTable&);
    // The populated Full Game exercise is separate from the guided lessons.
    static Engine practice_colonies(std::uint32_t generation, std::uint32_t reseed_tick,
                                    const SineTable&);
    ~Engine();
    Engine(const Engine&);
    Engine& operator=(const Engine&);
    Engine(Engine&&) noexcept;
    Engine& operator=(Engine&&) noexcept;

    // Synchronous commands between steps. Refusal changes neither state nor outputs.
    // Resolve intent at this boundary. Use can/apply for the resulting order, including refusals.
    Command default_action(Location, Intent = Intent::interact) const;
    bool player_at(Location) const;
    Admission can(const Command&) const;
    Admission apply(const Command&);
    bool step();
    // Logical ticks per step. A shorter interval runs the same steps faster.
    static constexpr std::uint32_t normal = 9;
    std::uint64_t advance(std::uint32_t elapsed, std::uint32_t interval = normal);
    std::uint64_t state_hash() const;

    // Drain events, audio and transitions first. Supply the original sine table on load.
    std::vector<std::byte> save() const;
    static std::variant<Engine, LoadError> load(std::span<const std::byte>, const SineTable&);

    // Independent values describing the same boundary until the next command or step.
    GameState state() const;
    Statistics statistics() const;
    YardMap yard() const;
    std::optional<CellInfo> inspect(Location) const;
    std::optional<PlaneSnapshot> plane(Plane) const; // local planes only, see yard() for patches
    std::optional<Decision> pending() const;
    bool over() const;
    bool black_won() const;
    std::vector<Individual> individuals() const;
    std::optional<Individual> individual(IndividualId id) const;
    std::vector<Event> take_events();
    std::vector<AudioRequest> take_audio();
    std::vector<Transition> take_transitions();

  private:
    static std::variant<Engine, LoadError> validated_load(std::unique_ptr<Simulation>&&, std::uint64_t);
    friend std::variant<Engine, LoadError> finish_load(std::unique_ptr<Simulation>&& game, std::uint64_t credit) {
        return validated_load(std::move(game), credit);
    }
    explicit Engine(std::unique_ptr<Simulation>, std::uint64_t);
    std::unique_ptr<Simulation> game_;
    std::uint64_t remainder_{};
    bool finish_step(const Pending*);
    bool running() const;
    void answer(const Patch*);
};

}  // namespace simant
