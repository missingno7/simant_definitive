#include "scene_internal.hpp"

#include <string>

#include "simant/table.hpp"
#include "simant/experiment_commands.hpp"

namespace simant::scene {
namespace {

// recon: map_generate_surface_colours (src/ui/map_window.c)
// VGA colour lookup indices in src/simulation/tables.c.
u8 surface_colour(const Surface& surface, i16 x, i16 y) {
    constexpr auto CTab = table<u8>({
        11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11,
        10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
        11, 11, 11, 11, 11, 11, 11, 11, 11, 2, 2, 2, 2, 2, 2, 2,
        11, 11, 11, 11, 11, 11, 11, 11, 12, 10, 10, 10, 10, 10, 10, 10,
        1, 1, 1, 1, 1, 1, 1, 1, 9, 9, 9, 9, 1, 1, 1, 1,
        15, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13,
        13, 13, 13, 13, 13, 13, 13, 13, 10, 9, 9, 10, 10, 9, 9, 10,
        6, 6, 6, 6, 6, 6, 6, 6, 1, 1, 1, 1, 1, 1, 1, 1,
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    });
    constexpr auto HTab = table<u8>({
        7, 12, 6, 7, 5, 5, 5, 5, 6, 6, 6, 6, 13, 13, 13, 13,
        6, 6, 6, 6, 6, 6, 6, 6, 9, 9, 9, 9, 9, 9, 9, 9,
        9, 9, 9, 9, 9, 9, 9, 9, 10, 10, 10, 10, 10, 10, 10, 10,
        10, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7,
        13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 12, 13, 3, 7, 12, 12,
        12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 7, 7, 7, 7,
        7, 7, 7, 12, 13, 12, 12, 12, 12, 12, 12, 13, 13, 13, 13, 13,
        13, 13, 13, 15, 13, 15, 15, 15, 15, 15, 10, 10, 10, 5, 5, 5,
        4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
        5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
        5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
        5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
        15, 14, 14, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    });
    constexpr auto LTab = table<u8>({
        11, 15, 15, 8, 15, 15, 15, 8, 15, 15, 15, 0, 15, 15, 5, 0,
        11, 3, 3, 2, 3, 3, 3, 2, 3, 3, 3, 0, 3, 3, 5, 1,
        12, 12, 11, 11, 9, 9, 7, 8, 10, 10, 10, 10, 13, 1, 1, 1,
    });

    const u8 life = surface.life[x][y];
    if (life) return LTab[life >> 3];
    if (surface.terrain_set != 0 && surface.terrain_set != 1)
        // stop: invalid
        throw Fault("map_generate_surface_colours: invalid TERRAINset");
    const u8 t = surface.terrain[x][y];
    if (surface.terrain_set == 1) {
        // stop: invalid
        if (t >= 208) throw Fault("map_generate_surface_colours: HTab index " + std::to_string(t.raw()));
        return HTab[t];
    }
    // stop: invalid
    if (t >= 144) throw Fault("map_generate_surface_colours: CTab index " + std::to_string(t.raw()));
    return CTab[t];
}

// recon: map_generate_nest_colours (src/ui/map_window.c)
u8 nest_colour(const Nest& nest, i16 x, i16 y) {
    constexpr auto CTabR = table<u8>({
        12, 12, 11, 11, 9, 9, 7, 8, 10, 10, 10, 10, 13, 10, 10, 10,
        1, 1, 1, 6, 6, 6, 6, 6, 1, 1, 1, 1, 2, 2, 2, 2,
        4, 4, 4, 4, 3, 3, 3, 3,
    });

    const u8 life = nest.life[x][y];
    if (life >= 0xfe) return 1;
    if (life) return life & 0x80 ? u8{3} : u8{15};
    const i16 index = nest.terrain[x][y] >> 2;
    // stop: invalid
    if (index >= 40) throw Fault("map_generate_nest_colours: CTabR index " + std::to_string(index.raw()));
    return CTabR[index];
}

// recon: map_expand_scent_colours (src/ui/map_window.c)
// recon: map_render_immediate (src/ui/map_window.c)
Colour colour(const Game& g, i16 mode, i16 x, i16 y) {
    const ScentGrid* grid;
    switch (mode.raw()) {
    case 1: return {surface_colour(g.surface, x, y), g.surface.life[x][y] ? MapSource::life : MapSource::ground};
    case 2:
    case 3: {
        const auto& nest = mode == 2 ? g.black.nest : g.red.nest;
        return {nest_colour(nest, x, y), nest.life[x][y] ? MapSource::life : MapSource::ground};
    }
    case 4: grid = &g.black.home_scent; break;
    case 5: grid = &g.black.trail_scent; break;
    case 6: grid = &g.red.home_scent; break;
    case 7: grid = &g.red.trail_scent; break;
    case 8: grid = &g.surface.alarm; break;
    // stop: invalid
    default: throw Fault("map_render_immediate: expected MapMode 1..8");
    }
    const u8 c = (*grid)[x >> 1][y >> 1];
    constexpr auto sources = table<MapSource>({MapSource::black_home, MapSource::black_trail, MapSource::red_home,
                                           MapSource::red_trail, MapSource::alarm});
    u8 index = 11;
    if (c) index = u8((c >> 5) + 16);
    return {index, sources[mode - 4], c};
}

}  // namespace

// recon: map_render_immediate (src/ui/map_window.c)
// recon: DrawMapSpider (src/ui/map_window.c)
// recon: DrawMapFoot (src/ui/map_window.c)
// recon: DrawMapCursor (src/ui/map_window.c)
DrawList map(const Game& g, i16 mode, Rect viewport) {
    DrawList out;
    const i16 width = mode == 2 || mode == 3 ? i16{64} : i16{128};
    out.reserve(static_cast<std::size_t>(width.raw()) * 64 + 5);
    const auto& spider = g.creatures.spider;
    const auto& yard = g.yard;
    const bool actors = g.view.plane == 1 && !g.view.hide_map_actors;
    bool pending = actors && spider.enabled;
    for (i16 y = 0; y < 64; ++y) {
        for (i16 x = 0; x < width; ++x) {
            const auto sample = colour(g, mode, x, y);
            out.push_back({Layer::terrain, {x, y}, sample});
            auto& cell = out.back();
            if (sample.source == MapSource::life) {
                const auto [life, activity] = experiment::inspect(g, x, y, mode);
                cell.actor = ant(g, life, activity);
            } else if (sample.source == MapSource::ground) {
                cell.ground = ground_at(g, mode, x, y);
                cell.actor = creature_at(g, mode, x, y);
            }
        }
        if (pending && ((spider.y >> 4) + 4 <= y || y == 63)) {
            if (spider.direction < 0 || spider.direction > 7)
                // stop: invalid
                throw Fault("DrawMapSpider: SpidDir " + std::to_string(spider.direction.raw()));
            out.push_back({Layer::actor, {spider.x >> 4, spider.y >> 4, -12, -12},
                           Resource{"HCEGANT", 2, 1100 + spider.direction}, 0,
                           Actor{Species::spider, spider.direction, spider.cycle, {}, Caste::none,
                                 Load::none, {}, g.player.mode == 1, false, spider.mode}});
            pending = false;
        }
    }
    if (actors && yard.foot_here) {
        if (yard.boy_direction < 0 || yard.boy_direction > 3)
            // stop: invalid
            throw Fault("DrawMapFoot: BoyDir " + std::to_string(yard.boy_direction.raw()));
        out.push_back({Layer::actor, {yard.foot_x, yard.foot_y},
                       Resource{"HCEGANT", 2, 1200 + yard.boy_direction}, 0,
                       Actor{Species::foot, yard.boy_direction, yard.foot_toggle}});
        if (yard.boy_here == 3 || yard.boy_here == 4)
            out.push_back({Layer::actor, {yard.mow_x, yard.mow_y},
                           Resource{"HCEGANT", 2, 1210 + (yard.boy_direction & 1)}, 0,
                           Actor{Species::mower, yard.boy_direction, yard.boy_frame}});
    }
    out.push_back({Layer::cursor, {viewport.x, viewport.y}, Outline{viewport.columns, viewport.rows}});
    if (g.view.map_message)
        out.push_back({Layer::ribbon, {width / 2, 1}, text(g.view, g.view.map_message)});
    return out;
}

}  // namespace simant::scene
