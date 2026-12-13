#include "headless.hpp"
#include "simant/observe.hpp"
#include "simant/presentation.hpp"
#include "simant/session_resources.hpp"

#include <algorithm>
#include <random>
#include <type_traits>

namespace headless {
using namespace simant;
namespace {
using Kind = Command::Kind;

// A writing observer cannot be substituted at either observation boundary.
[[maybe_unused]] void write_observer(Game& g, std::uint32_t) { ++g.clocks.game_time; }
static_assert(!std::is_constructible_v<Check, decltype(&write_observer)>);

void query(const Game& g, std::minstd_rand& random) {
    using Task = std::function<void()>;
    std::vector<Task> tasks = {
        [&] { (void)logical_view(g); },
        [&] { (void)progress(g); },
        [&] { (void)information(g, true); },
        [&] { (void)information(g); },
        [&] { (void)glossary_link("CHITIN"); },
        [&] { (void)player_status(g); },
        [&] { (void)colony_status(g, Side::black); },
        [&] { (void)colony_status(g, Side::red); },
        [&] { (void)allocation(g, AllocationKind::behavior); },
        [&] { (void)allocation(g, AllocationKind::caste); },
        [&] { (void)overview(g); },
        [&] { (void)standing(g); },
        [&] { (void)tutorial(g); },
        [&] { (void)notifications(g); },
        [&] { (void)pending_request(g); },
        [&] { (void)game_choices(g); },
        [&] { (void)save_choices(g, random() % 2 != 0); },
        [&] { (void)last_inspection(g); },
        [&] { (void)tools(g); },
    };
    for (int i = 0; i < 10; ++i)
        tasks.emplace_back([&, i] { (void)history_series(g, static_cast<Series>(i)); });

    // Each call can see a different camera. Nothing here becomes a command.
    auto camera = [&](int plane) {
        const int zoom = 1 + static_cast<int>(random() % 6);
        const int width = 300 + static_cast<int>(random() % 3600);
        const int height = 200 + static_cast<int>(random() % 1900);
        const int extent = plane == 2 || plane == 3 ? 64 : 128;
        const int cols = std::min(extent, width / (16 * zoom));
        const int rows = std::min(64, height / (16 * zoom));
        const auto x = i16::wrap(random() % static_cast<unsigned>(extent + 1 - cols));
        const auto y = i16::wrap(random() % static_cast<unsigned>(65 - rows));
        return scene::Rect{x, y, i16::wrap(cols), i16::wrap(rows)};
    };
    for (int plane = 1; plane <= 3; ++plane) {
        tasks.emplace_back([&, plane] {
            const auto x = i16::wrap(random() % (plane == 1 ? 128u : 64u));
            const auto y = i16::wrap(random() % 64);
            const auto p = i16::wrap(plane);
            if (inspect_cell(g, p, x, y).plane != p) throw Fault("missing cell");
            for (const auto& action : cell_actions(g, p, x, y))
                if (!availability(g, action.command).allowed()) throw Fault("unavailable cell action");
        });
        tasks.emplace_back([&, plane] {
            const auto viewport = camera(plane);
            const auto scene = scene::world(g, i16::wrap(plane), viewport);
            if (scene.empty()) throw Fault("missing local scene");
            for (const auto& entry : scene) {
                if ((entry.layer == scene::Layer::life || entry.layer == scene::Layer::actor) && !entry.actor)
                    throw Fault("missing actor identity");
                if (auto resource = std::get_if<scene::Resource>(&entry.content); resource && resource->message)
                    (void)resolve(g, *resource->message);
            }
            (void)scene::edit_ribbon(g, viewport);
        });
    }
    for (int mode = 1; mode <= 8; ++mode)
        tasks.emplace_back([&, mode] { (void)scene::map(g, i16::wrap(mode), camera(mode)); });
    for (int mode = 0; mode <= 3; ++mode)
        tasks.emplace_back([&, mode] { (void)scene::yard_overview(g, i16::wrap(mode)); });

    // Include every query on every pass and choose extra calls with replacement.
    const auto size = tasks.size();
    const auto repeats = random() % size;
    tasks.reserve(size + repeats);
    for (std::size_t i = 0; i < repeats; ++i) tasks.push_back(tasks[random() % size]);
    std::shuffle(tasks.begin(), tasks.end(), random);
    for (const auto& task : tasks) task();
}

}  // namespace

void play(const std::filesystem::path& assets, SessionSeeds seeds, i16 mode,
          std::span<const Input> inputs, std::uint32_t steps, bool observe,
          const Check& after_step, const Check& after_pass) {
    auto storage = std::make_unique<Game>();
    Game& game = *storage;
    resources::prepare_session(game, assets);
    AudioTrace trace;
    game.audio_trace = &trace;
    Command start{Kind::new_game, mode};
    start.startup = seeds;
    submit(game, start);
    SaveBytes saved;
    std::minstd_rand random(229);
    auto extra = [&] {
        if (observe && random() % 4 == 0) query(game, random);
    };
    Boundary head{};
    auto& [completed, idle] = head;
    while (completed < steps) {
        if (idle > 4096) throw Fault("paused without a step");
        std::optional<Command> chooser;
        if (observe) query(game, random);
        while (!inputs.empty() && inputs.front().first == head) {
            Command cmd = inputs.front().second;
            inputs = inputs.subspan(1);
            if (cmd.kind == Kind::new_game) chooser = cmd;
            else if (cmd.kind == Kind::yard_relocate_after_death) queue_relocation(game, cmd);
            else {
                if (cmd.kind == Kind::save || cmd.kind == Kind::load) cmd.buffer = &saved;
                if (cmd.kind == Kind::center_tile) cmd.plane = logical_view(game).plane;
                if (cmd.kind == Kind::dialog_save_decision)
                    cmd = confirm_changes(game, true).value().choice(Answer::cancel).command;
                submit(game, cmd);
            }
            extra();
        }
        if (begin_pass(game)) {
            extra();
            if (const auto request = pending_request(game)) {
                if (request->kind != RequestKind::result || !chooser) throw Fault("unexpected decision");
                auto dismiss = request->choice(Answer::proceed).command;
                dismiss.elapsed = request->ticks;
                submit(game, dismiss);
                submit(game, *chooser);
            } else if (chooser) throw Fault("missing game result");
            idle = 0;
            after_step(game, ++completed);
        } else ++idle;
        if (completed != steps) finish_pass(game);
        else if (!inputs.empty() && inputs.front().first == head &&
                 inputs.front().second.kind == Kind::dialog_save_decision && !inputs.front().second.value) {
            finish_pass(game);
            submit(game, confirm_changes(game, true).value().choice(Answer::discard).command);
            inputs = inputs.subspan(1);
        }
        extra();
        after_pass(game, completed);
        game.audio.clear();
        trace.calls.clear();
    }
    if (!inputs.empty()) throw Fault("unapplied headless commands");
}
}  // namespace headless
