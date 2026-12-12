#include "scene_internal.hpp"

#include <string>

#include "simant/table.hpp"

namespace simant::scene {
namespace {

struct Offset { i16 x, y; };
struct Leg {
    i8 x, y;
    Array<i8, 8> joint_x, joint_y, tip_x, tip_y;
};

// recon: DrawLegs (src/ui/edit_view.c)
// recon: DrawPalps (src/ui/edit_view.c)
Offset orient(i16 dir, bool opposite, i16 x, i16 y) {
    if (dir & 1) {
        if (opposite) {
            const i16 old_x = x;
            x = -y;
            y = -old_x;
        }
        if (dir >= 5) x = -x;
        if (dir == 3 || dir == 5) y = -y;
    } else {
        if (opposite) x = -x;
        if (dir == 2) return {-y, x};
        if (dir == 4) return {-x, -y};
        if (dir == 6) return {y, -x};
    }
    return {x, y};
}

// recon: ed_MoveTo (src/ui/edit_view.c)
// recon: ed_LineTo (src/ui/edit_view.c)
void path(DrawList& out, Position pos, Offset start, Offset joint, Offset end, i16 colour, Part part) {
    for (const auto& to : {joint, end}) {
        out.push_back({Layer::line, {pos.x, pos.y, pos.dx + start.x, pos.dy + start.y},
                       Line{pos.dx + to.x, pos.dy + to.y, colour, part}});
        start = to;
    }
}

// recon: DrawLegs (src/ui/edit_view.c)
// Lx/Ly, spider_diagonal_leg_anchor_x/Dy, L1..4 and D1..4 (src/simulation/tables.c).
void legs(DrawList& out, Position pos, i16 dir, i16 frame) {
    constexpr auto cardinal = table<Leg>({
        {5, -6, table<i8>({14, 15, 14, 12, 10, 10, 11, 13}), table<i8>({-19, -16, -14, -13, -12, -13, -16, -18}),
               table<i8>({21, 22, 22, 23, 23, 20, 18, 18}), table<i8>({-42, -38, -34, -30, -26, -31, -37, -41})},
        {6, -3, table<i8>({14, 13, 14, 17, 19, 18, 16, 15}), table<i8>({-8, -7, -5, -5, -8, -6, -6, -7}),
               table<i8>({35, 33, 32, 32, 34, 34, 34, 35}), table<i8>({-10, -11, -17, -23, -26, -22, -18, -14})},
        {5, -1, table<i8>({14, 13, 14, 16, 16, 14, 12, 14}), table<i8>({1, 2, 3, 2, 1, -1, -1, 0}),
               table<i8>({33, 33, 33, 33, 30, 30, 31, 33}), table<i8>({2, 6, 10, 14, 12, 7, 1, -2})},
        {4, 1, table<i8>({11, 13, 11, 9, 8, 8, 9, 10}), table<i8>({9, 10, 11, 8, 6, 4, 6, 7}),
               table<i8>({23, 22, 19, 21, 22, 23, 23, 23}), table<i8>({28, 32, 31, 24, 19, 16, 20, 24})},
    });
    constexpr auto diagonal = table<Leg>({
        {7, 0, table<i8>({22, 21, 19, 17, 15, 16, 18, 21}), table<i8>({-3, 0, 0, 0, -1, -2, -3, -3}),
               table<i8>({44, 41, 39, 36, 34, 35, 38, 41}), table<i8>({-14, -10, -7, -4, -1, -7, -13, -15})},
        {6, 2, table<i8>({16, 14, 13, 16, 19, 17, 15, 15}), table<i8>({4, 4, 7, 9, 8, 8, 7, 5}),
               table<i8>({31, 30, 34, 39, 42, 39, 37, 34}), table<i8>({18, 16, 11, 7, 6, 9, 12, 15})},
        {3, 5, table<i8>({8, 7, 7, 8, 9, 10, 8, 9}), table<i8>({13, 13, 14, 14, 14, 11, 10, 12}),
               table<i8>({21, 18, 15, 12, 11, 15, 20, 24}), table<i8>({27, 29, 32, 35, 33, 28, 24, 24})},
        {0, 6, table<i8>({-2, -1, 0, 1, 0, 0, 0, 0}), table<i8>({18, 15, 12, 11, 13, 15, 17, 14}),
               table<i8>({-10, -4, 0, 3, 0, -3, -6, -9}), table<i8>({38, 34, 31, 30, 33, 36, 38, 41})},
    });

    for (bool other : {false, true}) {
        const i16 phase = other ? (frame + 4) & 7 : frame;
        for (const auto& leg : (dir & 1 ? diagonal : cardinal))
            path(out, pos, orient(dir, other, leg.x, leg.y),
                 orient(dir, other, leg.joint_x[phase], leg.joint_y[phase]),
                 orient(dir, other, leg.tip_x[phase], leg.tip_y[phase]), 15, Part::leg);
    }
}

// recon: DrawPalps (src/ui/edit_view.c)
// PxT, PyT, PxT2, PyT2 and diagonal counterparts (src/simulation/tables.c).
void palps(DrawList& out, const Game& g, Position pos, i16 dir) {
    constexpr auto straight = table<Offset>({{6, -16}, {7, -16}, {8, -16}, {9, -15}});
    constexpr auto straight_tip = table<Offset>({{3, -15}, {3, -17}, {5, -18}, {6, -18}});
    constexpr auto diagonal = table<Offset>({{16, -6}, {17, -5}, {17, -4}, {17, -3}});
    constexpr auto diagonal_tip = table<Offset>({{13, -8}, {15, -8}, {16, -7}, {17, -6}});
    const auto& s = g.creatures.spider;
    i16 r = 0;
    if (s.mode > 1 || s.command >= 6) {
        // stop: invalid
        if (!g.view.palp_variant) throw Fault("DrawPalps: missing Edit redraw");
        r = *g.view.palp_variant;
        // stop: invalid
        if (r < 0 || r >= 4) throw Fault("DrawPalps: variant " + std::to_string(r.raw()));
    }
    const bool diag = (dir & 1) != 0;
    const auto joint = (diag ? diagonal : straight)[r];
    const auto tip = (diag ? diagonal_tip : straight_tip)[r];
    for (bool second : {false, true}) {
        const bool other = second != (dir == 2 || dir == 4);
        path(out, pos, diag ? orient(dir, other, 10, -3) : orient(dir, other, 4, -10),
             orient(dir, other, joint.x, joint.y), orient(dir, other, tip.x, tip.y),
             g.player.mode == 1 ? i16{1} : i16{15}, Part::palp);
    }
}

}  // namespace

// recon: PreDrawSpider (src/ui/edit_view.c)
// recon: DrawSpider (src/ui/edit_view.c)
void draw_spider(DrawList& out, const Game& g, Rect cells, bool reference) {
    const auto& s = g.creatures.spider;
    if (!s.enabled || s.x < cells.x * 16 || s.y < cells.y * 16 ||
        s.x > (cells.x + cells.columns) * 16 || s.y > (cells.y + cells.rows) * 16) return;
    const Position pos{s.x / 16, s.y / 16, s.x & 15, s.y & 15};
    // BodX/Y and DBodX/Y (src/simulation/tables.c).
    constexpr auto body = table<Offset>({{-6, -10}, {-20, -8}, {-25, -6}, {-20, -20},
                                         {-6, -26}, {-8, -20}, {-10, -6}, {-9, -9}});
    constexpr auto dying = table<Offset>({{-27, -25}, {-21, -15}, {-14, -10}, {-14, -10}});
    const bool dead = s.mode == 5;
    const i16 frame = dead ? s.cycle : s.direction;
    if (frame < 0 || (dead ? frame >= 4 : frame >= 8))
        // stop: invalid
        throw Fault("DrawSpider: invalid body frame " + std::to_string(frame.raw()));
    const auto delta = dead ? dying[frame] : body[frame];
    out.push_back({Layer::actor, {pos.x, pos.y, pos.dx + delta.x, pos.dy + delta.y},
                   Resource{"HCEGANT", 2, dead ? 1050 + frame : 1000 + frame}, 0,
                   Actor{Species::spider, s.direction, s.cycle, {}, Caste::none, Load::none, {},
                         g.player.mode == 1, false, s.mode}});
    if (!reference) {
        out.back().at = pos;
        return;
    }
    if (!dead) {
        legs(out, pos, s.direction, s.cycle & 7);
        palps(out, g, pos, s.direction);
    }
}

}  // namespace simant::scene
