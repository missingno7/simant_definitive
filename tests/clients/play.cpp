#include <simant/engine.hpp>
#include <algorithm>
#include <cstdlib>
#include <functional>
#include <stdexcept>

using namespace simant;

namespace {
Command answer(const Engine& game, Decision d) {
    if (d.kind != Decision::Kind::relocation) return Acknowledge{d.id};
    const auto yard = game.yard();
    for (unsigned x = 0; x < yard.size(); ++x)
        for (unsigned y = 0; y < yard[x].size(); ++y)
            if (yard[x][y].black) return Relocate{d.id, {int(x), int(y)}};
    throw std::runtime_error("No surviving colony for relocation");
}

// Search expanding squares for a food source or a way home.
std::optional<Command> forage(const Engine& game, Individual ant) {
    const auto here = ant.cell;
    if (ant.load != Load::none && here.plane == Plane::black_nest) {
        for (int y = 2; y < 64; ++y)
            for (int x = 0; x < 64; ++x) {
                Drop drop{{here.plane, x, y}};
                const auto cell = game.inspect(drop.at).value();
                if (cell.terrain == Terrain::tunnel && cell.food < 4 && !cell.occupant &&
                    game.can(drop) == Admission::allowed) return drop;
            }
        return {};
    }
    for (int r = 0; r < 128; ++r)
        for (int y = std::max(0, here.y-r); y <= std::min(63, here.y+r); ++y)
            for (int x = std::max(0, here.x-r); x <= std::min(127, here.x+r); ++x) {
                if (std::max(std::abs(x-here.x), std::abs(y-here.y)) != r) continue;
                const Location at{Plane::surface, x, y};
                const auto cell = game.inspect(at).value();
                if (ant.load != Load::none) {
                    if (cell.entrance && cell.entrance->colony == Side::black) return Walk{at};
                } else if (cell.food && game.can(PickUp{at}) == Admission::allowed) {
                    if (here.plane == at.plane && r <= 1) return PickUp{at};
                    if (game.can(Walk{at}) == Admission::allowed) return Walk{at};
                }
            }
    return {};
}
} // namespace

// Both executables run this player. Observe before each input, at periodic
// checkpoints and at the final boundary (null command).
void play(Engine& game, unsigned limit, const std::function<void(Engine&, const Command*)>& observe) {
    auto issue = [&](Command command) {
        const auto expected = game.can(command);
        observe(game, &command);
        if (game.apply(command) != expected || expected != Admission::allowed)
            throw std::runtime_error("Player order refused or inconsistent with can()");
    };
    for (unsigned n = 0; ; ++n) {
        while (auto d = game.pending()) issue(answer(game, *d));
        if (game.over() || n == limit) break;
        if (n % 64 == 0) observe(game, nullptr);
        const auto p = game.state().player;
        const auto ant = game.individual(p.body);
        if (ant && !p.destination) {
            if (game.can(QueenDropOrLift{}) == Admission::allowed) issue(QueenDropOrLift{});
            else if (game.can(FoundNest{}) == Admission::allowed) issue(FoundNest{});
            else if (ant->caste == Caste::new_queen && !p.nest_started)
                issue(Dig{{Plane::black_nest, ant->cell.x, 5}});
            else {
                if (!p.followers && game.state().black.workers > 1) issue(Recruit{RecruitCount::five});
                if (const auto order = forage(game, *ant)) issue(*order);
            }
        }
        if (!game.step() && !game.pending()) throw std::runtime_error("Unexpected idle step");
    }
    observe(game, nullptr);
}
