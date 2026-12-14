#include "screen.hpp"
#include <algorithm>
#include <utility>

namespace ui {
static SDL_Surface* surface(Display d) {
    auto s=SDL_CreateSurface(d.width,d.height,SDL_PIXELFORMAT_RGBA32);
    if (!s || s->pitch!=4*d.width || !SDL_SetSurfaceBlendMode(s,SDL_BLENDMODE_NONE))
        throw std::runtime_error(std::string("Cannot create RGBA surface ")+SDL_GetError());
    return s;
}

Screen::Screen(const Script& script)
    : tr(script.strings), d(script.display), memory(Clay_MinMemorySize()),
      back(surface(d),SDL_DestroySurface), front(surface(d),SDL_DestroySurface) {
    context=Clay_Initialize(Clay_CreateArenaWithCapacityAndMemory(memory.size(),memory.data()),
        {float(d.width),float(d.height)}, {[](Clay_ErrorData err) {
            throw std::runtime_error(std::string(err.errorText.chars,err.errorText.length));
        }});
    fonts.hook();
    setWidth(px(roomy()?404:352));
    frame(1,0);
    for (auto& action : script.actions) {
        run(action);
        frame(1,time+.01);
    }
    frame(shot_fraction,time+.5);
}
Screen::~Screen() { Clay_SetCurrentContext(nullptr); }

void Screen::refresh() {
    Clay_SetCurrentContext(context);
    Clay_UpdateScrollContainers(false,{0,std::exchange(wheel,0.f)},1.f/60);
    data.bind(game,tr,span,shown);
    layout();
}

int Screen::maximum() const {
    return std::min(int(px(560)),d.width-px(320));
}
void Screen::setWidth(int size) {
    side=std::clamp(size,minimum(),maximum());
}

void Screen::activate(int c) {
    if (c==reset) manual=false;
    else if (c==zoomOut || c==zoomIn) {
        auto b=bounds(world);
        panZoom(c==zoomIn ? 1 : -1,{b.x+b.width/2,b.y+b.height/2});
    } else if (c==toggle) expanded=!expanded;
    else if (c>=series0 && c<range) shown.flip(c-series0);
    else if (c==range) span=(span+1)%3;
    else if (c==edge) setWidth(side==minimum() ? px(roomy()?404:352) : minimum());
    else if (c==unpin) {
        game.unpin();
        focus=edge;
    } else if (c>=attack && c<events && game.pinned()) {
        auto& order=data.orders.at(c-attack);
        if (order.enabled && game.apply(order.command)!=Admission::allowed)
            throw std::logic_error("Command admission changed");
    }
}

void Screen::panZoom(int delta,Clay_Vector2 cursor) {
    auto r=bounds(world);
    int zoom=std::clamp(view.zoom+delta*px(4),int(px(8)),int(px(64)));
    auto offset=[&](int origin,float anchor) {
        return int(std::round((origin+anchor)*zoom/view.zoom-anchor));
    };
    view.left=offset(view.left,cursor.x-r.x);
    view.top=offset(view.top,cursor.y-r.y);
    view.zoom=zoom;
    manual=true;
}

void Screen::mouse(Uint32 type,Clay_Vector2 p) {
    pointer=p;
    Clay_SetPointerState(p,type==SDL_EVENT_MOUSE_BUTTON_DOWN || (type==SDL_EVENT_MOUSE_MOTION && down));
    int hit=Clay_PointerOver(id(world)) ? world : none;
    for (int c : tabs) if (Clay_PointerOver(id(c))) hit=c;
    dirty |= hit!=hot || keyboard || down || type!=SDL_EVENT_MOUSE_MOTION;
    keyboard=false;
    if (hit!=hot) hoverSince=time;
    hot=hit;
    if (type==SDL_EVENT_MOUSE_BUTTON_DOWN) {
        down=hot;
        focus=hot==world ? none : hot;
        origin=p;
        panStart=view;
        baseWidth=side;
        dragging=false;
    } else if (down) {
        int dx=int(p.x-origin.x),dy=int(p.y-origin.y);
        if (down==edge) setWidth(baseWidth-dx);
        if (down==world && (dragging || std::abs(dx)+std::abs(dy)>px(4))) {
            manual=dragging=true;
            view.left=panStart.left-dx;
            view.top=panStart.top-dy;
        }
        if (type==SDL_EVENT_MOUSE_BUTTON_UP) {
            if (down==world && hot==world && !dragging) {
                auto r=pixels(bounds(world));
                auto target=pick(game,view,interpolation,{int(p.x)-r.x,int(p.y)-r.y});
                if (target.individual) {
                    game.pin(*target.individual);
                    manual=false;
                }
            } else if (down==hot && down!=edge) activate(down);
            down=none;
        }
    }
}

void Screen::reveal(int c) {
    int container=none;
    if (expanded && (small() || narrow()) && c>=series0 && c<range) container=stats;
    if (small() && c>=attack && c<=events) container=details;
    if (!container) return;
    auto scroll=Clay_GetScrollContainerData(id(container));
    auto panel=bounds(container), item=bounds(c);
    auto& y=scroll.scrollPosition->y;
    if (item.y<panel.y) y+=panel.y-item.y+px(4);
    else if (item.y+item.height>panel.y+panel.height)
        y-=item.y+item.height-panel.y-panel.height+px(4);
}

void Screen::key(SDL_Keycode k,bool pressed,bool shift) {
    keyboard=true;
    if (k==SDLK_TAB && pressed) {
        auto it=std::ranges::find(tabs,focus);
        if (shift) focus=it==tabs.begin() ? tabs.back() : *std::prev(it);
        else focus=it==tabs.end() || ++it==tabs.end() ? tabs.front() : *it;
        reveal(focus);
    } else if (k==SDLK_RETURN || k==SDLK_SPACE) {
        if (pressed) keyDown=focus;
        else if (std::exchange(keyDown,int(none))==focus) activate(focus);
    } else if (pressed && focus==edge && (k==SDLK_LEFT || k==SDLK_RIGHT))
        setWidth(side+(k==SDLK_LEFT ? px(16) : -px(16)));
    else if (pressed && (k==SDLK_UP || k==SDLK_DOWN)) {
        int c=focus==events && !small() ? events : focus>=attack ? details : stats;
        auto scroll=Clay_GetScrollContainerData(id(c));
        if (scroll.found) scroll.scrollPosition->y+=k==SDLK_UP ? px(32) : -px(32);
    }
}

void Screen::dispatch(const SDL_Event& e) {
    Clay_SetCurrentContext(context);
    switch (e.type) {
    case SDL_EVENT_MOUSE_MOTION: mouse(e.type,{e.motion.x,e.motion.y}); break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (e.button.button==SDL_BUTTON_LEFT) mouse(e.type,{e.button.x,e.button.y});
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        if (!e.wheel.y) break;
        dirty=true;
        mouse(SDL_EVENT_MOUSE_MOTION,{e.wheel.mouse_x,e.wheel.mouse_y});
        if (hot==world) panZoom(e.wheel.y>0 ? 1 : -1,pointer);
        else wheel+=e.wheel.y*px(48)/10.f;
        break;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        dirty=true;
        key(e.key.key,e.type==SDL_EVENT_KEY_DOWN,e.key.mod & SDL_KMOD_SHIFT);
        break;
    default: break;
    }
}

void Screen::run(const Action& action) {
    if (auto step=std::get_if<RunTo>(&action)) {
        game.run_to(step->step);
        dirty=true;
    } else if (auto k=std::get_if<Key>(&action)) {
        for (auto type : {SDL_EVENT_KEY_DOWN,SDL_EVENT_KEY_UP}) {
            SDL_Event e{};
            e.type=type;
            e.key.key=*k==Key::enter ? SDLK_RETURN : *k==Key::space ? SDLK_SPACE : SDLK_TAB;
            e.key.mod=*k==Key::shift_tab ? SDL_KMOD_SHIFT : SDL_KMOD_NONE;
            dispatch(e);
        }
    } else {
        auto m=std::get<Mouse>(action);
        Box b{0,0,float(d.width),float(d.height)};
        switch (m.region) {
        case Region::worker: {
            auto pos=project(view,worker(game).cell);
            auto worldBox=bounds(world);
            float z=float(view.zoom);
            b={worldBox.x+pos.x-z/2,worldBox.y+pos.y-z/2,z,z};
            break;
        }
        case Region::statistics_toggle: b=bounds(toggle); break;
        case Region::black_food: b=bounds(series0+int(Series::black_food)); break;
        case Region::attack: b=bounds(attack); break;
        case Region::inspector_edge: b=bounds(edge); break;
        case Region::window: break;
        }
        float x=float(b.x+m.x*b.width),y=float(b.y+m.y*b.height);
        SDL_Event e{};
        if (m.event==Pointer::move) {
            e.type=SDL_EVENT_MOUSE_MOTION;
            e.motion.x=x; e.motion.y=y;
        } else {
            e.type=m.event==Pointer::press ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
            e.button.x=x; e.button.y=y; e.button.button=SDL_BUTTON_LEFT;
        }
        dispatch(e);
    }
}
}
