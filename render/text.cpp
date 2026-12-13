#include "simant/render.hpp"

#include <algorithm>

namespace simant::render {
namespace {

// recon: _font_StringWidth / font_MakeImage (src/graphics/font_resources.c)
struct Letter {
    const resources::Glyph& glyph;
    int advance, bearing;
};

Letter letter(const resources::Font& f, char ch) {
    std::size_t i = static_cast<unsigned char>(ch);
    if (f.offset_widths.at(i) == 0xffff) i = static_cast<std::size_t>(f.last - f.first + 1);
    const int ow = f.offset_widths.at(i);
    const int advance = (f.type & 0x2000) ? f.max_width : ow & 255;
    if (f.kern_max < 0) return {f.glyphs.at(i), advance + 1, 0};
    return {f.glyphs.at(i), advance, f.kern_max + (ow >> 8)};
}

}  // namespace

int Renderer::width(std::string_view s, int slot) const {
    int w = 0;
    for (char ch : s) w += letter(font(slot), ch).advance;
    return w;
}

void Renderer::text(Canvas c, int x, int y, std::string_view s, Pixel ink, int slot) const {
    for (char ch : s) {
        const auto [g, advance, bearing] = letter(font(slot), ch);
        std::size_t k = 0;
        for (int j = 0; j < g.height; ++j)
            for (int i = 0; i < g.width; ++i)
                if (g.pixels[k++]) c.fill(x + bearing + i, y + j, 1, 1, ink);
        x += advance;
    }
}

}  // namespace simant::render
