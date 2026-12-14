#include "simant/world_art.hpp"

#include <algorithm>

namespace simant::render {
namespace {

// Interpolation is applied after selection. Never move an anonymous stamp.
Offset translation(std::span<const Offset> movement, IndividualId id) {
    if (id != IndividualId{})
        for (auto delta : movement)
            if (delta.id == id) return delta;
    return {};
}

} // namespace

// recon: edit_render_viewport, DoCalcTile (src/ui/edit_view.c)
// recon: SmoothEdgesB/R (src/simulation/digging.c), DoSow, DoPillar, SetAntLion
// (src/simulation/yard_creatures.c). These writers stamp final variants into
// terrain. Recomputing edges here would lose random floors and historical stamps.
void WorldArt::draw(Canvas out, const WorldView& view, int left, int top, std::uint32_t tick,
                    std::span<const Offset> movement) const {
    const auto& plane = view.plane;
    if (left >= plane.width*16 || top >= plane.height*16 || left <= -out.width || top <= -out.height)
        return;
    const auto& ground = pictures.terrain(plane.house);
    auto blit = [&](std::int64_t x, std::int64_t y, const resources::ArtFrame& tile) {
        const auto x0 = std::max<std::int64_t>(0, -x), x1 = std::min<std::int64_t>(16, out.width-x);
        for (auto j = std::max<std::int64_t>(0, -y); j < 16 && j+y < out.height; ++j) {
            auto pos = static_cast<std::size_t>(j+y) * static_cast<unsigned>(out.width);
            for (auto i = x0; i < x1; ++i) {
                auto p = tile.pixels[static_cast<unsigned>(j*16+i)];
                if (p.a) out.pixels[pos + static_cast<unsigned>(x+i)] = p;
            }
        }
    };
    for (int y = std::max(0, top/16); y < plane.height && 16LL*y-top < out.height; ++y)
        for (int x = std::max(0, left/16); x < plane.width && 16LL*x-left < out.width; ++x) {
            const auto& cell = plane.cells.at(static_cast<std::size_t>(y*plane.width+x));
            blit(16*x-left, 16*y-top, ground.at(cell.terrain_art));
        }

    for (const auto& cell : plane.cells) {
        if (!cell.occupant) continue;
        const auto& a = *cell.occupant;
        const auto delta = translation(movement, a.id);
        const auto x = cell.at.x*16LL-left+delta.dx, y = cell.at.y*16LL-top+delta.dy;
        if (x <= -16 || y <= -16 || x >= out.width || y >= out.height) continue;
        blit(x, y, pictures.life(cell.at.plane, a));
    }
    // recon: PreDrawSpider (src/ui/edit_view.c). Visibility tests the anchor.
    if (view.spider) {
        const auto& s = *view.spider;
        const auto delta = translation(movement, s.id);
        const auto x = std::int64_t{s.x_sixteenths}-left+delta.dx;
        const auto y = std::int64_t{s.y_sixteenths}-top+delta.dy;
        if (x >= 0 && y >= 0 && x <= out.width && y <= out.height) {
            if (!view.spider_body) throw std::logic_error("Missing spider individual");
            draw_spider(out, s, *view.spider_body, static_cast<int>(x), static_cast<int>(y), tick);
        }
    }
}

} // namespace simant::render
