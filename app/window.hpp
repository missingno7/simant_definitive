#pragma once

#include "simant/render.hpp"

namespace simant::app {

struct Box {
    int x, y, w, h;

    bool contains(int px, int py) const {
        return px >= x && px < x+w && py >= y && py < y+h;
    }
    void outline(render::Canvas c, render::Pixel ink, int n = 1) const {
        c.fill(x,y,w,n,ink);
        c.fill(x,y+h-n,w,n,ink);
        c.fill(x,y,n,h,ink);
        c.fill(x+w-n,y,n,h,ink);
    }
};

// recon: win_DrawObjectI, win_SetColorFromObj (src/window/drawing.c)
// Translate the VGA object rectangles as a unit. The hot regions, bitmap
// origins and normally hidden help object all use the same coordinates.
struct WindowArt {
    const render::Renderer& r;
    const resources::Window& win;
    int x, y;

    WindowArt(const render::Renderer& renderer, short id, int left = 0, int top = 0)
        : r(renderer), win(std::get<resources::Window>(r.ui(0,id))), x(left), y(top) {}

    Box box(std::size_t n) const {
        const auto& b = win.objects.at(n).bounds;
        return {x+b[0]-win.bounds[0], y+b[1]-win.bounds[1], b[2]-b[0], b[3]-b[1]};
    }
    render::Pixel colour(std::size_t n, bool paper = false) const {
        const auto row = win.objects.at(n).normal;
        return r.colour(std::get<resources::WindowColors>(r.ui(0,129)).rows.at(row)[paper ? 2 : 0]);
    }
    std::string text(std::size_t n) const {
        const auto& s = win.objects.at(n).text.value();
        return {s.begin(),s.end()};
    }
    short bitmap(std::size_t n) const {
        const auto& o = win.objects.at(n);
        if (o.type != 6) throw Fault("expected bitmap object " + std::to_string(n));
        return static_cast<short>(o.payload.at(0) + 256*o.payload.at(1));
    }
    void picture(render::Canvas c, std::size_t n) const {
        const auto b = box(n);
        r.picture(c,b.x,b.y,bitmap(n));
    }
    void invert(render::Canvas c, std::size_t n) const {
        const auto b = box(n);
        for (int j = 0; j < b.h; ++j)
            for (int i = 0; i < b.w; ++i) r.invert(c,b.x+i,b.y+j);
    }
    void label(render::Canvas c, std::size_t n, std::string_view s, int slot) const {
        const auto b = box(n);
        r.text(c,b.x+(b.w-r.width(s,slot))/2,b.y+(b.h-r.height(slot))/2,s,colour(n),slot);
    }
    // win_draw_frame_controls, win_DrawObjectI type 18, win_RectFill
    // (src/window/drawing.c). VGA pattern 0 alternates 55h and AAh.
    Box frame(render::Canvas c, std::string_view title) const {
        const int edge = win.objects.at(0).payload.at(0);
        const auto b = box(1);
        c.fill(x,y,box(0).w,box(0).h,colour(0));
        const auto paper = colour(1,true);
        const auto row = win.objects.at(1).normal;
        const auto pattern = r.colour(std::get<resources::WindowColors>(r.ui(0,129)).rows.at(row)[3]);
        c.fill(b.x,b.y,b.w,b.h,paper);
        for (int j = b.y; j < b.y+b.h-1; ++j)
            for (int i = b.x+((b.x+j+1)&1); i < b.x+b.w; i += 2)
                c.fill(i,j,1,1,pattern);
        c.fill(b.x,b.y+b.h-1,b.w,1,colour(1));
        // The fixed driver font is not in the databases. Use the same
        // height from the shipped FONT3 with an opaque text background.
        const int tw = r.width(title,4), th = r.height(4);
        c.fill(b.x+(b.w-tw)/2,b.y+(b.h-th)/2,tw,th,paper);
        label(c,1,title,4);
        const auto& close = std::get<resources::Picture>(r.ui(2,100)).image;
        r.picture(c,x+edge,y+edge,100);
        return {x+edge,y+edge,close.width,close.height};
    }
};

inline std::string ui_string(const render::Renderer& r, short id, std::size_t index) {
    const auto& s = std::get<resources::Strings>(r.ui(4,id)).strings.at(index);
    return {s.begin(),s.end()};
}

}  // namespace simant::app
