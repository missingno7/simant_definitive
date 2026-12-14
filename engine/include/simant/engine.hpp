#pragma once

#include <cstddef>
#include <memory>
#include <span>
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
    friend struct EngineTestAccess;
    friend struct SaveAccess;
    explicit Engine(std::unique_ptr<Simulation>, std::uint64_t);
    std::unique_ptr<Simulation> game_;
    std::uint64_t remainder_{};
    bool finish_step(const Pending*);
    bool running() const;
    void answer(const Patch*);
};

}  // namespace simant
