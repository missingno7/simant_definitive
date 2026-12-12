#include "scene_internal.hpp"

#include <string>

#include "simant/table.hpp"

namespace simant::scene {
namespace {

// recon: gr_BitMapSize (src/window/text_bitmap_helpers.c)
// Heights from HCEGANT kind 2 headers, used by hanim_AddAnimObject for
// priority -1. Only the ranges of frames selected below have entries.
i16 height(i16 id) {
    constexpr auto cat = table<i16>({11, 13, 12, 11, 13, 12});
    constexpr auto cat_turn = table<i16>({34, 32, 31});
    constexpr auto cat_jump = table<i16>({16, 26, 33, 34, 33, 26, 16, 23, 16, 23});
    constexpr auto boy = table<i16>({30, 30, 30, 29, 30, 28, 30, 30, 29, 28, 30, 29});
    constexpr auto boy_turn = table<i16>({30, 29, 31, 29});
    constexpr auto mowing = table<i16>({29, 28, 29, 28, 28, 28, 32, 33, 32, 28, 28, 28});
    constexpr auto dog = table<i16>({18, 17, 16, 16, 16, 15, 16, 19, 17, 15, 16, 16});
    constexpr auto barking = table<i16>({16, 16, 15, 15});
    if (id == 1250 || id == 1251) return id - 1250 + 6;
    if (id == 1260) return 37;
    if (id >= 1300 && id <= 1305) return cat[id - 1300];
    if (id >= 1310 && id <= 1312) return cat_turn[id - 1310];
    if (id >= 1320 && id <= 1329) return cat_jump[id - 1320];
    if (id == 7006 || id == 7007) return 1;
    if (id >= 8000 && id <= 8011) return boy[id - 8000];
    if (id >= 8020 && id <= 8023) return boy_turn[id - 8020];
    if (id >= 8100 && id <= 8111) return mowing[id - 8100];
    if (id == 8200 || id == 8201) return 30;
    if (id >= 8500 && id <= 8511) return dog[id - 8500];
    if (id >= 8600 && id <= 8603) return barking[id - 8600];
    if (id >= 8900 && id <= 8903) return id == 8902 ? i16{43} : i16{42};
    if (id == 8905) return 35;
    if (id == 8800) return 15;
    if (id == 8801 || id == 8802) return 14;
    // stop: invalid
    throw Fault("gr_BitMapSize: missing HCEGANT picture " + std::to_string(id.raw()));
}

// recon: hanim_AddAnimObject (src/graphics/anim.c)
void insert(DrawList& out, Entry entry) {
    if (entry.priority == -1)
        entry.priority = entry.at.y + height(std::get<Resource>(entry.content).id);
    auto it = out.begin();
    while (it != out.end() && (it->layer == Layer::terrain || it->priority <= entry.priority)) ++it;
    out.insert(it, entry);
}

// recon: DrawSimCat (src/ui/yard_window.c)
// recon: DrawDog (src/ui/yard_window.c)
// recon: DrawSimKid (src/ui/yard_window.c)
// recon: DrawSimBird (src/ui/yard_window.c)
// recon: DrawMower (src/ui/yard_window.c)
// recon: DrawForSale (src/ui/yard_window.c)
void actors(DrawList& out, const Yard& y, i16 mode) {
    // The original indexes across kidX, kidY, dogWalkX, dogWalkY, catOfs.
    // Contiguous signed-byte view per content/yard.placement.
    constexpr auto offsets = table<i8>({
        3, 3, 1, 0, 3, 0, 1, 4, 4, 3, 7, 2,
        2, 0, 2, 3, 2, 3, 2, 0, 2, 3, 2, 3, 4, 5, 4, 6, 0, 2, 0, 2, 0, 3,
        2, 1, 5, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1,
        1, 0, 1, 2, 0, 1, 2, 2, 2, 1, 0, 1,
        0, 1, 0, 1, 2, 1, 2, 0,
        0, 1, 2, 1, 2, 0, 2, 0, 1, 1, 3, 3, -10, -9, -10, -10, -21, -19, -18, 0,
        0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 0, -16, -23, -24, -22, -18, -10, -10, -4, -2
    });
    auto picture = [&](i16 x, i16 y_pos, i16 id, Actor actor) {
        insert(out, {Layer::actor, {x, y_pos}, Resource{"HCEGANT", 2, id}, -1, actor});
    };
    if (y.cat_on) {
        const i16 f = y.cat_frame;
        i16 x = y.cat_x, top = y.cat_y;
        if (f >= 10 && f <= 12) {
            x += offsets[76 + f + 2];
            top += offsets[76 + f + 6];
        } else if (f >= 20 && f <= 29) {
            x += offsets[76 + f];
            top += offsets[76 + f + 10];
        } else if (f < 0 || f > 5)
            // stop: invalid
            throw Fault("DrawSimCat: CatFrame " + std::to_string(f.raw()));
        picture(x, top, 1300 + f, {Species::cat, y.cat_direction, f});
    }
    if (!y.for_sale) {
        const i16 f = y.dog_frame;
        if (f >= 0 && f < 12)
            picture(y.dog_x + offsets[56 + f], y.dog_y + offsets[68 + f], 8500 + f,
                    {Species::dog, y.dog_direction, f});
        else if (f >= 100 && f <= 103)
            picture(y.dog_x + offsets[f - 20], y.dog_y + offsets[f - 16], 8500 + f,
                    {Species::dog, y.dog_direction, f});
        else
            // stop: invalid
            throw Fault("DrawDog: DogFrame " + std::to_string(f.raw()));
    }
    const i16 f = y.boy_frame;
    if ((mode || y.boy_here) && f >= 0) {
        i16 x = y.boy_x, top = y.boy_y;
        if (f < 12) {
            x += offsets[f];
            top += offsets[12 + f];
        } else if (f >= 20 && f <= 23) {
            x += offsets[f + 4];
            top += offsets[12 + f - 4];
        } else if (f >= 100 && f <= 111) {
            x += offsets[f - 68];
            top += offsets[12 + f - 68];
        } else if (f != 200 && f != 201 && (f < 900 || f > 903) && f != 905)
            // stop: invalid
            throw Fault("DrawSimKid: BoyFrame " + std::to_string(f.raw()));
        picture(x, top, 8000 + f, {Species::human, y.boy_direction, f});
        if (y.boy_message) {
            if (y.boy_message_offset < 0 || y.boy_message_offset >= 23)
                // stop: invalid
                throw Fault("DrawSimKid: BoyMsgs index " + std::to_string(y.boy_message_offset.raw()));
            insert(out, {Layer::balloon, {x + 4, y.boy_y},
                         Resource{"SHARED", 4, 1200, y.boy_message_offset, Scenery::none,
                                  ContentRef{Topic::speech, (u32{1200} << 16) | u16(y.boy_message_offset)}},
                         999, Actor{Species::human, y.boy_direction, f}});
        }
    }
    if (y.boy_here == 3 || y.boy_here == 4) {
        if (f >= 103 && f <= 105) picture(y.boy_x + 19, y.boy_y + 15, 8801, {Species::mower, y.boy_direction, f});
        if (f >= 109 && f <= 111) picture(y.boy_x - 15, y.boy_y + 15, 8802, {Species::mower, y.boy_direction, f});
    } else {
        picture(98, 181, 8800, {Species::mower});
    }
    if (y.bird_on) {
        if (y.bird_frame != 0 && y.bird_frame != 1)
            // stop: invalid
            throw Fault("DrawSimBird: BirdFrame " + std::to_string(y.bird_frame.raw()));
        picture(y.bird_x - 10 + y.bird_frame, y.bird_y - 3 + 2 * y.bird_frame, 1250 + y.bird_frame,
                {Species::bird, -1, y.bird_frame});
    }
    if (y.for_sale) picture(170, 186, 1260, {Species::sale_sign});
}

// recon: DrawSimColonies (src/ui/yard_window.c)
// recon: DrawColonyBars (src/ui/yard_window.c)
void patches(DrawList& out, const Yard& yard, i16 mode) {
    constexpr auto fills = table<Patch>({{15, 15}, {31, 19}, {35, 35}, {72, 72}});
    for (i16 x = 0; x < 12; ++x) {
        for (i16 y = 0; y < 16; ++y) {
            const u8 black = yard.black[x][y], red = yard.red[x][y];
            if (mode == 2) {
                i16 c = 0;
                if (!black) c = red ? i16{2} : i16{3};
                else if (red) c = 1;
                auto fill = fills[c];
                fill.black = black;
                fill.red = red;
                out.push_back({Layer::patch, {x, y}, fill});
            } else {
                if (black) out.push_back({Layer::bar, {x, y, -1, 4}, Bar{9, (black + 3) >> 2, 15, Side::black, black}});
                if (red) out.push_back({Layer::bar, {x, y, 11, 4}, Bar{9, (red + 3) >> 2, 35, Side::red, red}});
            }
        }
    }
}

}  // namespace

// recon: SetYardMode (src/ui/view_commands.c)
// recon: win_YardClosed (src/ui/view_dialog_helpers.c)
// recon: win_DrawYardWindow (src/ui/yard_window.c)
// recon: Draw_SimYard (src/ui/yard_window.c)
// recon: DrawRain (src/ui/yard_window.c)
// recon: DrawSwarm (src/ui/yard_window.c)
// recon: DrawYardCursor (src/ui/yard_window.c)
// recon: DrawAnimYardMessage (src/ui/yard_window.c)
// recon: PlaceQueenInYard (src/ui/view_commands.c)
static DrawList compose(const Game& g, i16 mode, std::optional<Point> queen_hover, bool reference) {
    // stop: invalid
    if (mode < 0 || mode > 3) throw Fault("SetYardMode: YardMode " + std::to_string(mode.raw()));
    DrawList out;
    const auto& y = g.yard;
    // HCEGANT window 25, relative to OBJ_YARD_VIEWPORT.left + 1. The two
    // graphical objects share the right panel. Strategic strips start
    // below the message area. Their heights are 51, 55 and 55.
    if (mode <= 1) {
        out.push_back({Layer::terrain, {-2, 0}, Resource{"HCEGANT", 2, 7000 + mode, {}, mode ? Scenery::house : Scenery::yard}});
        out.push_back({Layer::terrain, {279, 0}, Resource{"HCEGANT", 2, 7003, {}, Scenery::side_panel}});
        actors(out, y, mode);
        if (y.rain && (reference || g.view.raindrops)) {
            // stop: invalid
            if (!g.view.raindrops) throw Fault("DrawRain: missing Yard redraw");
            for (const auto& drop : *g.view.raindrops)
                insert(out, {Layer::rain, {drop[0], drop[1]}, Resource{"HCEGANT", 2, 7005, {}, Scenery::rain}, 1000});
        }
        if (!g.view.mode) {
            for (const Colony* c : {&g.black, &g.red}) {
                for (i16 i = 0; i < c->swarm_count && i < 16 && i < c->stored_queens; ++i) {
                    const i16 x = y.swarm_center_x + i8(c->swarm_x[i]);
                    const i16 top = y.swarm_center_y + i8(c->swarm_y[i]);
                    insert(out, {Layer::swarm, {x, top},
                                 Resource{"HCEGANT", 2, c == &g.black ? i16{7006} : i16{7007}}, -1,
                                 Actor{Species::swarm, -1, i, c == &g.black ? Side::black : Side::red}});
                }
            }
        }
        if (g.view.map_message)
            insert(out, {Layer::ribbon, {256, 4}, text(g.view, g.view.map_message), 999});
    } else {
        out.push_back({Layer::terrain, {-1, 65}, Resource{"HCEGANT", 2, 7020, {}, Scenery::strategic_top}});
        out.push_back({Layer::terrain, {-1, 116}, Resource{"HCEGANT", 2, 7021, {}, Scenery::strategic_middle}});
        out.push_back({Layer::terrain, {-1, 171}, Resource{"HCEGANT", 2, 7022, {}, Scenery::strategic_bottom}});
        patches(out, y, mode);
        if (g.view.map_message)
            out.push_back({Layer::ribbon, {256, 4}, text(g.view, g.view.map_message)});
    }
    out.push_back({Layer::cursor, {y.patch[0], y.patch[1]}, Patch{-1, -1, Marker::current_patch}});
    if (queen_hover && g.black.stored_queens > 0 && *queen_hover != y.patch) {
        const i16 x = (*queen_hover)[0], row = (*queen_hover)[1];
        if (x >= 0 && x <= 11 && row >= 0 && row <= 15 &&
            x >= y.patch[0] - 3 && x <= y.patch[0] + 3 &&
            row >= y.patch[1] - 3 && row <= y.patch[1] + 3)
            out.push_back({Layer::cursor, {x, row}, Patch{-1, -1, Marker::queen_target}});
    }
    return out;
}

DrawList yard(const Game& g, i16 mode, std::optional<Point> queen_hover) {
    return compose(g, mode, queen_hover, true);
}

YardScene yard_overview(const Game& g, i16 mode, std::optional<Point> queen_hover) {
    return {compose(g, mode, queen_hover, false), g.yard.rain != 0};
}

}  // namespace simant::scene
