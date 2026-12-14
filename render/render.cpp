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

Renderer::Renderer(const res::Artwork& art, std::string_view face)
    : Renderer(art.at("palette.world").front().pixels, art.font(face), art.font(face),
               art.font(face), art.font(face), art.font(face)) {}

Renderer::Renderer(std::span<const Pixel> inks, const res::Font& font1, const res::Font& font2,
                   const res::Font& font3, const res::Font& font4, const res::Font& bios)
    : fonts{&bios, &font1, &font2, &font3, &font4} {
    if (inks.size() != palette.size()) throw std::logic_error("Expected sixteen palette inks");
    std::ranges::copy(inks, palette.begin());
}

Pixel Renderer::colour(int index) const {
    if (index < 0 || index > 15) throw std::logic_error("VGA palette index " + std::to_string(index));
    return palette[static_cast<unsigned>(index)];
}

void Renderer::picture(Canvas c, int x, int y, const res::ArtFrame& pic) {
    x += pic.dx;
    y += pic.dy;
    for (int j = 0; j < pic.height; ++j) {
        if (y+j < 0 || y+j >= c.height) continue;
        for (int i = 0; i < pic.width; ++i) {
            if (x+i < 0 || x+i >= c.width) continue;
            const auto ink = pic.pixels[offset(j, pic.width, i)];
            if (ink.a) c.pixels[offset(y+j, c.width, x+i)] = ink;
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
