#include "world.hpp"
#include <algorithm>
#include <simant/world_art.hpp>
#include <cstdlib>
#include <cstring>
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
    if (v.width <= 0 || v.height <= 0 || v.zoom < 16 || v.zoom % 16 || v.zoom > 16384 ||
        v.width > 1000000 || v.height > 1000000 ||
        std::abs(double(v.left)) > 1e9 || std::abs(double(v.top)) > 1e9)
        throw std::invalid_argument("Invalid world rectangle or zoom");
}

namespace art = simant::render;

const art::WorldArt& artwork() {
    static const auto bank = [] {
        const auto* path = std::getenv("SIMANT_ASSETS");
        if (!path || !*path) throw std::runtime_error("Set SIMANT_ASSETS to the DOS HCEGANT directory");
        return art::WorldArt(resources::read_database(path, "HCEGANT"));
    }();
    return bank;
}

struct Marker {
    art::Offset motion;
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
        if (a.cell.plane != v.plane || a.form == Form::carried || a.activity == Activity::dormant) continue;
        const auto base = project(v, a.cell);
        auto p = base;
        // Other creatures are already stamped into the terrain.
        if (auto it = paths.find(a.id); it != paths.end() &&
            (a.kind == Species::ant || a.kind == Species::spider)) {
            const auto& path = it->second;
            const double time = f * path.size();
            const auto segment = std::min(std::size_t(time), path.size()-1);
            const auto& t = *path[segment];
            const auto start = project(v, t.from), end = project(v, t.to);
            p.x = start.x + int(std::round((time-segment)*(end.x-start.x)));
            p.y = start.y + int(std::round((time-segment)*(end.y-start.y)));
        }
        // Snap once in source pixels so hit targets and painted motion agree.
        const int factor = v.zoom/16;
        art::Offset motion{a.id, int(std::round(double(p.x-base.x)/factor)),
                                int(std::round(double(p.y-base.y)/factor))};
        p = base;
        if (a.kind == Species::spider) {
            const auto spider = session.engine().state().spider.value();
            p = {spider.x_sixteenths*factor-v.left, spider.y_sixteenths*factor-v.top};
        }
        p.x += factor*motion.dx;
        p.y += factor*motion.dy;
        if (session.pinned() && session.pinned()->last.id == a.id) top = Marker{motion, p, true};
        else result.push_back({motion, p, false});
    }
    if (top) result.push_back(*top);
    return result;
}

void ring(std::span<std::uint8_t> rgba, View v, Pixel center) {
    const int r = v.zoom*3/4, border = std::max(1,v.zoom/24);
    for (int y = std::max(0,center.y-r); y < std::min(v.height,center.y+r+1); ++y)
        for (int x = std::max(0,center.x-r); x < std::min(v.width,center.x+r+1); ++x) {
            const int dx = x-center.x, dy = y-center.y;
            const int d = dx*dx+dy*dy;
            if (d > r*r || d < (r-4*border)*(r-4*border)) continue;
            const auto ink = d > (r-border)*(r-border) || d < (r-3*border)*(r-3*border)
                ? art::Pixel{27,31,39} : art::Pixel{255,202,63};
            std::memcpy(rgba.data()+4*(std::size_t(y)*v.width+x), &ink, 4);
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
    return centered(at, w, h, 16*std::max(1,(2*scale+50)/100));
}

Pixel project(View v, Location at) {
    if (v.plane != at.plane) throw std::invalid_argument("Cannot project a different plane");
    return {at.x*v.zoom+v.zoom/2-v.left, at.y*v.zoom+v.zoom/2-v.top};
}

void render(const Session& session, View v, double f, std::span<std::uint8_t> rgba) {
    check(v);
    if (rgba.size() != std::size_t(v.width)*v.height*4)
        throw std::invalid_argument("World needs width * height * 4 RGBA bytes");
    const int factor = v.zoom/16;
    const auto points = markers(session,v,f);
    std::vector<art::Offset> motion;
    for (const auto& m : points)
        if (m.motion.dx || m.motion.dy) motion.push_back(m.motion);
    const int ox = (v.left%factor+factor)%factor, oy = (v.top%factor+factor)%factor;
    const int w = (v.width+ox+factor-1)/factor, h = (v.height+oy+factor-1)/factor;
    std::vector<art::Pixel> source(std::size_t(w)*h, art::Pixel{32,41,44});
    artwork().draw({w,h,source}, {session.engine(),v.plane}, (v.left-ox)/factor,
                   (v.top-oy)/factor, session.step(), motion);
    for (int y = 0; y < v.height; ++y) {
        auto* row = rgba.data()+4*std::size_t(y)*v.width;
        if (y && (y+oy)%factor) {
            std::memcpy(row, row-4*v.width, 4*v.width);
            continue;
        }
        const auto* src = source.data()+std::size_t((y+oy)/factor)*w;
        for (int x = 0; x < v.width; ++x)
            std::memcpy(row+4*x, src+(x+ox)/factor, 4);
    }
    if (!points.empty() && points.back().pinned) ring(rgba,v,points.back().center);
}

Hit pick(const Session& session, View v, double f, Pixel p) {
    check(v);
    if (p.x < 0 || p.y < 0 || p.x >= v.width || p.y >= v.height) return {};
    Hit hit;
    const int x = p.x+v.left, y = p.y+v.top;
    if (x >= 0 && y >= 0 && x < columns(v.plane)*v.zoom && y < 64*v.zoom)
        hit.cell = Location{v.plane, x/v.zoom, y/v.zoom};
    for (const auto& m : markers(session, v, f)) {
        const long long dx = p.x-m.center.x, dy = p.y-m.center.y;
        const int radius = m.pinned ? 3*v.zoom/4 : v.zoom/2;
        if (dx*dx + dy*dy <= radius*radius) hit.individual = m.motion.id;
    }
    return hit;
}
} // namespace trial
