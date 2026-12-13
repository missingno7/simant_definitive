#include "simant/engine.hpp"
#include "simant/life_tiles.hpp"
#include "simant/orders.hpp"
#include "simant/surface_ants.hpp"
#include "simant/world_generation.hpp"
#include "simant/yard.hpp"

namespace simant {

// recon: NewGame (src/startup/game_session.c), SeedRRand (src/simulation/random.c)
Engine::Engine(i16 type, EngineSeeds seeds, const Array<i16, 64>& sine) {
    auto& g = game_;
    for (std::size_t i = 0; i < sine.size(); ++i) g.sine[i] = sine[i];
    identity::begin(g);
    seed_runtime(g, seeds.generation, seeds.generation);
    generate_game(g, type);
    g.sim.seed(seeds.simulation);
    g.runtime = RuntimeRng(seeds.runtime);
}

// recon: processEdit (src/ui/yellow_commands.c)
bool Engine::order(Location cell, bool interact) {
    if (game_.pending || game_.reject_yellow_command()) return false;
    if (cell.plane < Plane::surface || cell.plane > Plane::red_nest ||
        cell.x < 0 || cell.x >= 128 || cell.y < 0 || cell.y >= 64) return false;
    const auto plane = i16::wrap(static_cast<int>(cell.plane));
    const auto x = i16::wrap(cell.x), y = i16::wrap(cell.y);
    if (!valid_location(plane, x, y)) return false;
    return order_player(game_, plane, x, y, interact);
}

// recon: main (src/startup/main.c)
bool Engine::running() const {
    return !game_.pending && !game_.over && (!game_.clocks.paused || (game_.player.move && game_.controls.tool < 10));
}

// recon: main (src/startup/main.c), DoAntSim (src/simulation/surface_ants.c)
bool Engine::step(LessonInput lesson) {
    if (!running()) return false;
    ++game_.clocks.iteration;
    return finish_step(lesson, nullptr);
}

// recon: DoAntSim (src/simulation/surface_ants.c)
bool Engine::finish_step(LessonInput lesson, const Pending* resume) {
    do_ant_sim(game_, {game_.mac_time(), lesson}, resume);
    if (game_.pending && game_.pending->resume != Pending::Resume::complete) {
        game_.pending->lesson = lesson;
        return false;
    }
    if (game_.yard.boy_message && game_.mac_time() > game_.yard.boy_message_count)
        game_.yard.boy_message = 0;
    return true;
}

std::optional<Decision> Engine::pending() const {
    if (game_.pending) return game_.pending->decision;
    return {};
}

// recon: SpecialXfer (src/ui/yellow_commands.c)
bool Engine::choose_patch(std::uint64_t id, int x, int y) {
    if (!game_.pending || game_.pending->decision.kind != Decision::Kind::relocation ||
        game_.pending->decision.id != id || x < 0 || x >= 12 || y < 0 || y >= 16) return false;
    const auto px = i16::wrap(x), py = i16::wrap(y);
    if (!game_.yard.black[px][py]) return false;
    const auto resume = *game_.pending;
    game_.pending.reset();
    relocate(game_, px, py);
    finish_step(resume.lesson, &resume);
    if (!running() && (!game_.pending || game_.pending->resume == Pending::Resume::complete)) remainder_ = 0;
    return true;
}

// recon: DrawSimPayoff, EndGameDialog (src/ui/scenario_dialogs.c)
bool Engine::acknowledge(std::uint64_t id) {
    if (!game_.pending || game_.pending->decision.id != id ||
        game_.pending->decision.kind == Decision::Kind::relocation) return false;
    const auto resume = *game_.pending;
    game_.pending.reset();
    if (resume.decision.kind == Decision::Kind::payoff) finish_step(resume.lesson, &resume);
    if (game_.over && (!game_.pending || game_.pending->resume == Pending::Resume::complete)) remainder_ = 0;
    return true;
}

std::uint64_t Engine::advance(std::uint32_t elapsed, std::uint32_t interval) {
    // stop: invalid
    if (!interval) throw Fault("Engine: step interval must be positive");
    if (!running()) return 0;
    remainder_ += elapsed;
    std::uint64_t steps = 0;
    while (remainder_ >= interval && running()) {
        remainder_ -= interval;
        if (!step()) return steps; // already paid for the suspended step
        ++steps;
    }
    if (!running()) remainder_ = 0;
    return steps;
}

std::optional<Individual> Engine::individual(IndividualId id) const {
    for (const auto& body : individuals())
        if (body.id == id) return body;
    return {};
}

}  // namespace simant
