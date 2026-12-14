#include <simant/engine.hpp>
#include <chrono>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace simant;

namespace {
struct Rect { Plane plane; int x, y, width, height; };

std::string render(const Engine& game, Rect r) {
    std::ostringstream out;
    const auto yard = game.yard();
    const auto bodies = game.individuals();
    for (int y = r.y; y < r.y + r.height; ++y) {
        for (int x = r.x; x < r.x + r.width; ++x) {
            if (r.plane == Plane::yard) {
                const auto& p = yard.at(unsigned(x)).at(unsigned(y));
                out << (p.current ? '*' : ' ') << "ykstcf"[int(p.kind)] << p.black << '/' << p.red;
                if (p.human) out << 'H';
                if (p.dog) out << 'D';
                continue;
            }
            const Location at{r.plane, x, y};
            const auto c = game.inspect(at).value();
            out << ' ' << ".:#Wpr_+g~%ON!X"[int(c.terrain)] << c.food;
            if (c.scent) {
                const auto& s = *c.scent;
                out << '[' << s.black_home << ',' << s.black_trail << ',' << s.red_home
                    << ',' << s.red_trail << ',' << s.alarm << ']';
            }
            if (c.occupant) out << '@' << std::uint64_t(c.occupant->id);
            if (c.creature) out << 'C' << int(c.creature->species) << '#' << std::uint64_t(c.creature->id);
            // Include overlapping, carried and non-tile actors, especially the spider.
            for (const auto& a : bodies)
                if (a.cell == at && (!c.occupant || a.id != c.occupant->id) &&
                    (!c.creature || a.id != c.creature->id))
                    out << '+' << int(a.kind) << '#' << std::uint64_t(a.id);
        }
        out << '\n';
    }
    return out.str();
}

void views(const Engine& game, Rect left, Rect right) {
    const auto hash = game.state_hash();
    const auto a = render(game, left);
    const auto b = render(game, right);
    if (b != render(game, right) || a != render(game, left) || game.state_hash() != hash)
        throw std::runtime_error("Views influenced each other or the game");
    std::cout << "Step " << game.state().step << '\n' << a << '\n' << b << '\n';
}

void measure(Engine game, Plane plane) {
    using Clock = std::chrono::steady_clock;
    constexpr int steps = 16;
    const int width = plane == Plane::surface ? 128 : 64;
    double single = 0, bulk = 0;
    for (int n = 0; n < steps; ++n) {
        if (!game.step()) throw std::runtime_error("Scan step interrupted");
        const auto hash = game.state_hash();
        const auto start = Clock::now();
        std::vector<CellInfo> cells;
        cells.reserve(unsigned(width * 64));
        for (int y = 0; y < 64; ++y)
            for (int x = 0; x < width; ++x)
                cells.push_back(game.inspect({plane, x, y}).value());
        const auto mid = Clock::now();
        const auto snapshot = game.plane(plane).value();
        const auto end = Clock::now();
        single += std::chrono::duration<double, std::micro>(mid - start).count();
        bulk += std::chrono::duration<double, std::micro>(end - mid).count();
        if (snapshot.width != width || snapshot.height != 64 || snapshot.cells != cells ||
            hash != game.state_hash()) throw std::runtime_error("Plane observation mismatch");
    }
    std::cout << "Plane " << int(plane) << ", " << width * 64 << " cells, inspect "
              << single / steps << " us, bulk " << bulk / steps << " us per step\n";
}
} // namespace

void run(const SineTable& sine) {
    Engine game(GameType::quick, {2, 12345, 305419896}, sine);
    if (game.plane(Plane::yard) || game.plane(static_cast<Plane>(99)))
        throw std::runtime_error("Unexpected local plane");
    const auto pin = game.individual(game.state().player.body).value().cell;
    views(game, {pin.plane, pin.x, pin.y, 3, 2}, {Plane::yard, 0, 0, 12, 16});
    if (game.advance(37 * Engine::normal) != 37) throw std::runtime_error("Missed viewing step");
    views(game, {Plane::black_nest, 28, 1, 10, 4}, {Plane::red_nest, 30, 2, 8, 5});
    views(game, {Plane::surface, 0, 0, 4, 3}, {Plane::surface, 125, 62, 3, 2});
    const auto surface = game.plane(Plane::surface).value();
    std::optional<Rect> food, scent;
    for (const auto& c : surface.cells) {
        const auto& s = c.scent.value();
        const Rect tile{c.at.plane, c.at.x, c.at.y, 1, 1};
        if (c.food) food = tile;
        if (s.black_home || s.black_trail || s.red_home || s.red_trail || s.alarm) scent = tile;
    }
    if (!food || !scent) throw std::runtime_error("Missing nonzero viewer samples");
    views(game, *food, *scent);
    for (auto plane : {Plane::surface, Plane::black_nest, Plane::red_nest}) measure(game, plane);
}
