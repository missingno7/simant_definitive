#include "simant/engine.hpp"
#include <utility>
#include "simant/step.hpp"
#include "simant/world_generation.hpp"
#include "simant/yard.hpp"

namespace simant {

// recon: NewGame (src/startup/game_session.c), SeedRRand (src/simulation/random.c)
Engine::Engine(GameType type, EngineSeeds seeds, const SineTable& sine)
    : game_(std::make_unique<Simulation>()) {
    if (type < GameType::tutorial || type > GameType::experimental)
        throw std::invalid_argument("NewGame: unsupported scenario");
    auto& g = *game_;
    for (std::size_t i = 0; i < sine.size(); ++i) g.sine[i] = i16::wrap(sine[i]);
    identity::begin(g);
    seed_runtime(g, u32::wrap(seeds.generation), u32::wrap(seeds.generation));
    generate_game(g, i16::wrap(static_cast<int>(type)));
    g.sim.seed(u16::wrap(seeds.simulation));
    g.runtime = RuntimeRng(u32::wrap(seeds.runtime));
}

// recon: GenerateTutorial (src/simulation/world_generation.c)
// recon: SpecialTutorialInit, InitSimVars (simantw_recon/src/recovered/tu_antedit_8E56_9248, tu_simtwo_5A70)
Engine Engine::practice_colonies(std::uint32_t generation, std::uint32_t reseed_tick,
                                 const SineTable& sine) {
    auto g = std::make_unique<Simulation>();
    for (std::size_t i = 0; i < sine.size(); ++i) g->sine[i] = i16::wrap(sine[i]);
    identity::begin(*g);
    seed_runtime(*g, u32::wrap(generation), u32::wrap(generation));
    g->controls.lay_down_queen = 1;
    generate_tutorial(*g, {g->mac_time(), {}});
    g->player.warn_health = g->warn_black_health = 30;
    g->red.swarm_count = g->black.swarm_count = 0;
    g->red.stored_queens = g->black.stored_queens = 0;
    seed_sim(*g, u32::wrap(reseed_tick));
    return Engine(std::move(g), 0);
}

Engine::~Engine() = default;
Engine::Engine(Engine&&) noexcept = default;
Engine& Engine::operator=(Engine&&) noexcept = default;
Engine::Engine(const Engine& other)
    : game_(std::make_unique<Simulation>(*other.game_)), remainder_(other.remainder_) {}
Engine& Engine::operator=(const Engine& other) { return *this = Engine(other); }

bool Engine::over() const { return game_->over != 0; }
bool Engine::black_won() const { return game_->black_won != 0; }
std::vector<Event> Engine::take_events() { return std::exchange(game_->events, {}); }
std::vector<AudioRequest> Engine::take_audio() { return std::exchange(game_->audio, {}); }
std::vector<Transition> Engine::take_transitions() { return identity::drain(*game_); }
std::vector<Individual> Engine::individuals() const { return identity::individuals(*game_); }

// recon: main (src/startup/main.c)
bool Engine::running() const {
    return !game_->pending && !game_->over && (!game_->clocks.paused || (game_->player.move && game_->controls.tool < 10));
}

// recon: main (src/startup/main.c), DoAntSim (src/simulation/surface_ants.c)
bool Engine::step() {
    if (!running()) return false;
    ++game_->clocks.iteration;
    return finish_step(nullptr);
}

// recon: DoAntSim (src/simulation/surface_ants.c)
bool Engine::finish_step(const Pending* resume) {
    const auto lesson = resume ? resume->lesson : game_->exercise;
    do_ant_sim(*game_, {game_->mac_time(), lesson}, resume);
    if (game_->pending && game_->pending->resume != Pending::Resume::complete) {
        game_->pending->lesson = lesson;
        return false;
    }
    if (game_->yard.boy_message && game_->mac_time() > game_->yard.boy_message_count)
        game_->yard.boy_message = 0;
    return true;
}

std::optional<Decision> Engine::pending() const {
    if (game_->pending) return game_->pending->decision;
    return {};
}

// recon: SpecialXfer (src/ui/yellow_commands.c)
// recon: DrawSimPayoff, EndGameDialog (src/ui/scenario_dialogs.c)
void Engine::answer(const Patch* patch) {
    const auto resume = *game_->pending;
    game_->pending.reset();
    if (patch) relocate(*game_, i16::wrap(patch->x), i16::wrap(patch->y));
    if (resume.decision.kind != Decision::Kind::result) finish_step(&resume);
    if (!running() && (!game_->pending || game_->pending->resume == Pending::Resume::complete))
        remainder_ = 0;
}

std::uint64_t Engine::advance(std::uint32_t elapsed, std::uint32_t interval) {
    if (!interval) throw std::invalid_argument("Engine: step interval must be positive");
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
    if (id == IndividualId{}) return {};
    for (const auto& row : game_->identities.rows)
        for (const auto& tag : row) {
            if (tag.body.id == id) return tag.body;
            if (tag.brood.id == id) return tag.brood;
        }
    for (const auto& tile : game_->identities.tiles) {
        if (tile.tag.body.id == id) return tile.tag.body;
        if (tile.tag.brood.id == id) return tile.tag.brood;
    }
    return {};
}

}  // namespace simant
