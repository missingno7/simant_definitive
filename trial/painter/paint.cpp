#include "paint.hpp"
#include <cmath>
#include <stdexcept>

namespace painter {
Surface surface(int w, int h, void* data) {
    auto format = SDL_PIXELFORMAT_RGBA32;
    Surface s(data ? SDL_CreateSurfaceFrom(w,h,format,data,w*4) : SDL_CreateSurface(w,h,format),
              SDL_DestroySurface);
    if (!s || !SDL_SetSurfaceBlendMode(s.get(),SDL_BLENDMODE_NONE))
        throw std::runtime_error(SDL_GetError());
    return s;
}

void blit(SDL_Surface* src, Box area, SDL_Surface* dest, int x, int y) {
    SDL_Rect from{area.x,area.y,area.w,area.h}, to{x,y,area.w,area.h};
    if (!SDL_BlitSurface(src,&from,dest,&to)) throw std::runtime_error(SDL_GetError());
}

void Canvas::blend(int x, int y, Color color, int alpha) {
    if (!clip.has(x,y) || alpha<=0) return;
    auto p = static_cast<Uint8*>(target->pixels)+target->pitch*y+x*4;
    for (int i=0; i<3; ++i) {
        int component = (color >> (16-i*8)) & 255;
        p[i] = Uint8((component*alpha+p[i]*(255-alpha)+127)/255);
    }
    p[3] = 255;
}

void Canvas::rect(Box r, Color color, int radius, int stroke) {
    Box b = clip.cut(r);
    if (b.w<=0 || b.h<=0) return;
    auto solid = [&](Box area) {
        SDL_Rect dest{area.x,area.y,area.w,area.h};
        auto pixel = SDL_MapSurfaceRGB(target,color>>16,color>>8,color);
        if (!SDL_FillSurfaceRect(target,&dest,pixel)) throw std::runtime_error(SDL_GetError());
    };
    if (!radius && !stroke) return solid(b);
    for (int y=b.y; y<b.bottom(); ++y) {
        double dy = std::min(y-r.y,r.bottom()-1-y)+.5;
        if (!stroke && dy>=radius) {
            solid({b.x,y,b.w,1});
            continue;
        }
        for (int x=b.x; x<b.right(); ++x) {
            double dx = std::min(x-r.x,r.right()-1-x)+.5;
            double d = std::min(dx,dy);
            if (dx<radius && dy<radius)
                d = radius-std::sqrt((radius-dx)*(radius-dx)+(radius-dy)*(radius-dy));
            if (stroke) d = std::min(d,stroke-d);
            blend(x,y,color,int(255*std::clamp(d+.5,0.,1.)));
        }
    }
}

// Endpoints in x,y and w,h. Limit each scan to the segment's bounding box.
void Canvas::line(Box b, Color color, int thickness) {
    const auto [x,y,u,v] = b;
    double dx = u-x, dy = v-y, length2 = std::max(1.,dx*dx+dy*dy);
    double outer = (thickness+1)*.5;
    double shift = thickness%2 ? 0. : .5;
    for (int j=std::min(y,v)-thickness; j<=std::max(y,v)+thickness; ++j)
        for (int i=std::min(x,u)-thickness; i<=std::max(x,u)+thickness; ++i) {
            double rx=i-x-shift, ry=j-y-shift;
            double t = std::clamp((rx*dx+ry*dy)/length2,0.,1.);
            double a = rx-t*dx, b = ry-t*dy;
            blend(i,j,color,int(255*std::clamp(outer-std::sqrt(a*a+b*b),0.,1.)));
        }
}

void Block::paint(SDL_Surface* s, Text& fonts) const {
    Canvas c{s,area};
    c.rect(area,background,0,0);
    for (const auto& op : ops) {
        switch (op.kind) {
        case Op::shape: c.rect(op.box,op.color,op.radius,op.stroke); break;
        case Op::segment: c.line(op.box,op.color,op.stroke); break;
        case Op::label: fonts.draw(c,op.box,op.color,op.text,op.face,op.align); break;
        }
    }
}
} // namespace painter
