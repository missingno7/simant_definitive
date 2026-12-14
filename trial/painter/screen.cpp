#include "screen.hpp"
#include <chrono>
#include <stdexcept>

namespace painter {
void offscreen() {
    if (!SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER,"dummy",SDL_HINT_OVERRIDE) ||
        !SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER,"software",SDL_HINT_OVERRIDE) ||
        !SDL_Init(SDL_INIT_VIDEO))
        throw std::runtime_error(SDL_GetError());
    if (string_view(SDL_GetCurrentVideoDriver())!="dummy")
        throw std::runtime_error("Painter requires the dummy video driver");
}

Screen::Screen(const trial::Script& script)
    : d(script.display), tr(script.strings), back(surface(d.width,d.height)), front(surface(d.width,d.height)),
      window{0,0,d.width,d.height}, inspector(px(d.width>=px(1600) ? 408 : 360)) {}

std::span<const Uint8> Screen::pixels() const {
    if (front->pitch!=d.width*4) throw std::runtime_error("Unexpected RGBA stride");
    return {static_cast<const Uint8*>(front->pixels),size_t(d.width)*d.height*4};
}

void Screen::updateView() {
    if (manual) {
        manual->left += (manual->width-map.w)/2;
        manual->top += (manual->height-map.h)/2;
        manual->width=map.w;
        manual->height=map.h;
        view=*manual;
    } else view=trial::camera(session,map.w,map.h,d.scale);
}

trial::Frame Screen::frame(double f, Uint64 now) {
    using Clock = std::chrono::steady_clock;
    auto elapsed = [](auto a,auto b) { return std::chrono::duration<double,std::milli>(b-a).count(); };
    auto start = Clock::now();
    if (session.step()!=boundStep) rebound=true;
    if (rebound) {
        data.read(session,tr);
        boundStep=session.step();
        dirty=worldDirty=true;
        rebound=false;
    }
    worldDirty |= f!=fraction;
    fraction=f;
    bool show = hot>=attack && hot<=prey && held==none && now>=hoverTime+450;
    dirty |= show!=tipVisible;
    tipVisible=show;
    auto ready = Clock::now();
    std::vector<Block> old;
    std::optional<Block> previous;
    bool changed=dirty;
    if (changed) {
        old.swap(blocks);
        previous=std::move(tip);
        tip.reset();
        auto before=map;
        layout();
        // A scroll or reflow can bring a new control under a stationary pointer.
        if (held==none && hot!=hit(pointer)) {
            hot=hit(pointer);
            hoverTime=now;
            tipVisible=false;
            blocks.clear();
            layout();
        }
        if (tipVisible) tooltip();
        worldDirty |= before!=map;
        dirty=false;
    }
    auto laid = Clock::now();
    if (previous && previous!=tip && previous->area.x<map.right()) worldDirty=true;
    std::uint64_t bytes=0;
    bool tipDirty=changed && previous!=tip;
    auto present = [&](Box b) {
        if (tip) {
            auto overlap=b.cut(tip->area);
            tipDirty |= overlap.w>0 && overlap.h>0;
        }
        blit(back.get(),b,front.get(),b.x,b.y);
        bytes+=std::uint64_t(b.w)*b.h*4;
    };
    if (changed) {
        for (size_t i=0; i<blocks.size(); ++i) {
            const auto& b = blocks[i];
            if (!b.area.w || (i<old.size() && old[i]==b)) continue;
            b.paint(back.get(),text);
            present(b.area);
        }
        if (previous && previous!=tip) present(previous->area);
    }
    if (worldDirty) {
        terrain.resize(size_t(map.w)*map.h*4);
        trial::render(session,view,f,terrain);
        auto src = surface(map.w,map.h,terrain.data());
        Box region{0,0,map.w,map.h};
        if (keyboard && focus==world)
            Canvas{src.get(),region}.rect(region,0xffd479,0,px(3));
        blit(src.get(),region,front.get(),map.x,map.y);
        bytes+=terrain.size();
        worldDirty=false;
    }
    if (tip && tipDirty) {
        Box r=tip->area;
        auto saved=surface(r.w,r.h);
        blit(back.get(),r,saved.get(),0,0);
        tip->paint(back.get(),text);
        present(r);
        blit(saved.get(),{0,0,r.w,r.h},back.get(),r.x,r.y);
    }
    old.clear();
    previous.reset();
    auto finish=Clock::now();
    return {changed ? elapsed(ready,laid) : 0, bytes ? elapsed(laid,finish) : 0,
            elapsed(start,finish),bytes,bytes!=0};
}
} // namespace painter
