#include "scene_internal.hpp"

#include <string>

#include "simant/creatures.hpp"
#include "simant/experiment_commands.hpp"
#include "simant/life_tiles.hpp"
#include "simant/table.hpp"

namespace simant::scene {

namespace {

// recon: DoCalcTile (src/ui/edit_view.c)
u8 scent(const Game& g, i16 layer, i16 x, i16 y) {
    switch (layer.raw()) {
    case 0: return g.surface.alarm[x][y];
    case 1: return g.black.home_scent[x][y];
    case 2: return g.black.trail_scent[x][y];
    case 3: return g.red.home_scent[x][y];
    case 4: return g.red.trail_scent[x][y];
    default: return 0; // original default goes to noscent
    }
}

// recon: DoCalcTile (src/ui/edit_view.c)
// recon: edit_draw_life_and_ground_tile (src/ui/edit_view.c)
// recon: LoadTiles (src/ui/edit_view.c)
void cell(DrawList& out, const Game& g, i16 plane, Position pos, bool include_scent) {
    i16 x = pos.x, y = pos.y;
    if (y > 63) {
        x += 64;
        y &= 63;
    }
    const bool surface = plane < 2;
    u8 ground, life;
    u8 intensity{};
    if (surface) {
        x &= 127;
        if (include_scent) intensity = scent(g, g.view.scent_layer, x >> 1, y >> 1);
        if (intensity > 16) ground = u8((intensity >> 4) - 16);
        else ground = g.surface.terrain[x][y];
        life = g.surface.life[x][y];
    } else {
        const Nest& nest = plane == 2 ? g.black.nest : g.red.nest;
        x &= 63;
        ground = nest.terrain[x][y] - 0x70;
        life = nest.life[x][y];
    }
    constexpr i16 surface_plane = 1;
    const i16 list_plane = surface ? surface_plane : plane;
    out.push_back({Layer::terrain, pos, Resource{"HCEGANT", 9, 10 - g.surface.terrain_set, ground},
                   0, creature_at(g, list_plane, x, y), ground_at(g, list_plane, x, y)});
    if (intensity > 16) {
        constexpr auto layers = table<MapSource>({MapSource::alarm, MapSource::black_home, MapSource::black_trail,
                                                 MapSource::red_home, MapSource::red_trail});
        out.back().ground->overlay = layers[g.view.scent_layer];
        out.back().ground->intensity = intensity;
    }
    if (!life) return;

    // After normalizing the raw selector the first two 128-tile banks
    // are indexed directly by Life, including fights and occupied food.
    i16 slot = life;
    if (life >= 0xfe) {
        const auto& p = g.player;
        const i16 low = life == 0xfe ? p.direction + 8 : p.type < 8 ? p.egg : p.direction;
        const i16 frame = p.sprite_base + p.type + low;
        if (frame < 0 || frame >= 128)
            // stop: invalid
            throw Fault("DoCalcTile: player frame " + std::to_string(frame.raw()));
        slot = 256 + frame;
    }
    const i16 base = surface ? i16{15} : i16{18};
    const auto info = experiment::inspect(g, x, y, list_plane);
    out.push_back({Layer::life, pos, Resource{"HCEGANT", 9, base + (slot >> 7), slot & 127},
                   0, ant(g, life, info.activity)});
}

}  // namespace

// recon: initStuff (src/resources/game_strings.c)
// recon: DrawBalloons (src/ui/edit_view.c)
Resource text(const View& v, u32 token) {
    const auto& b = v.balloons;
    struct Source { const MessageList& list; i16 id; };
    for (const auto& [list, id] : {
             Source{v.prompts, 1010}, Source{v.advice, 1020}, Source{b.spider.messages, 1210},
             Source{b.black.messages, 1220}, Source{b.red.messages, 1230}, Source{b.eggs.messages, 1240},
             Source{b.queens.messages, 1250}, Source{b.resting.messages, 1260}}) {
        if (list.first && token >= list.first && token - list.first < u32(list.length)) {
            const auto topic = id == 1010 ? Topic::prompt : id == 1020 ? Topic::advice : Topic::speech;
            const i16 index = i16(token - list.first);
            return {"SHARED", 4, id, index, Scenery::none, ContentRef{topic, (u32(id) << 16) | u16(index)}};
        }
    }
    // stop: invalid
    throw Fault("initStuff: unbound message token " + std::to_string(token.raw()));
}

// recon: edit_render_viewport (src/ui/edit_view.c)
// recon: edit_redraw_changed_tile (src/ui/edit_view.c)
// recon: DrawBalloons (src/ui/edit_view.c)
static DrawList local(const Game& g, i16 plane, Rect cells, bool reference, bool include_scent) {
    // stop: invalid
    if (plane < 0 || plane > 3) throw Fault("DoCalcTile: invalid plane");
    if (g.surface.terrain_set != 0 && g.surface.terrain_set != 1)
        // stop: invalid
        throw Fault("edit_load_terrain_tiles: invalid TERRAINset");
    if (cells.columns < 0 || cells.rows < 0 || cells.x < 0 || cells.y < 0 ||
        i32(cells.x) + cells.columns > (plane < 2 ? i32{128} : i32{64}) ||
        i32(cells.y) + cells.rows > 64)
        // stop: invalid
        throw Fault("edit_redraw_changed_tile: invalid tile rectangle");
    DrawList out;
    if (!cells.columns || !cells.rows) return out;
    out.reserve(static_cast<std::size_t>((cells.columns * cells.rows).raw()));
    const auto& v = g.view;
    for (i16 y = 0; y < cells.rows; ++y)
        for (i16 x = 0; x < cells.columns; ++x)
            cell(out, g, plane, {cells.x + x, cells.y + y}, include_scent);
    if (plane == 1) draw_spider(out, g, cells, reference);
    const auto& q = v.balloons;
    if (v.balloon_shown && q.planes[0] == plane) {
        const i16 px = q.points[0][0], py = q.points[0][1];
        const i16 x = px / v.tile_width, y = py / v.tile_height;
        if (x >= cells.x && x < cells.x + cells.columns && y - 3 >= cells.y && y < cells.y + cells.rows)
            out.push_back({Layer::balloon, {x, y, px % v.tile_width, py % v.tile_height},
                           text(v, q.tokens[0])});
    }
    // ui_draw_centered_clipped_text excludes the message from every later
    // blit. In a draw list without clipping the ribbon goes on top.
    if (auto ribbon = edit_ribbon(g, cells)) out.push_back(*ribbon);
    return out;
}

DrawList edit(const Game& g, i16 plane, Rect cells, bool include_scent) {
    return local(g, plane, cells, true, include_scent);
}

DrawList world(const Game& g, i16 plane, Rect cells) {
    return local(g, plane, cells, false, true);
}

// recon: EditMessage (src/ui/ribbon_messages.c)
// recon: edit_render_viewport (src/ui/edit_view.c)
std::optional<Entry> edit_ribbon(const Game& g, Rect cells) {
    if (!g.view.edit_message) return {};
    return Entry{Layer::ribbon, {cells.x + cells.columns / 2, cells.y, (cells.columns & 1) * 8, 4},
                 text(g.view, g.view.edit_message)};
}

// recon: DoCalcTile (src/ui/edit_view.c)
DrawList untinted_world(const Game& g, i16 plane, Rect cells) {
    return local(g, plane, cells, false, false);
}

}  // namespace simant::scene
