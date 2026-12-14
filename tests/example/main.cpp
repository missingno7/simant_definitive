#include <simant/engine.hpp>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace simant;

namespace {
SineTable read_sine(const char* path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error(std::string("Cannot open ") + path);
    SineTable sine{};
    for (auto& sample : sine)
        if (!(input >> sample)) throw std::runtime_error("Expected 64 signed sine samples");
    std::string extra;
    if (input >> extra) throw std::runtime_error("Extra data after sine samples");
    return sine;
}

void issue(Engine& game, const Command& command) {
    const auto admission = game.can(command);
    if (admission != Admission::allowed)
        throw std::runtime_error("Command refused, Admission " + std::to_string(int(admission)));
    if (game.apply(command) != admission)
        throw std::runtime_error("Admission changed between can and apply");
}

// Keep watching the original ant, even after the player changes bodies.
struct Watch {
    IndividualId ant;
    bool released{}, walk_ended{};
    std::optional<Location> position{};

    void read(Engine& game) {
        for (const auto& event : game.take_events()) {
            if (event.subject != ant) continue;
            if (const auto* end = std::get_if<OrderEnded>(&event.data)) {
                walk_ended = end->outcome == OrderOutcome::exchange;
                std::cout << "Step " << event.step << " ended the order for ("
                          << end->goal.x << ", " << end->goal.y << ")\n";
            }
        }
        for (const auto& change : game.take_transitions()) {
            if (change.subject != ant) continue;
            if (change.change == Change::created) position = change.to;
            if (change.change == Change::moved || change.change == Change::relocated ||
                change.change == Change::changed_plane) {
                if (position != change.from)
                    throw std::runtime_error("Missed a segment of the ant's path");
                position = change.to;
            }
            if (change.change == Change::released_control) {
                released = true;
                std::cout << "Released ant " << std::uint64_t(ant) << " at ("
                          << change.from.x << ", " << change.from.y << ")\n";
            }
            if (change.change == Change::removed)
                throw std::runtime_error("Watched ant disappeared during the demonstration");
        }
        game.take_audio(); // This client is silent. Drain even when ignoring playback.
        if (position != game.individual(ant).value().cell)
            throw std::runtime_error("Tracked position disagrees with the live ant");
    }
};

char symbol(const CellInfo& cell) {
    if (cell.occupant) return cell.occupant->colony == Side::black ? 'b' : 'r';
    if (cell.creature) return 'c';
    if (cell.entrance) return 'O';
    if (cell.food) return '*';
    if (cell.pebble) return 'o';
    if (cell.obstacle || cell.terrain == Terrain::soil) return '#';
    return '.';
}

void print_map(const Engine& game, Location center) {
    const auto map = game.plane(center.plane).value();
    const int left = std::max(0, center.x - 16);
    const int top = std::max(0, center.y - 5);
    std::cout << "Around the watched ant (@) at (" << center.x << ", " << center.y
              << ")   b/r colonies   c creature   O entrance   * food   o pebble   # blocked\n";
    for (int y = top; y < std::min(top + 11, map.height); ++y) {
        for (int x = left; x < std::min(left + 33, map.width); ++x) {
            const auto& cell = map.cells.at(std::size_t(y * map.width + x));
            std::cout << (cell.at == center ? '@' : symbol(cell));
        }
        std::cout << '\n';
    }
}

Engine round_trip(const Engine& game, const SineTable& sine) {
    const auto bytes = game.save();
    auto result = Engine::load(bytes, sine);
    if (const auto* error = std::get_if<LoadError>(&result))
        throw std::runtime_error("Load failed, LoadError " + std::to_string(int(*error)));
    auto restored = std::get<Engine>(std::move(result));
    if (restored.save() != bytes)
        throw std::runtime_error("Save changed on reload");
    std::cout << "Restored " << bytes.size() << " bytes at step " << restored.state().step << '\n';
    return restored;
}

void run(const SineTable& sine) {
    Engine game(GameType::quick, {2, 12345, 305419896}, sine);
    Watch watch{game.state().player.body};
    watch.read(game); // Consume generation before giving the first order.

    issue(game, Recruit{RecruitCount::five});
    issue(game, game.default_action({Plane::surface, 82, 15}, Intent::travel));
    if (!game.step()) throw std::runtime_error("Opening step interrupted");
    watch.read(game);

    const auto spider = game.state().spider.value().id;
    issue(game, Exchange{spider});
    watch.read(game);
    const auto ant = game.individual(watch.ant).value();
    if (!watch.released || !watch.walk_ended || ant.controlled || game.state().player.body != spider)
        throw std::runtime_error("Expected control to pass from the walking ant to the spider");
    std::cout << "Controlling spider " << std::uint64_t(spider) << '\n';

    game = round_trip(game, sine);
    if (game.individual(watch.ant) != ant)
        throw std::runtime_error("Ant changed across reload");

    // This short script expects uninterrupted play. An interactive client
    // would ask the player to resolve pending() before advancing again.
    const auto completed = game.advance(32 * Engine::normal);
    watch.read(game);
    if (completed != 32 || game.pending() || game.over())
        throw std::runtime_error("Unexpected stop during Quick Game");
    const auto state = game.state();
    const auto stats = game.statistics();
    std::cout << "Step " << state.step << ", black adults " << state.black.adults
              << ", red adults " << state.red.adults << ", eggs laid " << stats.eggs_laid
              << ", score " << stats.score << '\n';
    print_map(game, watch.position.value());
}
} // namespace

int main(int argc, char** argv) try {
    // CTest runs the shared decoder first. A standalone caller can supply its file directly.
    if (argc > 2) throw std::runtime_error("Usage: simant_example [sine.txt]");
    if (argc == 1 && !std::getenv("SIMANT_ASSETS")) {
        std::cerr << "Pass sine.txt or set SIMANT_ASSETS for the CTest fixture\n";
        return 77;
    }
    run(read_sine(argc == 2 ? argv[1] : "sine.txt"));
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
