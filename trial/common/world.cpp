#include "world.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <unordered_map>

namespace trial {
using namespace simant;

namespace {
int columns(Plane plane) {
    switch (plane) {
    case Plane::surface: return 128;
    case Plane::red_nest:
    case Plane::black_nest: return 64;
    default: throw std::invalid_argument("World image needs a surface or nest");
    }
}

void check(View v) {
    columns(v.plane);
    if (v.width <= 0 || v.height <= 0 || v.zoom <= 0 || v.zoom > 16384 ||
        v.width > 1000000 || v.height > 1000000 ||
        std::abs(double(v.left)) > 1e9 || std::abs(double(v.top)) > 1e9)
        throw std::invalid_argument("Invalid world rectangle or zoom");
}

using Color = std::array<std::uint8_t, 4>;
constexpr Color exterior{32, 41, 44, 255}, ink{27, 31, 39, 255}, red{182, 49, 39, 255},
    gold{255, 202, 63, 255}, food{205, 230, 101, 255}, cream{255, 238, 199, 255};

Color terrain(const CellInfo& cell) {
    // A small decorative variation makes motion across otherwise uniform ground legible.
    const auto [plane, x, y] = cell.at;
    switch (cell.terrain) {
    case Terrain::ground: return (x*37 + y*13 + x*y) % 7 < 2 ?
        Color{139, 158, 109, 255} : Color{146, 165, 115, 255};
    case Terrain::house_floor: return {205, 188, 156, 255};
    case Terrain::rock: return {98, 109, 112, 255};
    case Terrain::wall: return {112, 86, 73, 255};
    case Terrain::pit: return {128, 99, 60, 255};
    case Terrain::rain: return {112, 164, 191, 255};
    case Terrain::tunnel: return {199, 161, 120, 255};
    case Terrain::soil: return {116, 84, 65, 255};
    case Terrain::grass: return {103, 138, 82, 255};
    case Terrain::flooded_tunnel: return {80, 146, 165, 255};
    case Terrain::flooded_soil: return {66, 104, 119, 255};
    case Terrain::entrance: return {86, 68, 51, 255};
    case Terrain::nest_connection: return {156, 124, 91, 255};
    case Terrain::house_obstacle: return {139, 107, 86, 255};
    case Terrain::live_outlet: return gold;
    }
    throw std::logic_error("Unknown terrain");
}

struct Canvas {
    int w, h;
    std::span<std::uint8_t> pixels;
    void row(int x, int y, int end, Color color) {
        if (y < 0 || y >= h) return;
        x = std::max(x, 0);
        end = std::min(end, w);
        if (x >= end) return;
        auto out = pixels.data() + 4*(std::size_t(y)*w + x);
        for (; x < end; ++x) out = std::copy(color.begin(), color.end(), out);
    }
    void square(int x, int y, int size, Color color) {
        for (int j = std::max(y, 0); j < std::min(h, y+size); ++j) row(x, j, x+size, color);
    }
    void disc(int x, int y, int radius, Color c) {
        for (int j = -radius; j <= radius; ++j) {
            const int dx = int(std::sqrt(radius*radius - j*j));
            row(x-dx, y+j, x+dx+1, c);
        }
    }
};

void ground(Canvas& out, View v, const PlaneSnapshot& plane) {
    const int z = v.zoom;
    if (v.left < 0 || v.top < 0 || v.left+v.width > plane.width*z || v.top+v.height > plane.height*z)
        for (int y = 0; y < out.h; ++y) out.row(0, y, out.w, exterior);
    for (int y = std::max(0, v.top/z); y < plane.height && y*z < v.top+out.h; ++y) {
        for (int x = std::max(0, v.left/z); x < plane.width && x*z < v.left+out.w; ++x) {
            const auto& cell = plane.cells[y*plane.width+x];
            const int l = x*z-v.left, t = y*z-v.top;
            out.square(l, t, z, terrain(cell));
            if (cell.entrance) {
                out.disc(l+z/2, t+z/2, z*2/5, cream);
                out.disc(l+z/2, t+z/2, z/3, cell.entrance->colony == Side::black ? ink : red);
            }
            if (cell.pebble) out.disc(l+z/2, t+z/2, z/4, {183, 185, 176, 255});
            if (cell.remains) out.square(l+z/3, t+z/3, std::max(1,z/3), {111, 84, 61, 255});
            for (int i = 0; i < cell.food; ++i)
                out.disc(l+(1+2*(i%2))*z/4, t+(1+2*(i/2))*z/4, z/6, food);
        }
    }
}

struct Marker {
    Individual ant;
    Pixel center;
    bool pinned;
};

std::vector<Marker> markers(const Session& session, View v, double f) {
    if (!std::isfinite(f)) throw std::invalid_argument("Invalid interpolation fraction");
    f = std::clamp(f, 0., 1.);
    // Only the walk after the last discontinuity can reach the current plane.
    std::unordered_map<IndividualId, std::vector<const Transition*>> paths;
    for (const auto& t : session.transitions()) {
        if (t.change == Change::regenerated) paths.clear();
        if (t.change == Change::relocated || t.change == Change::changed_plane)
            paths.erase(t.subject);
        if (t.change == Change::moved) paths[t.subject].push_back(&t);
    }
    std::vector<Marker> result;
    std::optional<Marker> top;
    for (const auto& a : session.engine().individuals()) {
        if (a.cell.plane != v.plane) continue;
        auto p = project(v, a.cell);
        if (auto it = paths.find(a.id); it != paths.end()) {
            const auto& path = it->second;
            const double time = f * path.size();
            const auto segment = std::min(std::size_t(time), path.size()-1);
            const auto& t = *path[segment];
            const auto start = project(v, t.from), end = project(v, t.to);
            p.x = start.x + int(std::round((time-segment)*(end.x-start.x)));
            p.y = start.y + int(std::round((time-segment)*(end.y-start.y)));
        }
        if (p.x < -v.zoom || p.y < -v.zoom || p.x >= v.width+v.zoom || p.y >= v.height+v.zoom) continue;
        if (session.pinned() && session.pinned()->last.id == a.id) top = Marker{a, p, true};
        else result.push_back({a, p, false});
    }
    if (top) result.push_back(*top);
    return result;
}

// Both painting and picking consume the very same opaque shapes.
template<class Disc>
void draw(const Marker& m, int z, Disc disc) {
    const auto& a = m.ant;
    const auto [x,y] = m.center;
    if (m.pinned) {
        disc(x, y, 3*z/4, ink);
        disc(x, y, 2*z/3, gold);
    }
    const Color c = a.controlled ? gold : a.colony == Side::red ? red : ink;
    if (a.kind != Species::ant) {
        constexpr Color colors[]{{104, 67, 133, 255}, {188, 113, 48, 255}, {84, 103, 144, 255},
                                 {83, 145, 66, 255}, {96, 74, 51, 255}};
        const int i = a.kind == Species::spider ? 0 : a.kind == Species::antlion ? 1 :
                      a.kind == Species::sowbug ? 2 : a.kind == Species::caterpillar ? 3 : 4;
        disc(x, y, z*2/5, colors[i]);
        disc(x, y, z/6, cream);
    } else if (a.caste == Caste::brood) {
        disc(x, y, z/4, c);
        disc(x, y, z/6, cream);
    } else {
        const double angle = int(a.direction.value_or(Heading::north)) * 0.7853981633974483;
        const int dx = int(std::round(std::sin(angle)*z/4));
        const int dy = -int(std::round(std::cos(angle)*z/4));
        disc(x-dx, y-dy, z/5, c);
        disc(x, y, z/8, c);
        disc(x+dx, y+dy, a.caste == Caste::soldier ? z/5 : z/6, c);
        if (a.load != Load::none)
            disc(x+dx*2, y+dy*2, z/8, a.load == Load::food ? food : cream);
    }
}
} // namespace

View centered(Location at, int w, int h, int zoom) {
    View v{at.plane, 0, 0, w, h, zoom};
    check(v);
    auto origin = [zoom](int cell, int cells, int size) {
        const int limit = cells*zoom-size;
        if (limit < 0) return limit/2;
        return std::clamp(cell*zoom+zoom/2-size/2, 0, limit);
    };
    v.left = origin(at.x, columns(at.plane), w);
    v.top = origin(at.y, 64, h);
    return v;
}

View camera(const Session& s, int w, int h, int scale) {
    Location at{Plane::surface, 64, 32};
    if (s.pinned()) at = s.pinned()->last.cell;
    else if (s.step() == selection_step) at = worker(s).cell;
    return centered(at, w, h, 24*scale/100);
}

Pixel project(View v, Location at) {
    if (v.plane != at.plane) throw std::invalid_argument("Cannot project a different plane");
    return {at.x*v.zoom+v.zoom/2-v.left, at.y*v.zoom+v.zoom/2-v.top};
}

void render(const Session& session, View v, double f, std::span<std::uint8_t> rgba) {
    check(v);
    if (rgba.size() != std::size_t(v.width)*v.height*4)
        throw std::invalid_argument("World needs width * height * 4 RGBA bytes");
    Canvas out{v.width, v.height, rgba};
    ground(out, v, session.engine().plane(v.plane).value());
    for (const auto& m : markers(session, v, f))
        draw(m, v.zoom, [&](int x, int y, int r, Color c) { out.disc(x, y, r, c); });
}

Hit pick(const Session& session, View v, double f, Pixel p) {
    check(v);
    if (p.x < 0 || p.y < 0 || p.x >= v.width || p.y >= v.height) return {};
    Hit hit;
    const int x = p.x+v.left, y = p.y+v.top;
    if (x >= 0 && y >= 0 && x < columns(v.plane)*v.zoom && y < 64*v.zoom)
        hit.cell = Location{v.plane, x/v.zoom, y/v.zoom};
    for (const auto& m : markers(session, v, f))
        draw(m, v.zoom, [&](int cx, int cy, int r, Color) {
            const long long dx = p.x-cx, dy = p.y-cy;
            if (dx*dx + dy*dy <= r*r) hit.individual = m.ant.id;
        });
    return hit;
}
} // namespace trial
