#include "screen.hpp"
#include <algorithm>
#include <chrono>
#include <cstring>

namespace ui {
using Clock = std::chrono::steady_clock;
static double ms(Clock::time_point a, Clock::time_point b) {
    return std::chrono::duration<double,std::milli>(b-a).count();
}
static void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}
void blend(SDL_Surface* s,int x,int y,Color c,int a) {
    auto p=static_cast<uint8_t*>(s->pixels)+s->pitch*y+4*x;
    p[0]=uint8_t((p[0]*(255-a)+int(c.r)*a+127)/255);
    p[1]=uint8_t((p[1]*(255-a)+int(c.g)*a+127)/255);
    p[2]=uint8_t((p[2]*(255-a)+int(c.b)*a+127)/255);
}

static void fill(SDL_Surface* s,SDL_Rect r,Color color) {
    if (r.w>0 && r.h>0)
        check(SDL_FillSurfaceRect(s,&r,SDL_MapSurfaceRGB(s,color.r,color.g,color.b)));
}

// Clay uses a single radius and a uniform outline in this theme.
static void box(SDL_Surface* s,SDL_Rect r,Color color,int radius,int stroke=0) {
    int w=r.w, h=r.h;
    radius=std::min({radius,w/2,h/2});
    int cap=std::max(radius,stroke);
    if (!stroke) fill(s,{r.x,r.y+cap,w,h-2*cap},color);
    else {
        fill(s,{r.x,r.y+cap,stroke,h-2*cap},color);
        fill(s,{r.x+w-stroke,r.y+cap,stroke,h-2*cap},color);
    }
    SDL_Rect clip;
    SDL_GetSurfaceClipRect(s,&clip);
    for (int j=0;j<cap;++j) {
        for (int y : {r.y+j,r.y+h-1-j}) {
            if (y<clip.y || y>=clip.y+clip.h) continue;
            if (!stroke || j<stroke) fill(s,{r.x+cap,y,w-2*cap,1},color);
            for (int i=0;i<cap;++i) {
                float distance=std::hypot(cap-i-.5f,cap-j-.5f);
                float opacity=std::clamp(cap+.5f-distance,0.f,1.f);
                if (stroke) opacity-=std::clamp(cap-stroke+.5f-distance,0.f,1.f);
                for (int x : {r.x+i,r.x+w-i-1})
                    if (x>=clip.x && x<clip.x+clip.w) blend(s,x,y,color,int(255*opacity));
            }
        }
    }
}

void Screen::plot(SDL_Rect r) {
    auto out=back.get();
    for (int i=0;i<=4;++i)
        fill(out,{r.x,r.y+r.h*i/4,r.w,px(1)},line);
    SDL_Rect clip;
    SDL_GetSurfaceClipRect(out,&clip);
    float radius=px(2)/2.f;
    auto segment=[&](float x,float y,float endX,float endY,Color color) {
        float dx=endX-x,dy=endY-y,length2=dx*dx+dy*dy;
        int top=std::max(clip.y,int(std::min(y,endY)-radius-1));
        int bottom=std::min(clip.y+clip.h,int(std::max(y,endY)+radius+2));
        for (int u=std::max(clip.x,int(x-radius-1)); u<std::min(clip.x+clip.w,int(endX+radius+2)); ++u)
            for (int v=top;v<bottom;++v) {
                float t=length2 ? std::clamp(((u-x)*dx+(v-y)*dy)/length2,0.f,1.f) : 0;
                float a=u-x-t*dx,b=v-y-t*dy;
                float coverage=radius+.5f-std::sqrt(a*a+b*b);
                if (coverage>0) blend(out,u,v,color,int(255*std::min(1.f,coverage)));
            }
    };
    int last=int(data.points.size())-1;
    for (auto key : series) if (shown[int(key)]) {
        float x=0,y=0;
        for (int j=0;j<=last;++j) {
            float u=r.x+r.w*float(j)/std::max(1,last);
            float v=r.y+r.h*(1.f-float(value(data.points[j],key))/data.ceiling);
            if (j || last==0) segment(j?x:u,j?y:v,u,v,colors[int(key)]);
            x=u; y=v;
        }
    }
}

