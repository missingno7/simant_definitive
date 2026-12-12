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
    // win_RectFillOutline and win_DrawButtonBorder (src/window/drawing.c)
    void frame_box(render::Canvas c, std::size_t n) const {
        const auto b = box(n);
        c.fill(b.x,b.y,b.w,b.h,colour(n,true));
        b.outline(c,colour(n),win.objects.at(n).payload.at(0));
    }
    void button(render::Canvas c, std::size_t n, std::string_view s, bool pressed) const {
        const auto b = box(n);
        const auto& o = win.objects.at(n);
        const auto& rows = std::get<resources::WindowColors>(r.ui(0,129)).rows;
        const auto& row = rows.at(o.normal);
        const auto& face = rows.at(pressed ? o.selected : o.normal);
        c.fill(b.x,b.y,b.w,b.h,r.colour(face[2]));
        if (pressed) {
            b.outline(c,colour(n),3);
            b.outline(c,r.colour(row[3]),2);
        } else {
            // GRectPartialOutline on the sides, GCheckerBox on top and bottom.
            c.fill(b.x,b.y,3,b.h,r.colour(row[3]));
            c.fill(b.x+b.w-3,b.y,3,b.h,r.colour(row[3]));
            for (int j = 0; j < 3; ++j) {
                for (int py : {b.y+j,b.y+b.h-j-1})
                    for (int px = b.x+j+1; px < b.x+b.w-j-1; ++px)
                        c.fill(px,py,1,1,r.colour(row[((px+py)&1) ? 2 : 3]));
            }
        }
        const int font = o.payload.at(0);
        r.text(c,b.x+(b.w-r.width(s,font))/2,b.y+(b.h-r.height(font))/2,s,r.colour(face[0]),font);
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
    void title_bar(render::Canvas c, std::string_view title, int slot) const {
        const auto b = box(1);
        const auto paper = colour(1,true);
        const auto row = win.objects.at(1).normal;
        const auto pattern = r.colour(std::get<resources::WindowColors>(r.ui(0,129)).rows.at(row)[3]);
        c.fill(b.x,b.y,b.w,b.h,paper);
        for (int j = b.y; j < b.y+b.h-1; ++j)
            for (int i = b.x+((b.x+j+1)&1); i < b.x+b.w; i += 2)
                c.fill(i,j,1,1,pattern);
        c.fill(b.x,b.y+b.h-1,b.w,1,colour(1));
        const int tw = r.width(title,slot), th = r.height(slot);
        c.fill(b.x+(b.w-tw)/2,b.y+(b.h-th)/2,tw,th,paper);
        label(c,1,title,slot);
    }
    Box frame(render::Canvas c, std::string_view title, int slot = 4) const {
        const int edge = win.objects.at(0).payload.at(0);
        c.fill(x,y,box(0).w,box(0).h,colour(0));
        title_bar(c,title,slot);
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
