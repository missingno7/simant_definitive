#include "screen.hpp"
#include <cmath>
#include <stdexcept>

namespace painter {
const Control& Screen::control(Id id) const {
    for (auto& c : controls) if (c.id==id) return c;
    throw std::logic_error("Missing control "+std::to_string(id));
}

Id Screen::hit(Pixel p) const {
    for (const auto& c : controls) {
        if (!c.box.has(p.x,p.y)) continue;
        if (c.id>=transitions && c.id<=prey && !side.viewport.has(p.x,p.y)) continue;
        if (c.id>=firstSeries && c.id<range && !stats.viewport.has(p.x,p.y)) continue;
        return c.id;
    }
    return none;
}

void Screen::zoom(int delta,Pixel anchor) {
    auto v=view;
    int z=std::clamp(v.zoom+delta*px(4),px(8),px(64));
    auto scale=[&](int origin,int cursor) {
        return int(std::round(double(origin+cursor)*z/v.zoom))-cursor;
    };
    v.left=scale(v.left,anchor.x-map.x);
    v.top=scale(v.top,anchor.y-map.y);
    v.zoom=z;
    manual=v;
    worldDirty=dirty=true;
}

void Screen::activate(Id id) {
    if (id==none || !control(id).enabled) return;
    dirty=true;
    if (id==world) {
        Pixel p=keyboard ? Pixel{map.cx(),map.cy()} : pointer;
        auto target=trial::pick(session,view,fraction,{p.x-map.x,p.y-map.y});
        if (target.individual) {
            session.pin(*target.individual);
            history.offset=side.offset=0;
            manual.reset();
            rebound=true;
        }
    } else if (id==minus || id==plus) zoom(id==plus ? 1 : -1,{map.cx(),map.cy()});
    else if (id==reset) { manual.reset(); worldDirty=true; }
    else if (id==unpin) {
        session.unpin();
        rebound=true;
        focus=world;
    } else if (id>=attack && id<=prey) {
        if (session.apply(data.orders[id-attack].command)!=simant::Admission::allowed)
            throw std::runtime_error("Admission changed since last presentation");
        rebound=true;
    } else if (id==statistics) expanded=!expanded;
    else if (id>=firstSeries && id<range) shown[id-firstSeries]=!shown[id-firstSeries];
    else if (id==range) {
        period=keyboard || rangeIndex<0 ? (period+1)%3 : (pointer.x-control(range).box.x)/rangeIndex;
    } else if (id==transitions) scroll(history,listRow);
    else if (id==edge && keyboard) inspector=px(360);
}

void Screen::scroll(Scroll& s,int delta) {
    int before=s.offset;
    s.move(delta);
    dirty |= before!=s.offset;
}

void Screen::reveal(Id id) {
    Box b=control(id).box;
    auto ensure=[&](Scroll& s) {
        if (b.y<s.viewport.y) scroll(s,b.y-s.viewport.y);
        else if (b.bottom()>s.viewport.bottom()) scroll(s,b.bottom()-s.viewport.bottom());
    };
    if (id>=transitions && id<=prey) ensure(side);
    if (id>=firstSeries && id<range) ensure(stats);
}

void Screen::navigate(bool reverse) {
    int n=int(controls.size()), i=0;
    while (i<n && controls[i].id!=focus) ++i;
    if (i==n) i=reverse ? 0 : -1;
    focus=controls[(i+(reverse ? n-1 : 1))%n].id;
    reveal(focus);
}

void Screen::move(Pixel p,Uint64 time) {
    if (scrolling) {
        auto& s=*scrolling;
        int travel=s.viewport.h-s.thumb.h;
        if (travel>0) {
            int target=(p.y-grip-s.viewport.y)*s.limit/travel;
            if (&s==&history) target=((target+listRow/2)/listRow)*listRow;
            scroll(s,target-s.offset);
        }
    }
    if (held==edge) {
        inspector=baseWidth+origin.x-p.x;
        dirty=true;
    }
    if (held==world && (dragged || std::abs(p.x-origin.x)+std::abs(p.y-origin.y)>px(4))) {
        auto v=view;
        v.left+=pointer.x-p.x;
        v.top+=pointer.y-p.y;
        manual=v;
        worldDirty=dirty=dragged=true;
    }
    pointer=p;
    Id next=hit(p);
    if (next!=hot) {
        hot=next;
        dirty=true;
        hoverTime=time;
    }
    if (hot==range) dirty=true;
}

void Screen::event(const SDL_Event& e) {
    auto time=e.common.timestamp/SDL_NS_PER_MS;
    if (e.type==SDL_EVENT_MOUSE_MOTION) {
        move({int(e.motion.x),int(e.motion.y)},time);
    } else if (e.type==SDL_EVENT_MOUSE_BUTTON_DOWN || e.type==SDL_EVENT_MOUSE_BUTTON_UP) {
        if (e.button.button!=SDL_BUTTON_LEFT) return;
        move({int(e.button.x),int(e.button.y)},time);
        dirty=true;
        if (e.type==SDL_EVENT_MOUSE_BUTTON_DOWN) {
            worldDirty |= keyboard && focus==world;
            keyboard=dragged=false;
            origin=pointer;
            baseWidth=inspector;
            for (auto s : {&side,&history,&stats}) {
                if (s==&stats && !expanded) continue;
                if (s!=&stats && !session.pinned()) continue;
                if (s==&history && !side.viewport.has(pointer.x,pointer.y)) continue;
                if (!s->limit || !s->viewport.has(pointer.x,pointer.y) ||
                    pointer.x<s->viewport.right()-px(8)) continue;
                scrolling=s;
                grip=pointer.y-s->thumb.y;
                if (grip<0 || grip>=s->thumb.h) grip=s->thumb.h/2;
                move(pointer,time);
                return;
            }
            held=focus=hot;
        } else {
            scrolling=nullptr;
            if (!dragged && held==hot && held!=transitions) activate(held);
            held=none;
        }
    } else if (e.type==SDL_EVENT_MOUSE_WHEEL) {
        int n=int(std::round(e.wheel.y))*(e.wheel.direction==SDL_MOUSEWHEEL_FLIPPED ? 1 : -1);
        if (hot==world) zoom(-n,pointer);
        else if (side.viewport.has(pointer.x,pointer.y)) {
            int before=history.offset;
            if (hot==transitions) scroll(history,n*listRow);
            if (before==history.offset) scroll(side,n*px(48));
        } else if (expanded && stats.viewport.has(pointer.x,pointer.y)) scroll(stats,n*px(48));
    } else if (e.type==SDL_EVENT_KEY_DOWN || e.type==SDL_EVENT_KEY_UP) {
        auto key=e.key.key;
        bool down=e.type==SDL_EVENT_KEY_DOWN;
        bool confirm=key==SDLK_RETURN || key==SDLK_SPACE;
        worldDirty |= focus==world;
        keyboard=dirty=true;
        if (key==SDLK_TAB && down) navigate(e.key.mod & SDL_KMOD_SHIFT);
        else if (confirm && down && !e.key.repeat) keyHeld=focus;
        else if (confirm && !down) {
            if (keyHeld==focus) activate(focus);
            keyHeld=none;
        } else if (down) {
            int dx=(key==SDLK_RIGHT)-(key==SDLK_LEFT);
            int dy=(key==SDLK_DOWN)-(key==SDLK_UP);
            int page=(key==SDLK_PAGEDOWN)-(key==SDLK_PAGEUP);
            if (focus>=statistics && expanded) scroll(stats,page*(stats.viewport.h-px(24)));
            if (focus>=unpin && focus<=prey) scroll(side,page*(side.viewport.h-px(24)));
            if (focus==edge) inspector-=dx*px(16);
            if (focus==transitions) scroll(history,dy*listRow);
            if (focus==range) period=(period+dx+3)%3;
            if (focus==world && (dx || dy)) {
                manual=view;
                manual->left+=dx*view.zoom;
                manual->top+=dy*view.zoom;
            }
        }
        worldDirty |= focus==world;
    }
}
} // namespace painter
