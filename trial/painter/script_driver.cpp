#include "screen.hpp"
#include <stdexcept>

namespace painter {
using namespace trial;
namespace {
void require(bool ok,const char* why) {
    if (!ok) throw std::runtime_error(why);
}
SDL_Event mouse(Pointer action, Pixel p, Uint64 ms) {
    SDL_Event e{};
    e.common.timestamp=ms*SDL_NS_PER_MS;
    if (action==Pointer::move) {
        e.type=SDL_EVENT_MOUSE_MOTION;
        e.motion.x=float(p.x);
        e.motion.y=float(p.y);
    } else {
        e.button.down=action==Pointer::press;
        e.type=e.button.down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.button=SDL_BUTTON_LEFT;
        e.button.x=float(p.x);
        e.button.y=float(p.y);
    }
    return e;
}
SDL_Event keypress(Key key,bool down,Uint64 ms) {
    SDL_Event e{};
    e.type=down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    e.key.timestamp=ms*SDL_NS_PER_MS;
    e.key.down=down;
    e.key.key=key==Key::enter ? SDLK_RETURN : key==Key::space ? SDLK_SPACE : SDLK_TAB;
    if (key==Key::shift_tab) e.key.mod=SDL_KMOD_SHIFT;
    return e;
}
}

Box Screen::region(Region r) const {
    switch (r) {
    case Region::worker: {
        auto [x,y]=project(view,worker(session).cell);
        return {map.x+x-view.zoom/2,map.y+y-view.zoom/2,view.zoom,view.zoom};
    }
    case Region::window: return window;
    case Region::statistics_toggle: return control(statistics).box;
    case Region::black_food: return control(Id(firstSeries+int(Series::black_food))).box;
    case Region::attack: return control(attack).box;
    case Region::inspector_edge: return control(edge).box;
    }
    throw std::logic_error("Unknown scripted region");
}

void replay(Screen& screen,const Script& plan) {
    Uint64 now=0;
    screen.frame(1,now);
    for (const auto& action : plan.actions) {
        now+=16;
        if (auto step=std::get_if<RunTo>(&action)) screen.run(step->step);
        else if (auto m=std::get_if<Mouse>(&action)) {
            auto box=screen.region(m->region);
            Pixel p{box.x+int(m->x*box.w),box.y+int(m->y*box.h)};
            screen.event(mouse(m->event,p,now));
        } else {
            auto key=std::get<Key>(action);
            for (bool down : {true,false}) screen.event(keypress(key,down,now));
        }
        screen.frame(1,now);
    }
    screen.frame(shot_fraction,now+600);
}

void Screen::verify(Moment m) const {
    bool open=m!=Moment::start;
    require(session.step()==step_of(m) && expanded==open && bool(session.pinned())==open,"Wrong moment");
    require(tip.has_value()==(m==Moment::refused),"Wrong tooltip");
    if (!open) return;
    require(session.pinned()->gone==(m==Moment::gone),"Lost subject");
    require(shown[0] && shown[1] && shown[2] && std::ranges::count(shown,true)==3 && !period,"Wrong series");
    require(!data.orders[0].enabled,"Ally can be attacked");
    if (m==Moment::focus) require(keyboard && focus==range,"Range focus missing");
    if (m==Moment::long_text) require(inspector==px(320),"Splitter did not reach minimum");
}

void Screen::test_controls() {
    Uint64 now=1000;
    auto press=[&](Key key) {
        for (bool down : {true,false}) {
            event(keypress(key,down,++now));
            frame(shot_fraction,now);
        }
    };
    press(Key::space);
    require(period==1,"Range activation failed");
    press(Key::enter);
    require(period==2,"Second range activation failed");
    press(Key::shift_tab);
    require(focus==range-1,"Reverse tab failed");
    press(Key::space);
    require(shown.back(),"Series activation failed");
    for (size_t i=0; i<controls.size() && focus!=attack; ++i) press(Key::shift_tab);
    require(focus==attack,"Attack unreachable");
    auto hash=session.engine().state_hash();
    press(Key::enter);
    require(session.engine().state_hash()==hash,"Disabled button changed game");
    auto send=[&](Pointer action,Pixel p) {
        event(mouse(action,p,++now));
        frame(shot_fraction,now);
    };
    auto a=control(attack).box;
    send(Pointer::move,{a.cx(),a.cy()});
    now+=500;
    frame(shot_fraction,now);
    require(tip.has_value(),"Missing delayed tooltip");
    send(Pointer::move,{map.cx(),map.cy()});
    require(!tip,"Stale tooltip");
    press(Key::shift_tab);
    press(Key::enter);
    require(history.offset==std::min(listRow,history.limit),"Transition scroll failed");
    press(Key::shift_tab);
    press(Key::enter);
    require(!session.pinned(),"Unpin failed");
    Pixel p{map.cx(),map.cy()};
    int initial=view.left;
    send(Pointer::press,p);
    p.x+=px(16);
    send(Pointer::move,p);
    send(Pointer::release,p);
    require(view.left==initial-px(16) && !session.pinned(),"Drag interpreted as click");
    SDL_Event wheel{};
    wheel.type=SDL_EVENT_MOUSE_WHEEL;
    wheel.wheel.y=1;
    int z=view.zoom;
    event(wheel);
    frame(shot_fraction,++now);
    require(view.zoom>z,"Wheel zoom failed");

    auto bytes=pixels();
    std::vector<Uint8> incremental(bytes.begin(),bytes.end());
    blocks.clear();
    dirty=worldDirty=true;
    frame(shot_fraction,++now);
    require(std::ranges::equal(pixels(),incremental),"Incremental presentation differs from full paint");
    auto idle=frame(shot_fraction,now+600);
    require(!idle.repainted && !idle.pixel_bytes,"Idle repaint");
}
} // namespace painter
