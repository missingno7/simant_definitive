#pragma once

#include <array>
#include "simant/resources.hpp"
#include "simant/scene.hpp"

namespace simant::render {

struct Pixel {
    resources::Byte r, g, b, a{255};
    bool operator==(const Pixel&) const = default;
};
static_assert(sizeof(Pixel) == 4);

// Tightly packed, top to bottom. Coordinates and clipping are in logical pixels.
struct Canvas {
    int width, height;
    std::span<Pixel> pixels;
    Canvas(int w, int h, std::span<Pixel>);
    void fill(int x, int y, int w, int h, Pixel) const;
};

// Integer magnification, clipped to the destination.
void scale(Canvas dest, Canvas source, int factor, int left = 0, int top = 0);

enum class Space { edit, map, yard };
struct Placement {
    Space space;
    int x{}, y{}; // pixel position of world origin
    int map_cell{4};
};

class Renderer {
public:
    Renderer(const resources::Database& graphics, const resources::Database& shared,
             const resources::Font& font1);
    void draw(Canvas, const scene::DrawList&, Placement) const;
    Pixel colour(int index) const;
    int width(std::string_view) const;
    // UI resources follow the same display-specific, then shared lookup as db_LoadObject.
    const resources::Value& ui(resources::Byte kind, resources::SignedWord id) const;
    void picture(Canvas, int x, int y, resources::SignedWord id) const;
    int height() const { return font.rect_height - 1; }
    void text(Canvas, int x, int y, std::string_view, Pixel ink) const;

private:
    const resources::Database& graphics;
    const resources::Database& shared;
    const resources::Font& font;
    std::array<Pixel, 16> palette;
    void invert(Canvas, int x, int y) const;
    void resource(Canvas, int x, int y, const scene::Resource&, scene::Layer, Placement) const;
    void balloon(Canvas, int x, int y, std::string_view) const;
};

}  // namespace simant::render
