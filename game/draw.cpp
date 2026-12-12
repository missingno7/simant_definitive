#include "draw.hpp"

#include <algorithm>
#include <cmath>

namespace play {
namespace {
Box intersect(Box a, Box b) {
    const int x = std::max(a.x,b.x), y = std::max(a.y,b.y);
    return {x,y,std::min(a.right(),b.right())-x,std::min(a.bottom(),b.bottom())-y};
}

int coverage(Box b, int r, int x, int y) {
    if (!b.contains(x,y)) return 0;
    if (r<=0) return 255;
    r = std::min({r,b.w/2,b.h/2});
    const int dx = r-std::min(x-b.x,b.right()-1-x), dy = r-std::min(y-b.y,b.bottom()-1-y);
    if (dx<=0 || dy<=0) return 255;
    const double d = std::hypot(dx-0.5,dy-0.5);
    return std::clamp(static_cast<int>((r+0.5-d)*255),0,255);
}

void over(Pixel& dst, Pixel src) {
    if (src.a==255 || !dst.a) { dst=src; return; }
    if (!src.a) return;
    const int a = (255-src.a)*dst.a, b = src.a*255;
    auto mix = [&](Byte d, Byte s) { return Byte((d*a+s*b+(a+b)/2)/(a+b)); };
    dst = {mix(dst.r,src.r),mix(dst.g,src.g),mix(dst.b,src.b),Byte((a+b+127)/255)};
}
}

Image::Image(int width, int height, Pixel fill)
    : w(width), h(height), pixels(static_cast<std::size_t>(w)*static_cast<unsigned>(h),fill) {}

Draw Draw::clipped(Box box) const {
    Draw result(*this);
    result.clip = intersect(clip,box);
    return result;
}

void Draw::blend(int x, int y, Pixel p) {
    over(dest.pixels[static_cast<std::size_t>(y*dest.width+x)],p);
}

void Draw::rect(Box b, Pixel ink, int radius, int stroke) {
    const auto c = intersect(clip,b);
    if (!radius && !stroke && ink.a==255) {
        dest.fill(c.x,c.y,c.w,c.h,ink);
        return;
    }
    for (int y=c.y; y<c.bottom(); ++y) {
        for (int x=c.x; x<c.right(); ++x) {
            int a = coverage(b,radius,x,y);
            if (stroke) a -= coverage(b.inset(stroke),radius-stroke,x,y);
            if (a>0) blend(x,y,{ink.r,ink.g,ink.b,Byte(a*ink.a/255)});
        }
    }
}

void Draw::gradient(Box b, Pixel top, Pixel bottom) {
    const int n = std::max(1,b.h-1);
    for (int i=0; i<b.h; ++i) {
        auto channel = [&](Byte l, Byte r) { return Byte((l*(n-i)+r*i)/n); };
        rect({b.x,b.y+i,b.w,1},{channel(top.r,bottom.r),channel(top.g,bottom.g),
                                 channel(top.b,bottom.b),channel(top.a,bottom.a)});
    }
}

void Draw::shadow(Box b, int radius, int spread) {
    b.y += spread/3;
    for (int i=spread; i>0; --i)
        rect(b.inset(-i),rgb(0,Byte(220*(spread-i+1)/(spread*(spread+1)))),radius+i);
}

void Draw::text(Box b, const Mask& mask, Pixel ink) {
    const int left=b.cx()-mask.width/2, top=b.cy()-mask.height/2;
    auto src = mask.alpha.begin();
    for (int y=top; y<top+mask.height; ++y)
        for (int x=left; x<left+mask.width; ++x,++src)
            if (*src && clip.contains(x,y)) blend(x,y,{ink.r,ink.g,ink.b,Byte(*src*ink.a/255)});
}

void Draw::image(int x, int y, const Image& src, int zoom, int radius) {
    if (zoom<1) throw simant::Fault("Image zoom must be positive");
    const Box b{x,y,src.w*zoom,src.h*zoom};
    const auto c = intersect(b,clip);
    for (int j=c.y; j<c.bottom(); ++j)
        for (int i=c.x; i<c.right(); ++i) {
            auto p = src.pixels[static_cast<std::size_t>((j-y)/zoom*src.w+(i-x)/zoom)];
            p.a = Byte(p.a*coverage(b,radius,i,j)/255);
            blend(i,j,p);
        }
}

Image Layers::flatten() {
    Image frame(overlay.w,overlay.h);
    simant::render::scale(frame.canvas(),world.canvas(),zoom,x,y);
    for (std::size_t i=0; i<frame.pixels.size(); ++i)
        if (overlay.pixels[i].a) over(frame.pixels[i],overlay.pixels[i]);
    return frame;
}
} // namespace play