void Screen::thumb(int c) {
    auto s=Clay_GetScrollContainerData(id(c));
    if (!s.found || s.contentDimensions.height<=s.scrollContainerDimensions.height) return;
    auto b=pixels(bounds(c));
    float ratio=b.h/s.contentDimensions.height;
    int x=b.x+b.w-px(8);
    box(back.get(),{x,b.y+int(-s.scrollPosition->y*ratio),px(4),int(b.h*ratio)},dim,px(2));
}

void Screen::paint(bool worldOnly) {
    auto out=back.get();
    SDL_Rect worldRect=pixels(bounds(world));
    auto map=[&] {
        terrain.resize(size_t(view.width)*view.height*4);
        render(game,view,interpolation,terrain);
        for (int i=0;i<view.height;++i)
            std::memcpy(static_cast<uint8_t*>(out->pixels)+(i+worldRect.y)*out->pitch+worldRect.x*4,
                        terrain.data()+i*view.width*4,view.width*4);
    };
    std::vector<SDL_Rect> clips{{0,0,d.width,d.height}};
    if (worldOnly) map();
    else {
        for (int i=0;i<commands.length;++i) {
            auto& cmd=commands.internalArray[i];
            auto r=pixels(cmd.boundingBox);
            auto& a=cmd.renderData;
            switch (cmd.commandType) {
            case CLAY_RENDER_COMMAND_TYPE_RECTANGLE:
                box(out,r,a.rectangle.backgroundColor,int(a.rectangle.cornerRadius.topLeft));
                break;
            case CLAY_RENDER_COMMAND_TYPE_BORDER:
                if (a.border.width.left) box(out,r,a.border.color,int(a.border.cornerRadius.topLeft),a.border.width.left);
                else fill(out,{r.x,r.y,r.w,a.border.width.top},a.border.color);
                break;
            case CLAY_RENDER_COMMAND_TYPE_TEXT: fonts.draw(out,r,a.text); break;
            case CLAY_RENDER_COMMAND_TYPE_CUSTOM: plot(r); break;
            case CLAY_RENDER_COMMAND_TYPE_IMAGE: map(); break;
            case CLAY_RENDER_COMMAND_TYPE_SCISSOR_START: {
                SDL_Rect cropped{};
                SDL_GetRectIntersection(&clips.back(),&r,&cropped);
                clips.push_back(cropped);
                SDL_SetSurfaceClipRect(out,&cropped);
                break;
            }
            case CLAY_RENDER_COMMAND_TYPE_SCISSOR_END:
                clips.pop_back();
                SDL_SetSurfaceClipRect(out,&clips.back());
                break;
            default: throw std::logic_error("Unsupported Clay command");
            }
        }
        if (game.pinned()) thumb(small()?details:events);
        if (expanded && (small() || narrow())) thumb(stats);
    }
    auto damage=worldOnly ? worldRect : clips.front();
    check(SDL_BlitSurface(out,&damage,front.get(),&damage));
}

std::span<const uint8_t> Screen::image() const {
    return {static_cast<uint8_t*>(front->pixels),size_t(d.width)*d.height*4};
}

Frame Screen::frame(double fraction,double seconds) {
    auto start=Clock::now();
    time=seconds;
    bool tooltip=hot>=attack && hot<events && !down && !keyboard && time-hoverSince>=.45;
    dirty |= tooltip!=showTip;
    showTip=tooltip;
    if (!dirty && fraction==interpolation) return {0,0,ms(start,Clock::now()),0,false};
    interpolation=fraction;
    bool worldOnly=!dirty && !showTip;
    if (dirty) refresh();
    auto laidOut=Clock::now();
    paint(worldOnly);
    auto end=Clock::now();
    uint64_t bytes=worldOnly ? uint64_t(view.width)*view.height*4 : image().size();
    double layoutTime=dirty ? ms(start,laidOut) : 0;
    dirty=false;
    return {layoutTime,ms(laidOut,end),ms(start,end),bytes,true};
}
}
