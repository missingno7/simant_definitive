#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace painter {
struct Box {
    int x, y, w, h;
    int right() const { return x+w; }
    int bottom() const { return y+h; }
    int cx() const { return x+w/2; }
    int cy() const { return y+h/2; }
    bool has(int a, int b) const { return a>=x && a<right() && b>=y && b<bottom(); }
    Box inset(int dx, int dy) const { return {x+dx,y+dy,w-2*dx,h-2*dy}; }
    Box cut(Box r) const {
        int l = std::max(x,r.x), t = std::max(y,r.y);
        return {l,t,std::min(right(),r.right())-l,std::min(bottom(),r.bottom())-t};
    }
    Box row(int height) { Box b{x,y,w,height}; y+=height; h-=height; return b; }
    Box column(int width) { Box b{x,y,width,h}; x+=width; w-=width; return b; }
    Box end(int width) { w-=width; return {right(),y,width,h}; }
    bool operator==(const Box&) const = default;
};
using Color = unsigned;
struct Face {
    int px;
    bool bold = false;
    bool operator==(const Face&) const = default;
};
enum Align { left, center, right };
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
Surface surface(int w, int h, void* data = nullptr);
void blit(SDL_Surface* src, Box area, SDL_Surface* dest, int x, int y);

struct Canvas {
    SDL_Surface* target;
    Box clip;
    void blend(int x, int y, Color, int alpha);
    void rect(Box, Color, int radius, int stroke);
    void line(Box endpoints, Color, int thickness);
};

class Text {
    struct Cache;
    std::unique_ptr<Cache> cache;
public:
    Text();
    ~Text();
    int width(std::string_view, Face);
    void draw(Canvas, Box, Color, std::string_view, Face, Align);
};

struct Op {
    enum { shape, segment, label } kind;
    Box box;
    Color color;
    int radius{}, stroke{};
    Face face{};
    Align align{};
    std::string text{};
    bool operator==(const Op&) const = default;
};
struct Block {
    Box area;
    Color background;
    std::vector<Op> ops{};
    void paint(SDL_Surface*, Text&) const;
    bool operator==(const Block&) const = default;
};
} // namespace painter
