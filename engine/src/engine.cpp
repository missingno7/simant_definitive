#include "simant/engine.hpp"
#include "simant/surface_ants.hpp"
#include "simant/world_generation.hpp"
#include "simant/yard.hpp"

namespace simant {

// recon: NewGame (src/startup/game_session.c), product decisions D12-D15
Engine::Product::Product() {
    rules_ = {
        .always_try_meow = true,
        .finish_crossing = true,
        .omit_fight_frames = true,
        .omit_insanity_frames = true,
        .emit_bark_request = true,
        .omit_tool_pitch = true,
        .omit_chatter_roll = true,
        .automatic_queens = true,
        .skip_dying_scan = true,
        .reject_finished_orders = true,
        .cancel_tools_on_death = true,
        .reset_experiment_body = true,
        .keep_controlled_spider = true,
        .restrict_exchange = true,
        .consume_drop = true,
        .nonzero_yard_seed = true,
        .stop_zero_retry = true,
        .require_queen_space = true,
        .skip_negative_row = true,
        .clip_footprint = true,
        .bound_lion_probes = true,
        .bound_player_probe = true,
        .allow_empty_experiment = true,
    };
}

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

// recon: main (src/startup/main.c), MacTickCount (src/ui/view_dialog_helpers.c)
u32 Engine::Product::audio_tick() const { return u32(clocks.iteration) * 3; }
i32 Engine::Product::animal_time(StepTime) const { return i32(audio_tick() * 3); }
i32 Engine::Product::lesson_time(StepTime time) const { return animal_time(time); }

// recon: TryAntTheme (src/simulation/food_water_counts.c)
void Engine::Product::on_theme(StepTime) {
    if (rotate_theme(theme_time, theme, [&] { return i32(audio_tick()); }))
        effect(*this, "myBeginSong", {theme + 10003, 0x7e});
}

// recon: main (src/startup/main.c)
bool Engine::running() const {
    return !game_.over && (!game_.clocks.paused || (game_.player.move && game_.controls.tool < 10));
}

// recon: main (src/startup/main.c), DoAntSim (src/simulation/surface_ants.c)
bool Engine::step() {
    if (!running()) return false;
    ++game_.clocks.iteration;
    YardInput input{};
    input.action.modifiers = u8{0};
    const i32 now = game_.animal_time({});
    input.action.time.mac = now;
    do_ant_sim(game_, input);
    if (game_.yard.boy_message && now > game_.yard.boy_message_count) game_.yard.boy_message = 0;
    return true;
}

std::uint64_t Engine::advance(std::uint32_t elapsed, std::uint32_t interval) {
    // stop: invalid
    if (!interval) throw Fault("Engine: step interval must be positive");
    if (!running()) return 0;
    std::uint64_t credit = std::uint64_t{remainder_} + elapsed;
    std::uint64_t steps = 0;
    while (credit >= interval && step()) {
        credit -= interval;
        ++steps;
    }
    remainder_ = running() ? static_cast<std::uint32_t>(credit) : 0;
    return steps;
}

std::optional<Individual> Engine::individual(IndividualId id) const {
    for (const auto& body : individuals())
        if (body.id == id) return body;
    return {};
}

}  // namespace simant
