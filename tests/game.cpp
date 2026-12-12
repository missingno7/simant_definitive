#include "check.hpp"
#include "play.hpp"
#include "simant/catalogue.hpp"
#include "simant/oracle/snapshot.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>
#endif

namespace {
using namespace play;

constexpr View sizes[]={{1280,720},{1920,1080},{2560,1440},{3440,1440},{3840,2160}};
bool intersects(Box a,Box b) {
    return a.x<b.right() && b.x<a.right() && a.y<b.bottom() && b.y<a.bottom();
}

void bounds(const Layout& l) {
    CHECK(l.screen.contains(l.top) && l.screen.contains(l.strip) && l.screen.contains(l.world));
    CHECK(!intersects(l.top,l.strip) && !intersects(l.top,l.world) && !intersects(l.world,l.strip));
    CHECK(l.world.w==l.screen.w);
    CHECK(100*l.world.h>=(l.screen.w==1280 ? 60 : 65)*l.screen.h);
    std::vector<Box> text;
    for (const auto& i:l.items) {
        CHECK(l.screen.contains(i.box));
        CHECK(i.box.w>0 && i.box.h>0);
        if (!i.label.width) continue;
        const Box ink{i.box.cx()-i.label.width/2,i.box.cy()-i.label.height/2,i.label.width,i.label.height};
        CHECK(i.box.contains(ink));
        if (l.world.contains(ink)) continue;
        CHECK(l.top.contains(ink) || l.strip.contains(ink));
        for (auto prev:text) CHECK(!intersects(prev,ink));
        text.push_back(ink);
    }
    if (l.menu.w) CHECK(l.world.contains(l.menu));
}

void inspect(const Assets& assets,Type& type) {
    for (auto mode : {"quick","tutorial","full","experimental"}) {
        Session s(assets,mode_number(mode),12345);
        script(s,mode_number(mode)==1 ? 1580 : 48);
        for (auto v:sizes) {
            v.mouse_x=v.width-1;
            v.mouse_y=v.height/2;
            auto l=layout(type,s,v);
            CHECK(l.scale==(v.height==2160 ? 200 : v.height==1440 ? 125 : 100));
            bounds(l);
            CHECK(!l.verbs.empty());
            for (const auto& verb:l.verbs)
                CHECK(availability(s.game(),verb.command,simant::TargetView::after_scroll).allowed());
            CHECK(l.menu.w>0);
            v.mouse_x=1;
            v.mouse_y=l.world.bottom()-1;
            bounds(layout(type,s,v));
        }
        const auto v=layout(type,s,{1920,1080,1.5f});
        CHECK(v.scale==150);
        bounds(v);
        if (mode_number(mode)==2) {
            const auto click=std::get<Command>(v.shortcut("F4"));
            s.issue(click);
            CHECK(in_yard(s.game()));
            const auto yard=layout(type,s,sizes[0]);
            bounds(yard);
            CHECK(yard.yard);
            CHECK(!draw(assets,s,yard).flatten().pixels.empty());
            s.issue(std::get<Command>(yard.shortcut("F3")));
            CHECK(!in_yard(s.game()) && logical_view(s.game()).plane==3);
        }
    }
}

void input(const Assets& assets,Type& type) {
    Session s(assets,mode_number("quick"),234);
    const auto& g=s.game();
    auto key=[&](std::string_view k) {
        auto a=layout(type,s,sizes[0]).shortcut(k);
        CHECK(std::holds_alternative<Command>(a));
        s.issue(std::get<Command>(a));
    };
    key("F1");
    CHECK(logical_view(g).plane==1);
    key("F3");
    CHECK(logical_view(g).plane==3);
    key("F2");
    CHECK(logical_view(g).plane==2);
    key("P");
    CHECK(progress(g).paused);
    for (int n=0;n<4;++n) {
        const auto l=layout(type,s,sizes[1]);
        auto it=std::ranges::find_if(l.items,[&](const Item& i) {
            auto c=std::get_if<Command>(&i.action);
            return c && c->kind==K::speed && c->value.raw()==n;
        });
        CHECK(it!=l.items.end());
        if (it==l.items.end()) continue;
        s.issue(std::get<Command>(l.click(it->box.cx(),it->box.cy())));
        CHECK(progress(g).speed.raw()==n && !progress(g).paused);
    }
    key("1");
    CHECK(player_status(g).followers>0);
    key("3");
    key("Shift 2");
    key("4");
    CHECK(player_status(g).followers==0);
    key("X");
    CHECK(simant::tools(g).exchanging);
    key("X");
    CHECK(!simant::tools(g).exchanging);
    const auto v=logical_view(g);
    const int x=v.origin[0].raw()>0 ? v.origin[0].raw()-1 : v.columns.raw();
    const int y=v.origin[1].raw()+v.rows.raw()/2;
    const auto b=layout(type,s,sizes[0]).cell(x,y);
    View camera=sizes[0];
    camera.mouse_x=b.cx();
    camera.mouse_y=b.cy();
    auto l=layout(type,s,camera);
    const auto walk=std::get<Command>(l.shortcut("W"));
    CHECK(walk.kind==K::walk && walk.value.raw()==x && walk.y.raw()==y);
    CHECK(!availability(g,walk).allowed());
    CHECK(availability(g,walk,simant::TargetView::after_scroll).allowed());
    s.issue(walk);
    CHECK(availability(g,walk).allowed());
    CHECK(player_status(g).moving);
}

std::vector<std::string> run(const Assets& assets,View view,int cadence,Image* last=nullptr) {
    Type type;
    Session s(assets,mode_number("quick"),12345);
    std::vector<std::string> states;
    for (unsigned pass=0;pass<8;++pass) {
        if (pass==0) s.issue({K::speed,3});
        if (pass==1) s.issue({K::plane,1});
        if (pass==2) {
            Command walk{K::walk,30,25};
            walk.plane=simant::i16{1};
            s.issue(walk);
        }
        if (pass==3) s.issue({K::recruit,5});
        if (pass==4) s.issue({K::release,1});
        if (pass==5 || pass==6) s.issue({K::pause});
        if (pass==7) s.issue({K::plane,2});
        CHECK(s.pass());
        s.audio();
        for (int f=0;f<cadence;++f) {
            view.mouse_x=view.width/2+f*10;
            view.mouse_y=view.height/3;
            auto l=layout(type,s,view);
            bounds(l);
            auto pixels=draw(assets,s,l).flatten();
            if (last) *last=std::move(pixels);
        }
        states.push_back(simant::oracle::snapshot(s.game(),pass));
    }
    return states;
}
} // namespace

int main() try {
#if defined(_MSC_VER) && defined(_DEBUG)
    _CrtSetReportMode(_CRT_ASSERT,_CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT,_CRTDBG_FILE_STDERR);
#endif
    const auto dir=std::getenv("SIMANT_ASSETS");
    if (!dir) return 77;
    const play::Assets assets(dir);
    play::Type type;
    inspect(assets,type);
    input(assets,type);
    // Compare complete observations, without even the collision risk of a hash.
    const auto baseline=run(assets,sizes[0],0);
    play::Image a(1,1),b(1,1);
    CHECK(run(assets,sizes[0],1,&a)==baseline);
    CHECK(run(assets,sizes[0],1,&b)==baseline);
    CHECK(a.w==1280 && a.h==720 && a.pixels==b.pixels);
    CHECK(std::ranges::all_of(a.pixels,[](auto p){return p.a==255;}));
    CHECK(run(assets,{1920,1080,1.5f,5},2)==baseline);
    CHECK(run(assets,{2560,1440,1,3},1)==baseline);
    CHECK(run(assets,{3840,2160,2,7},1)==baseline);
    return simant_test::result();
} catch (const std::exception& e) {
    std::cerr << "test_game: " << e.what() << '\n';
    return 1;
}
