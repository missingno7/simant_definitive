#include "simant/world_art.hpp"

#include <algorithm>
#include <cstdlib>

namespace simant::render {
namespace {

struct Point { int x, y; };
struct Bend { int x, y, tip_x, tip_y; };
template<unsigned N> struct Limb { Point root; Bend poses[N]; };

// recon: DrawLegs, DrawPalps (src/ui/edit_view.c), L*/D*/P* (src/simulation/tables.c)
// North and northeast, root then joint and tip by phase. The other cases
// below use the source's axis swaps and signs, including the palp exceptions.
constexpr Limb<8> legs[2][4] = {
    {
        {{5, -6}, {{14, -19, 21, -42}, {15, -16, 22, -38}, {14, -14, 22, -34}, {12, -13, 23, -30},
            {10, -12, 23, -26}, {10, -13, 20, -31}, {11, -16, 18, -37}, {13, -18, 18, -41}}},
        {{6, -3}, {{14, -8, 35, -10}, {13, -7, 33, -11}, {14, -5, 32, -17}, {17, -5, 32, -23},
            {19, -8, 34, -26}, {18, -6, 34, -22}, {16, -6, 34, -18}, {15, -7, 35, -14}}},
        {{5, -1}, {{14, 1, 33, 2}, {13, 2, 33, 6}, {14, 3, 33, 10}, {16, 2, 33, 14},
            {16, 1, 30, 12}, {14, -1, 30, 7}, {12, -1, 31, 1}, {14, 0, 33, -2}}},
        {{4, 1}, {{11, 9, 23, 28}, {13, 10, 22, 32}, {11, 11, 19, 31}, {9, 8, 21, 24},
            {8, 6, 22, 19}, {8, 4, 23, 16}, {9, 6, 23, 20}, {10, 7, 23, 24}}},
    },
    {
        {{7, 0}, {{22, -3, 44, -14}, {21, 0, 41, -10}, {19, 0, 39, -7}, {17, 0, 36, -4},
            {15, -1, 34, -1}, {16, -2, 35, -7}, {18, -3, 38, -13}, {21, -3, 41, -15}}},
        {{6, 2}, {{16, 4, 31, 18}, {14, 4, 30, 16}, {13, 7, 34, 11}, {16, 9, 39, 7},
            {19, 8, 42, 6}, {17, 8, 39, 9}, {15, 7, 37, 12}, {15, 5, 34, 15}}},
        {{3, 5}, {{8, 13, 21, 27}, {7, 13, 18, 29}, {7, 14, 15, 32}, {8, 14, 12, 35},
            {9, 14, 11, 33}, {10, 11, 15, 28}, {8, 10, 20, 24}, {9, 12, 24, 24}}},
        {{0, 6}, {{-2, 18, -10, 38}, {-1, 15, -4, 34}, {0, 12, 0, 31}, {1, 11, 3, 30},
            {0, 13, 0, 33}, {0, 15, -3, 36}, {0, 17, -6, 38}, {0, 14, -9, 41}}},
    },
};
constexpr Limb<4> palps[2][1] = {
    {
        {{4, -10}, {{6, -16, 3, -15}, {7, -16, 3, -17}, {8, -16, 5, -18}, {9, -15, 6, -18}}},
    },
    {
        {{10, -3}, {{16, -6, 13, -8}, {17, -5, 15, -8}, {17, -4, 16, -7}, {17, -3, 17, -6}}},
    },
};

// recon: gfx_buffer_line_planar4 (src/graphics/lines.asm), stroke (evidence/semantic/content/render.py)
void stroke(Canvas out, Point a, Point b, Pixel ink) {
    const bool steep = std::abs(b.y-a.y) > std::abs(b.x-a.x);
    if (steep) {
        std::swap(a.x, a.y);
        std::swap(b.x, b.y);
    }
    if (b.x < a.x) std::swap(a,b);
    const int length = b.x-a.x, rise = std::abs(b.y-a.y);
    const bool diagonal = length == rise;
    const int step = (rise << 16) / (length + diagonal);
    for (int i = 0; i < length + (steep || diagonal); ++i) {
        const int run = a.x+i;
        const int cross = a.y + ((65535 + step*i) >> 16) * (b.y >= a.y ? 1 : -1);
        const int x = steep ? cross : run, y = steep ? run : cross;
        if (x >= 0 && x < out.width && y >= 0 && y < out.height)
            out.pixels[static_cast<std::size_t>(y)*static_cast<unsigned>(out.width)+static_cast<unsigned>(x)] = ink;
    }
}

// recon: SRand1 (src/simulation/random.c), DrawPalps (src/ui/edit_view.c)
// D12: use the same recurrence on a separate presentation sequence. Seed
// one has period 57337. Random access keeps repeated views of one tick equal.
unsigned jitter(std::uint32_t tick) {
    unsigned state = 1;
    for (unsigned i = 0; i <= tick % 57337; ++i)
        state = ((state << 1) & 0xffff) ^ ((state & 0x8000) ? 0x1bf5u : 0u);
    return state % 4;
}

} // namespace

// recon: DrawSpider, DrawLegs, DrawPalps (src/ui/edit_view.c)
void WorldArt::draw_spider(Canvas out, const SpiderState& spider, const Individual& body,
                           int x, int y, std::uint32_t tick) const {
    constexpr Point origin[] = {{-6,-10}, {-20,-8}, {-25,-6}, {-20,-20}, {-6,-26}, {-8,-20},
                                {-10,-6}, {-9,-9}, {-27,-25}, {-21,-15}, {-14,-10}, {-14,-10}};
    if (!body.direction || !body.activity) throw std::logic_error("Missing spider heading or activity");
    const auto dir = static_cast<unsigned>(*body.direction);
    const bool dying = body.activity == Activity::dying;
    const auto phase = static_cast<unsigned>(spider.motion_phase);
    if (dir >= 8 || phase >= (dying ? 4u : 8u)) throw std::logic_error("Invalid spider pose");
    const auto frame = dying ? 8 + phase : dir;
    const auto& image = bodies[frame];
    for (unsigned j = 0; j < image.height; ++j) {
        const int v = y + origin[frame].y + static_cast<int>(j);
        if (v < 0 || v >= out.height) continue;
        for (unsigned i = 0; i < image.width; ++i) {
            const int u = x + origin[frame].x + static_cast<int>(i);
            const auto ink = image.pixels[j*image.width+i];
            if (ink != 0xff && u >= 0 && u < out.width)
                out.pixels[static_cast<std::size_t>(v)*static_cast<unsigned>(out.width)+static_cast<unsigned>(u)] =
                    palette.at(ink);
        }
    }
    if (dying) return;

    const bool diagonal = dir % 2;
    auto limb = [&](Point root, Bend bend, bool other, bool palp, Pixel ink) {
        auto point = [&](int u, int v) -> Point {
            if (other) {
                if (diagonal) { std::swap(u,v); v = -v; }
                u = -u;
            }
            switch (dir) {
            case 2: return {x-v, y+(palp ? -u : u)};
            case 3: return {x+u, y-v};
            case 4: return {x+(palp ? u : -u), y-v};
            case 5: return {x-u, y-v};
            case 6: return {x+v, y-u};
            case 7: return {x-u, y+v};
            default: return {x+u, y+v};
            }
        };
        auto joint = point(bend.x, bend.y);
        stroke(out, point(root.x, root.y), joint, ink);
        stroke(out, joint, point(bend.tip_x, bend.tip_y), ink);
    };
    for (bool other : {false,true})
        for (const auto& leg : legs[diagonal])
            limb(leg.root, leg.poses[other ? (phase+4)&7 : phase], other, false, palette[15]);

    const bool quiet = body.activity == Activity::idle || body.activity == Activity::walking;
    const auto r = quiet && spider.order == SpiderOrder::none ? 0 : jitter(tick);
    const auto& palp = palps[diagonal][0];
    for (bool other : {false,true})
        limb(palp.root, palp.poses[r], other, true, palette[body.controlled ? 1 : 15]);
}

} // namespace simant::render
