#include <simant/engine.hpp>
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <unordered_map>

using namespace simant;

namespace {
void panel(const char* label, const ColonyInfo& c) {
    std::cout << label << " adults " << c.adults << " workers " << c.workers << " soldiers "
              << c.soldiers << " queens " << c.queens << " eggs " << c.eggs << " larvae "
              << c.larvae << " pupae " << c.pupae << " food " << c.food << " health " << c.health
              << " forage/dig/nurse " << c.jobs.foraging << '/' << c.jobs.digging << '/' << c.jobs.nursing
              << " colonies " << c.colonies << '\n';
}

void graphs(const Statistics& stats) {
    if (stats.history.size() < 2) throw std::runtime_error("Need multiple history samples");
    using H = HistoryPoint;
    auto plot = [&](const char* name, int H::* field) {
        int peak = 0;
        for (auto& h : stats.history) peak = std::max(peak, h.*field);
        std::cout << name << ' ';
        for (auto& h : stats.history)
            std::cout << " .:-=+*#%@"[std::max(0, h.*field) * 9 / std::max(1, peak)];
        std::cout << " peak " << peak << '\n';
    };
    plot("Black ants", &H::black_population);
    plot("Red ants", &H::red_population);
    plot("Black food", &H::black_food);
    plot("Red food", &H::red_food);
    plot("Black health", &H::black_health);
    plot("Red health", &H::red_health);
    plot("Surface food", &H::surface_food);
    plot("Eaten", &H::black_eaten);
    plot("Expired", &H::black_expired);
    plot("Killed", &H::black_killed);
}

struct Position { Plane plane; double x, y; };
Position sample(const Transition& t, double fraction) {
    if (t.change != Change::moved) return {t.to.plane, double(t.to.x), double(t.to.y)};
    if (t.from.plane != t.to.plane) throw std::runtime_error("Cross-plane walk");
    return {t.to.plane, t.from.x + (t.to.x - t.from.x) * fraction,
                       t.from.y + (t.to.y - t.from.y) * fraction};
}
} // namespace

void run(const SineTable& sine) {
    Engine game(GameType::quick, {5, 12345, 305419896}, sine);
    // Approach a pit to exercise an actual predation relocation.
    for (const auto& a : game.individuals())
        if (a.kind == Species::antlion && game.apply(Walk{a.cell}) == Admission::allowed) break;
    std::unordered_map<IndividualId, Location> positions;
    unsigned walks = 0, cuts = 0, crossings = 0, intermediate = 0, snapped = 0;
    for (unsigned n = 0; n <= 768; ++n) {
        if (n && !game.step()) throw std::runtime_error("Statistics step interrupted");
        std::unordered_map<IndividualId, std::vector<Transition>> paths;
        for (const auto& t : game.take_transitions()) {
            const auto id = t.subject;
            if (t.change == Change::created) {
                if (!positions.emplace(id, t.to).second) throw std::runtime_error("Duplicate creation");
            } else if (t.change == Change::removed) {
                if (!positions.erase(id)) throw std::runtime_error("Unknown removal");
            } else if (t.change == Change::moved || t.change == Change::relocated ||
                       t.change == Change::changed_plane) {
                if (positions.at(id) != t.from) throw std::runtime_error("Missing segment");
                positions.at(id) = t.to;
                paths[id].push_back(t);
                walks += t.change == Change::moved;
                cuts += t.change == Change::relocated;
                crossings += t.change == Change::changed_plane;
            }
        }
        // Split a step equally among successive motions of the same body.
        for (const auto& [id, path] : paths) {
            for (std::size_t frame = 1; frame <= 4; ++frame) {
                const auto tick = frame * path.size();
                const auto& t = path[(tick - 1) / 4];
                const auto p = sample(t, double((tick - 1) % 4 + 1) / 4);
                if (tick % 4) {
                    if (t.change == Change::moved && (p.x != t.to.x || p.y != t.to.y)) ++intermediate;
                    if (t.change == Change::relocated) ++snapped;
                }
                if (p.plane != t.to.plane || (t.change != Change::moved &&
                    (p.x != t.to.x || p.y != t.to.y))) throw std::runtime_error("Interpolated a cut");
                if (frame == 4 && positions.contains(id) &&
                    (p.x != positions.at(id).x || p.y != positions.at(id).y))
                    throw std::runtime_error("Wrong last frame");
            }
        }
        const auto roster = game.individuals();
        if (roster.size() != positions.size()) throw std::runtime_error("Missing lifetime change");
        for (auto& a : roster)
            if (positions.at(a.id) != a.cell) throw std::runtime_error("Unexplained position");
        game.take_events();
        game.take_audio();
    }
    const auto state = game.state();
    panel("Black", state.black);
    panel("Red", state.red);
    graphs(game.statistics());
    std::cout << walks << " walks, " << cuts << " relocations, " << crossings << " crossings" << std::endl;
    if (!walks || !cuts || !crossings || !intermediate || !snapped)
        throw std::runtime_error("Missing movement coverage");
}
