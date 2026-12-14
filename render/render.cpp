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
        throw std::logic_error("render: invalid RGBA buffer dimensions");
}

void Canvas::fill(int x, int y, int w, int h, Pixel colour) const {
    const int left = std::max(x, 0), right = std::min(x + w, width);
    if (left >= right) return;
    for (int i = std::max(y, 0); i < std::min(y + h, height); ++i)
        std::fill_n(pixels.data() + offset(i, width, left), right - left, colour);
}

void scale(Canvas dest, Canvas source, int factor, int left, int top) {
    if (factor < 1) throw std::logic_error("render: scale must be positive");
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
    if (dac.type || dac.count != 16) throw std::logic_error("HCEGANT 15/0: expected 16 VGA RGB triples");
    for (std::size_t i = 0; i < palette.size(); ++i)
        palette[i] = {dac.values.at(i * 3), dac.values.at(i * 3 + 1), dac.values.at(i * 3 + 2)};
}

Pixel Renderer::colour(int index) const {
    if (index < 0 || index > 15) throw std::logic_error("VGA palette index " + std::to_string(index));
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
    if (it == palette.end()) throw std::logic_error("render: inversion requires a VGA pixel");
    p = palette[static_cast<std::size_t>(it - palette.begin()) ^ 15];
}

}  // namespace simant::render
