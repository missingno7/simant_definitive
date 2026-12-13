#pragma once

#include "text.hpp"
#include "simant/render.hpp"

namespace play {
using simant::render::Pixel;
using simant::render::Canvas;
using Byte = unsigned char;

struct Box {
    int x{}, y{}, w{}, h{};
    int right() const { return x+w; }
    int bottom() const { return y+h; }
    int cx() const { return x+w/2; }
    int cy() const { return y+h/2; }
    bool contains(int px, int py) const { return x<=px && px<right() && y<=py && py<bottom(); }
    bool contains(Box b) const { return contains(b.x,b.y) && right()>=b.right() && bottom()>=b.bottom(); }
    Box inset(int d) const { return {x+d,y+d,w-d*2,h-d*2}; }
};
constexpr Pixel clear{0,0,0,0};
constexpr Pixel rgb(unsigned n, Byte a=255) {
    return {Byte(n>>16),Byte(n>>8),Byte(n),a};
}
struct Image {
    int w,h;
    std::vector<Pixel> pixels;
    Image(int width, int height, Pixel fill=clear);
    Canvas canvas() { return {w,h,pixels}; }
};

// Straight alpha throughout, including the texture handed to SDL.
class Draw {
    Canvas dest;
    Box clip;
    void blend(int x, int y, Pixel);
public:
    explicit Draw(Canvas c) : dest(c), clip{0,0,c.width,c.height} {}
    Draw clipped(Box) const;
    void rect(Box, Pixel, int radius=0, int stroke=0);
    void gradient(Box, Pixel top, Pixel bottom);
    void shadow(Box, int radius, int spread);
    void text(Box, const Mask&, Pixel);
    void image(int x, int y, const Image&, int zoom, int radius=0);
};

struct Layers {
    Image world, overlay;
    Box area;
    int x,y,zoom;
    Image flatten();
};
} // namespace play
