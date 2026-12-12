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

// recon: MakeBalloon / ConvertMonoMaskToColor (src/graphics/balloons.c)
// The border masks are symmetric runs. Only the tail occupies a separate byte.
void Renderer::balloon(Canvas c, int x, int y, std::string_view s) const {
    std::vector<std::string_view> lines;
    int w = 0;
    for (;;) {
        const auto end = s.find("\\n");
        lines.push_back(s.substr(0, end));
        w = std::max(w, width(lines.back()));
        if (end == s.npos) break;
        s.remove_prefix(end + 2);
    }
    w = (w + 23) & ~7;
    const int body = height() * static_cast<int>(lines.size());
    y -= body + (lines.size() == 1 ? 14 : 15);
    const int bottom = y + body + 6;
    auto row = [&](int py, int mask, int white) {
        c.fill(x + mask, py, w - 2*mask, 1, colour(15));
        c.fill(x + white, py, w - 2*white, 1, colour(0));
    };
    row(y+4, 4, w);
    row(y+5, 2, 4);
    for (int py = y+6; py < bottom+2; ++py) row(py, 1, 2);
    row(bottom+2, 2, 4);
    row(bottom+3, 4, w);
    constexpr int mask[] = {255, 248, 240, 224, 64};
    constexpr int white[] = {124, 112, 96, 64, 0};
    for (int j = 0; j < 5; ++j)
        for (int i = 0; i < 8; ++i)
            if (mask[j] & (128 >> i))
                c.fill(x+8+i, bottom+3+j, 1, 1, colour((white[j] & (128 >> i)) ? 0 : 15));
    y += 6;
    for (auto line : lines) {
        text(c, x + 8 + ((-width(line) & 6) >> 1), y, line, colour(15));
        y += height();
    }
}

}  // namespace simant::render
