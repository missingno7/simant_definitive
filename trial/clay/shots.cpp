#include "screen.hpp"
#include <algorithm>
#include <iostream>

namespace ui {
void Screen::verify(Moment m) const {
    bool start=m==Moment::start;
    auto& pin=game.pinned();
    if (game.step()!=step_of(m) || bool(pin)==start || expanded==start ||
        shown.to_ulong()!=(start?3u:7u) ||
        (pin && (pin->gone!=(m==Moment::gone) || data.orders.at(0).enabled)) ||
        (m==Moment::long_text && side!=minimum()) ||
        (m==Moment::focus && (!keyboard || focus!=range)) ||
        (m==Moment::refused && (!showTip || hot!=attack)))
        throw std::runtime_error("Script failed at " + std::string(name(m)));
}

void Screen::testControls() {
    auto expect=[](bool ok) {
        if (!ok) throw std::runtime_error("Clay input check failed");
    };
    verify(Moment::focus);
    auto partial=frame(.75,time+.01);
    expect(partial.repainted && partial.pixel_bytes<image().size());
    std::vector<uint8_t> saved(image().begin(),image().end());
    paint(false);
    expect(std::ranges::equal(saved,image()));
    auto press=[&](Key k) { run(k); frame(shot_fraction,time+.01); };
    press(Key::space);
    expect(data.points.size()==32);
    press(Key::enter);
    expect(data.points.size()==16);
    press(Key::shift_tab);
    expect(focus==series0+9);
    press(Key::enter);
    expect(shown[9]);
    press(Key::tab);
    press(Key::tab);
    expect(focus==edge);
    press(Key::space);
    expect(side==minimum());
    press(Key::tab);
    expect(focus==unpin);
    press(Key::tab);
    auto hash=game.engine().state_hash();
    press(Key::enter);
    expect(focus==attack && game.engine().state_hash()==hash);
    press(Key::tab);
    press(Key::tab);
    expect(focus==attack+2 && data.orders.at(2).enabled);
    press(Key::space);
    expect(game.pinned()->last.controlled);
    for (int i=0;i<3;++i) press(Key::shift_tab);
    expect(focus==unpin);
    auto scroll=[&](int c) {
        SDL_Event e{};
        e.type=SDL_EVENT_MOUSE_WHEEL;
        auto b=bounds(c);
        e.wheel.mouse_x=b.x+b.width/2;
        e.wheel.mouse_y=b.y+b.height/2;
        e.wheel.y=-1;
        dispatch(e);
        frame(shot_fraction,time+.01);
    };
    if (!small() && d.height==px(720)) {
        scroll(events);
        expect(Clay_GetScrollContainerData(id(events)).scrollPosition->y<0);
    }
    int zoom=view.zoom;
    scroll(world);
    expect(view.zoom<zoom);
    int left=view.left;
    mouse(SDL_EVENT_MOUSE_BUTTON_DOWN,pointer);
    mouse(SDL_EVENT_MOUSE_MOTION,{pointer.x+px(12),pointer.y});
    mouse(SDL_EVENT_MOUSE_BUTTON_UP,pointer);
    frame(shot_fraction,time+.01);
    expect(view.left==left-px(12));
    for (int i=0;i<32 && focus!=unpin;++i) press(Key::tab);
    expect(focus==unpin);
    press(Key::enter);
    expect(!game.pinned() && !frame(shot_fraction,time+.01).repainted);
}
}

int main(int argc,char** argv) try {
    using namespace ui;
    if (argc==2 && SV(argv[1])=="--test") {
        for (auto size : {shots[0],shots[1],shots[3]}) {
            for (int scale : {100,125,150,200}) {
                Display d{size.width,size.height,scale};
                std::cout << d.width << ' ' << scale << std::endl;
                Screen(script(Moment::focus,d)).testControls();
                Screen(script(Moment::long_text,d)).verify(Moment::long_text);
            }
        }
        return 0;
    }
    for (auto d : shots) for (auto m : moments) {
        Screen screen(script(m,d));
        screen.verify(m);
        auto path=shot_path(SHOT_DIR,m,d);
        write_png(path,d.width,d.height,screen.image());
        std::cout << path.filename().string() << std::endl;
    }
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
