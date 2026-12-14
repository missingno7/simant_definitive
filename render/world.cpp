#include "simant/world_art.hpp"

#include <algorithm>

namespace simant::render {
namespace {

// recon: DoCalcTile (src/ui/edit_view.c), ANT_CASTE_* (include/ant_ids.h)
// Occupancy wins over the individual list, even for an orphaned mark.
// Cargo is part of the pose. A carried stone uses the dirt row.
unsigned life_slot(const Occupant& a) {
    if (a.unnamed_art) return *a.unnamed_art;
    // Phase zero is absent in the observation (e.g. the nonempty red slot 0).
    if (a.caste == Caste::brood) return static_cast<unsigned>(a.brood_phase.value_or(0));
    if (!a.heading) throw std::logic_error("Missing heading for occupied life tile");
    const unsigned phase = static_cast<unsigned>(*a.heading);
    unsigned row;
    switch (a.caste) {
    case Caste::worker:
        row = a.load == Load::egg ? 1 : a.load == Load::none ? 2 : a.load == Load::food ? 3 : 5;
        break;
    case Caste::male: row = 4; break;
    case Caste::soldier:
        if (a.load == Load::egg) throw std::logic_error("No soldier with egg in Life banks");
        row = a.load == Load::none ? 6 : a.load == Load::food ? 7 : 9;
        break;
    case Caste::new_queen: row = 8; break;
    case Caste::replete: row = 10; break;
    case Caste::queen: row = a.part == Segment::tail ? 13 : 12; break;
    case Caste::fight: row = 14; break;
    default: throw std::logic_error("Unknown life tile without art identity");
    }
    return row * 8 + phase;
}

// recon: edit_prepare_life_tiles, edit_compose_life_tile (src/ui/edit_view.c)
unsigned life_bank(bool surface, const Occupant& a) {
    return (surface ? 0u : 3u) + (a.controlled ? 2u : a.colony == Side::red ? 1u : 0u);
}

// Interpolation is applied after selection. Never move an anonymous stamp.
Offset translation(std::span<const Offset> movement, IndividualId id) {
    if (id != IndividualId{})
        for (auto delta : movement)
            if (delta.id == id) return delta;
    return {};
}

} // namespace

// recon: win_SetPalette (src/window/object_attributes.c), edit_prepare_life_tiles (src/ui/edit_view.c)
// Mode 8 VGA DAC and full-colour EMS banks. Expand the six-bit output to RGB8.
WorldArt::WorldArt(const resources::Database& db) {
    const auto& dac = std::get<resources::Palette>(db.at(15, 0).value);
    if (dac.type || dac.count != 16) throw std::logic_error("HCEGANT 15/0: expected 16 VGA RGB triples");
    auto channel = [&](unsigned i) { return static_cast<resources::Byte>((dac.values.at(i) >> 2) * 255 / 63); };
    for (unsigned i = 0; i < 16; ++i)
        palette[i] = {channel(i*3), channel(i*3+1), channel(i*3+2)};

    auto load = [&](std::vector<Tile>& dest, int id, bool masked) {
        const auto& bank = std::get<resources::Tiles>(db.at(9, static_cast<resources::SignedWord>(id)).value);
        dest.resize(bank.tiles.size());
        for (std::size_t i = 0; i < dest.size(); ++i) {
            const auto& tile = bank.tiles[i];
            for (unsigned j = 0; j < 256; ++j)
                dest[i][j] = masked && !tile.replace.at(j) ? Pixel{0,0,0,0} : palette.at(tile.pixels.at(j));
        }
    };
    load(terrain[0], 10, false);
    load(terrain[1], 9, false);
    for (unsigned i = 0; i < life.size(); ++i) load(life[i], 15 + static_cast<int>(i), true);
    for (unsigned i = 0; i < bodies.size(); ++i) {
        const auto id = static_cast<resources::SignedWord>(i < 8 ? 1000+i : 1050+i-8);
        bodies[i] = std::get<resources::Picture>(db.at(2, id).value).image;
    }
}

// recon: edit_render_viewport, DoCalcTile (src/ui/edit_view.c)
// recon: SmoothEdgesB/R (src/simulation/digging.c), DoSow, DoPillar, SetAntLion
// (src/simulation/yard_creatures.c). These writers stamp final variants into
// terrain. Recomputing edges here would lose random floors and historical stamps.
void WorldArt::draw(Canvas out, const WorldView& view, int left, int top, std::uint32_t tick,
                    std::span<const Offset> movement) const {
    const auto& plane = view.plane;
    if (left >= plane.width*16 || top >= plane.height*16 || left <= -out.width || top <= -out.height)
        return;
    const auto& ground = terrain[plane.house];
    auto blit = [&](std::int64_t x, std::int64_t y, const Tile& tile) {
        const auto x0 = std::max<std::int64_t>(0, -x), x1 = std::min<std::int64_t>(16, out.width-x);
        for (auto j = std::max<std::int64_t>(0, -y); j < 16 && j+y < out.height; ++j) {
            auto pos = static_cast<std::size_t>(j+y) * static_cast<unsigned>(out.width);
            for (auto i = x0; i < x1; ++i) {
                auto p = tile[static_cast<unsigned>(j*16+i)];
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
        const auto bank = life_bank(cell.at.plane == Plane::surface, a);
        blit(x, y, life[bank].at(life_slot(a)));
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
