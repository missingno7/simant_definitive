#include "simant/render.hpp"

#include <algorithm>
#include <cstdlib>

namespace simant::render {
namespace res = resources;
namespace {

std::size_t offset(int y, int stride, int x) {
    return static_cast<std::size_t>(y) * static_cast<unsigned>(stride) + static_cast<unsigned>(x);
}

bool inside(Canvas c, int x, int y) {
    return x >= 0 && y >= 0 && x < c.width && y < c.height;
}

}  // namespace

void Canvas::line(int x, int y, int x1, int y1, Pixel colour) const {
    const int dx = std::abs(x1 - x), dy = -std::abs(y1 - y);
    int error = dx + dy;
    for (;;) {
        if (inside(*this, x, y)) pixels[offset(y, width, x)] = colour;
        if (x == x1 && y == y1) break;
        const int e = error * 2;
        if (e >= dy) { error += dy; x += x < x1 ? 1 : -1; }
        if (e <= dx) { error += dx; y += y < y1 ? 1 : -1; }
    }
}

Canvas::Canvas(int w, int h, std::span<Pixel> p) : width(w), height(h), pixels(p) {
    if (w <= 0 || h <= 0 || offset(h, w, 0) != pixels.size())
        throw Fault("render: invalid RGBA buffer dimensions");
}

void Canvas::fill(int x, int y, int w, int h, Pixel colour) const {
    const int left = std::max(x, 0), right = std::min(x + w, width);
    if (left >= right) return;
    for (int i = std::max(y, 0); i < std::min(y + h, height); ++i)
        std::fill_n(pixels.data() + offset(i, width, left), right - left, colour);
}

void scale(Canvas dest, Canvas source, int factor, int left, int top) {
    if (factor < 1) throw Fault("render: scale must be positive");
    const int x0 = std::max(0, left), x1 = std::min(dest.width, left + source.width * factor);
    if (x0 >= x1) return;
    for (int y = std::max(0, top); y < std::min(dest.height, top + source.height * factor); ++y) {
        auto* out = dest.pixels.data() + offset(y, dest.width, x0);
        if (y > 0 && (y - top) % factor) {
            std::copy_n(out - dest.width, x1 - x0, out);
        } else {
            const auto* row = source.pixels.data() + offset((y - top) / factor, source.width, 0);
            for (int x = x0; x < x1; ++x) *out++ = row[(x - left) / factor];
        }
    }
}

// recon: IBMInitStuff / win_SetPalette, mode 8 (content/colour.hardware)
Renderer::Renderer(const res::Database& art, const res::Database& strings, const res::Font& font1,
                   const res::Font& font2, const res::Font& font3, const res::Font& font4, const res::Font& bios)
    : graphics(art), shared(strings), fonts{&bios, &font1, &font2, &font3, &font4} {
    const auto& dac = std::get<res::Palette>(graphics.at(15, 0).value);
    if (dac.type || dac.count != 16) throw Fault("HCEGANT 15/0: expected 16 VGA RGB triples");
    for (std::size_t i = 0; i < palette.size(); ++i)
        palette[i] = {dac.values.at(i * 3), dac.values.at(i * 3 + 1), dac.values.at(i * 3 + 2)};
}

Pixel Renderer::colour(int index) const {
    if (index < 0 || index > 15) throw Fault("VGA palette index " + std::to_string(index));
    return palette[static_cast<unsigned>(index)];
}

const res::Value& Renderer::ui(res::Byte kind, res::SignedWord id) const {
    const auto key = std::pair{kind, id};
    const auto it = std::ranges::lower_bound(graphics.records, key, {}, [](const res::Record& r) {
        return std::pair{r.key.kind, r.key.id};
    });
    if (it != graphics.records.end() && it->key.kind == kind && it->key.id == id)
        return it->value;
    return shared.at(kind, id).value;
}

void Renderer::picture(Canvas c, int x, int y, res::SignedWord id) const {
    const auto& pic = std::get<res::Picture>(ui(2, id)).image;
    for (int j = 0; j < pic.height; ++j) {
        if (y+j < 0 || y+j >= c.height) continue;
        for (int i = 0; i < pic.width; ++i) {
            if (x+i < 0 || x+i >= c.width) continue;
            const auto ink = pic.pixels[offset(j, pic.width, i)];
            // win_DrawBitMap uses GPutImg for a monochrome bitmap.
            if (ink != 0xff) c.pixels[offset(y+j, c.width, x+i)] = colour(pic.depth == 1 && ink ? 15 : ink);
        }
    }
}

void Renderer::invert(Canvas c, int x, int y) const {
    if (!inside(c, x, y)) return;
    auto& p = c.pixels[offset(y, c.width, x)];
    const auto it = std::find(palette.begin(), palette.end(), p);
    if (it == palette.end()) throw Fault("render: inversion requires a VGA pixel");
    p = palette[static_cast<std::size_t>(it - palette.begin()) ^ 15];
}

void Renderer::resource(Canvas c, int x, int y, const scene::Resource& r,
                        scene::Layer layer, Placement place) const {
    const auto index = static_cast<std::size_t>(r.index.raw());
    if (r.database == "SHARED" && r.kind == 4) {
        const auto& list = std::get<res::Strings>(shared.at(4, r.id.raw()).value).strings;
        if (index >= list.size()) throw Fault("missing SHARED string " +
            std::to_string(r.id.raw()) + "/" + std::to_string(r.index.raw()));
        const auto& bytes = list.at(index);
        const std::string_view s(reinterpret_cast<const char*>(bytes.data()), bytes.size());
        if (layer == scene::Layer::balloon) {
            if (place.space == Space::edit) { x += 4; y -= 4; }
            return balloon(c, x, y, s);
        }
        // ui_draw_centered_clipped_text / win_SetColorNum(3)
        const auto& row = std::get<res::WindowColors>(graphics.at(0, 129).value).rows.at(3);
        const int w = width(s);
        x = (2 * x - w) / 2;
        c.fill(x, y, w, height(), colour(row[2]));
        return text(c, x, y, s, colour(row[0]));
    }

    int w = 16, h = 16, step = 1;
    res::View pixels, mask;
    if (r.database == "HCEGANT" && r.kind == 9) {
        const auto& tiles = std::get<res::Tiles>(graphics.at(9, r.id.raw()).value).tiles;
        if (index >= tiles.size()) throw Fault("missing HCEGANT tile " +
            std::to_string(r.id.raw()) + "/" + std::to_string(r.index.raw()));
        const auto& tile = tiles[index];
        if (!tile.prefix.empty()) throw Fault("render: expected expanded VGA Life bank");
        pixels = tile.pixels;
        mask = tile.replace;
    } else if (r.database == "HCEGANT" && r.kind == 2) {
        const auto& pic = std::get<res::Picture>(graphics.at(2, r.id.raw()).value).image;
        w = pic.width;
        h = pic.height;
        pixels = pic.pixels;
        if (place.space == Space::map) step = 4 / place.map_cell;
    } else {
        throw Fault("render: unsupported " + std::string(r.database) + " " +
                    std::to_string(r.kind.raw()) + "/" + std::to_string(r.id.raw()));
    }
    for (int j = 0; j < h; j += step) {
        const int py = y + j / step;
        if (py < 0 || py >= c.height) continue;
        for (int i = 0; i < w; i += step) {
            const int px = x + i / step;
            if (px < 0 || px >= c.width) continue;
            const auto k = offset(j, w, i);
            if (pixels[k] != 0xff && (mask.empty() || mask[k]))
                c.pixels[offset(py, c.width, px)] = colour(pixels[k]);
        }
    }
}

void Renderer::draw(Canvas c, const scene::DrawList& list, Placement place) const {
    using namespace scene;
    int cell = 16;
    if (place.space == Space::map) {
        cell = place.map_cell;
        if (cell != 1 && cell != 2 && cell != 4) throw Fault("render: unsupported Map cell size");
    }
    if (place.space == Space::yard) cell = 1;
    for (const auto& entry : list) {
        const auto& a = entry.at;
        const auto& item = entry.content;
        const int ax = a.x.raw(), ay = a.y.raw();
        const int x0 = place.x + cell * ax, y0 = place.y + cell * ay;
        int x = x0 + a.dx.raw() * cell / 16, y = y0 + a.dy.raw() * cell / 16;
        if (place.space == Space::yard) {
            x = x0 + a.dx.raw();
            y = y0 + a.dy.raw();
            if (std::holds_alternative<Patch>(item) || std::holds_alternative<Bar>(item)) {
                x = place.x + 169 + 28 * ax - 10 * ay + a.dx.raw();
                y = place.y + 67 + 10 * ay + a.dy.raw();
            }
        }
        if (auto* r = std::get_if<Resource>(&item)) {
            resource(c, x, y, *r, entry.layer, place);
        } else if (auto* p = std::get_if<Colour>(&item)) {
            const int n = p->index.raw();
            if (n < 16) c.fill(x, y, cell, cell, colour(n));
            else {
                // gfx_planar_pack2_patterns (src/platform/video/planar_minimap.asm)
                constexpr int pattern[][2] = {{1,11},{1,11},{1,1},{2,1},{2,2},
                                              {3,2},{3,3},{4,3},{4,4}};
                if (n > 24) throw Fault("Map colour " + std::to_string(n));
                for (int j = 0; j < cell; ++j)
                    for (int i = 0; i < cell; ++i)
                        c.fill(x+i, y+j, 1, 1, colour(pattern[n-16][(i+j)&1]));
            }
        } else if (auto* l = std::get_if<Line>(&item)) {
            c.line(x, y, x0 + l->dx.raw() * cell / 16, y0 + l->dy.raw() * cell / 16,
                 colour(l->colour.raw() & 15));
        } else if (auto* o = std::get_if<Outline>(&item)) {
            const int w = o->columns.raw() * cell, h = o->rows.raw() * cell;
            const int edge = std::max(1, cell / 2);
            for (int j = 0; j < h; ++j)
                for (int i = 0; i < w; ++i)
                    if (i < edge || j < edge || i >= w-edge || j >= h-edge) invert(c, x+i, y+j);
        } else if (auto* patch = std::get_if<Patch>(&item)) {
            // TrapFill: both edges move left one pixel each scanline.
            for (int j = 0; j < 7; ++j) {
                for (int i = x-j; i < x-j+24; ++i) {
                    if (patch->first == -1) invert(c, i, y+j);
                    else {
                        const int n = (i+y+j)&1 ? patch->first.raw() : patch->second.raw();
                        c.fill(i, y+j, 1, 1, colour(n & 15));
                    }
                }
            }
        } else {
            const auto& b = std::get<Bar>(item);
            c.fill(x, y-b.height.raw(), b.width.raw(), b.height.raw(), colour(b.colour.raw() & 15));
        }
    }
}

}  // namespace simant::render
