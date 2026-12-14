#pragma once

#include <array>
#include "simant/artwork.hpp"
#include <string_view>

namespace simant::render {

using Pixel = resources::Rgba;
static_assert(sizeof(Pixel) == 4);

// Tightly packed, top to bottom. Coordinates and clipping are in logical pixels.
struct Canvas {
    int width, height;
    std::span<Pixel> pixels;
    Canvas(int w, int h, std::span<Pixel>);
    void fill(int x, int y, int w, int h, Pixel) const;
    void line(int x, int y, int x1, int y1, Pixel) const;
};

// Integer magnification, clipped to the destination.
void scale(Canvas dest, Canvas source, int factor, int left = 0, int top = 0);

class Renderer {
public:
    Renderer(const resources::Artwork&, std::string_view face);
    Renderer(std::span<const Pixel> inks,
             const resources::Font& font1, const resources::Font& font2, const resources::Font& font3,
             const resources::Font& font4, const resources::Font& bios);
    Pixel colour(int index) const;
    int width(std::string_view, int slot = 2) const;
    static void picture(Canvas, int x, int y, const resources::ArtFrame&);
    int height(int slot = 2) const { return font(slot).rect_height - 1; }
    void text(Canvas, int x, int y, std::string_view, Pixel ink, int slot = 2) const;
    void invert(Canvas, int x, int y) const;

private:
    // font_SetFont (src/graphics/font_output.c), external slots used by the VGA UI.
    std::array<const resources::Font*, 5> fonts;
    const resources::Font& font(int slot) const {
        if (!slot) return *fonts.front();
        if (slot < 2) throw std::logic_error("unsupported font slot " + std::to_string(slot));
        return *fonts.at(static_cast<std::size_t>(slot-1));
    }
    std::array<Pixel, 16> palette;
};

}  // namespace simant::render
