#include "check.hpp"
#include "play.hpp"
#include "simant/catalogue.hpp"
#include "simant/oracle/snapshot.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>
#endif

namespace {
using namespace play;

const View sizes[]={{1280,720},{1920,1080},{2560,1440},{3440,1440},{3840,2160}};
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

void panels(const Assets& assets,Type& type) {
    Session s(assets,mode_number("quick"),12345);
    script(s,1580);
    const auto& g=s.game();
    const auto reference=simant::oracle::snapshot(g,0);
    for (auto v:sizes) {
        for (auto key:{"Tab","R","L","G"}) {
            auto l=layout(type,s,v);
            apply_action(s,v,l,l.shortcut(key));
            l=layout(type,s,v);
            bounds(l);
            CHECK(l.dock.w && l.world.contains(l.dock) && l.dock.contains(l.viewport));
            CHECK(!l.body.empty());
            if (v.width==1280 && (v.panel==Panel::colony || v.panel==Panel::records)) CHECK(l.limit>0 && l.thumb.h>0);
            std::vector<Box> labels;
            for (const auto& item:l.body) {
                CHECK(item.box.w>0 && item.box.h>0);
                CHECK(item.box.x>=l.viewport.x && item.box.right()<=l.viewport.right());
                CHECK(item.box.y>=l.viewport.y && item.box.bottom()<=l.viewport.bottom()+l.limit);
                if (!item.label.width) continue;
                const Box ink{item.box.cx()-item.label.width/2,item.box.cy()-item.label.height/2,
                              item.label.width,item.label.height};
                CHECK(item.box.contains(ink));
                for (auto prev:labels) CHECK(!intersects(prev,ink));
                labels.push_back(ink);
            }
            const auto first=draw(assets,s,l).flatten();
            CHECK(first.pixels==draw(assets,s,layout(type,s,v)).flatten().pixels);
            v.mouse_x=l.viewport.cx();
            v.mouse_y=l.viewport.cy();
            CHECK(!layout(type,s,v).menu.w);
            apply_action(s,v,l,Select{Select::scroll,l.limit});
            auto end=layout(type,s,v);
            CHECK(end.offset==l.limit && end.body.back().box.bottom()<=end.viewport.bottom());
            if (l.limit) CHECK(end.thumb.bottom()==end.rail.bottom());
            v.mouse_x=v.mouse_y=-1;
        }
    }
    for (auto size:sizes) {
        size.panel=Panel::guide;
        for (const auto& [id,card]:s.cards()) {
            size.article=id.raw();
            bounds(layout(type,s,size));
        }
        size.article=0;
        for (const auto& term:s.glossary()) {
            size.definition=term.first;
            bounds(layout(type,s,size));
        }
    }
    CHECK(simant::oracle::snapshot(g,0)==reference);
    View v=sizes[1];
    v.panel=Panel::records;
    auto l=layout(type,s,v);
    CHECK(l.samples>1);
    for (auto b:l.charts) {
        CHECK(l.reading(b.x,b.cy())==0);
        CHECK(l.reading(b.right()-1,b.cy())==l.samples-1);
    }
    for (int i=0;i<10;++i) {
        apply_action(s,v,l,Select{Select::series,i});
        l=layout(type,s,v);
        bounds(l);
    }
    CHECK((v.series==std::array<int,4>{6,7,8,9}));
    apply_action(s,v,l,l.shortcut("Tab"));
    CHECK(v.panel==Panel::colony);
    for (int index=0;index<2;++index) {
        l=layout(type,s,v);
        const auto b=l.triangles[static_cast<unsigned>(index)];
        auto cmd=std::get<Command>(l.click(b.cx(),b.cy()));
        const auto kind=index ? simant::AllocationKind::caste : simant::AllocationKind::behavior;
        CHECK(cmd.kind==(index ? K::caste_weights : K::behavior_weights));
        s.issue(cmd);
        CHECK(!allocation(g,kind).automatic && allocation(g,kind).shares==cmd.weights);
        CHECK(logical_view(g).open_views.front()==simant::Window::edit);
        const auto choices=allocation_details(g,kind);
        for (int i=0;i<3;++i) {
            s.issue({index ? K::caste_preset : K::behavior_preset,simant::i16::wrap(i)});
            CHECK(allocation(g,kind).shares==choices.presets[simant::i16::wrap(i)]);
        }
        s.issue({index ? K::caste_automatic : K::behavior_automatic,1});
        CHECK(allocation(g,kind).automatic);
    }
    apply_action(s,v,l,l.shortcut("Escape"));
    CHECK(v.panel==Panel::closed);
}

void overlays(const Assets& assets,Type& type) {
    Session s(assets,mode_number("quick"),12345);
    script(s,1580);
    const auto& g=s.game();
    const auto reference=simant::oracle::snapshot(g,0);
    for (auto v:sizes) {
        auto l=layout(type,s,v);
        CHECK(!l.field && l.map.w && l.previews.w);
        CHECK(l.world.contains(l.overview) && l.world.contains(l.previews) && !intersects(l.overview,l.previews));
        for (auto a:{Local::choose_scent,Local::find,Local::fold_map,Local::fold_previews}) {
            apply_action(s,v,l,a);
            l=layout(type,s,v);
            bounds(l);
            CHECK(!intersects(l.previews,l.overview));
        }
        CHECK(!v.previews && !v.overview && !l.map.w);
        apply_action(s,v,l,Local::fold_map);
        apply_action(s,v,l,Local::fold_previews);
        for (int i=1;i<=5;++i) {
            apply_action(s,v,l,l.shortcut("S"));
            l=layout(type,s,v);
            CHECK(l.field && l.scent==i);
            bounds(l);
        }
        apply_action(s,v,l,l.click(l.map.cx(),l.map.cy()));
        CHECK(v.location && v.location->x==64 && v.location->y==32);
        v.panel=Panel::colony;
        l=layout(type,s,v);
        CHECK(v.width!=1280 || (!l.previews.w && !l.overview.w));
        CHECK(!intersects(l.dock,l.previews) && !intersects(l.dock,l.overview));
    }
    CHECK(!s.reading_times().empty());
    CHECK(static_cast<int>(s.reading_times().size())==history_series(g,simant::Series::black_population).count.raw());
    auto v=sizes[0];
    const auto plain=draw(assets,s,layout(type,s,v));
    v.scent=1;
    auto l=layout(type,s,v);
    auto tinted=draw(assets,s,l);
    CHECK(plain.world.pixels!=tinted.world.pixels);
    CHECK(tinted.world.pixels==draw(assets,s,layout(type,s,v)).world.pixels);
    for (int x=0;x<128;++x) for (int y=0;y<64;++y) {
        const auto level=l.field->level(x,y);
        CHECK(level>=0 && level<=4);
        if (level) CHECK(!l.field->exterior(x,y));
        else if (!x || x==127 || !y || y==63) CHECK(l.field->exterior(x,y));
        else if (l.field->exterior(x+1,y) || l.field->exterior(x-1,y) ||
                 l.field->exterior(x,y+1) || l.field->exterior(x,y-1)) CHECK(l.field->exterior(x,y));
    }
    for (const auto& item:l.items) {
        const auto* c=std::get_if<Command>(&item.action);
        if (!c || !l.strip.contains(item.box)) continue;
        v.mouse_x=item.box.cx();
        v.mouse_y=item.box.cy();
        CHECK(!layout(type,s,v).hint.empty());
    }
    CHECK(simant::oracle::snapshot(g,0)==reference);
    s.issue({K::speed,3});
    s.issue({K::option_toggle,5});
    s.issue({K::recruit,1000});
    Command walk{K::walk,110,31};
    walk.plane=simant::i16{1};
    s.issue(walk);
    bool hunger=false, chatter=false, fight=false, attack=false;
    for (int i=0;i<80 && !(hunger && chatter && fight && attack);++i) {
        CHECK(s.pass());
        const auto player=player_status(g);
        const auto before=simant::oracle::snapshot(g,1);
        auto verify=[&](View state) {
            const auto view=layout(type,s,state);
            bounds(view);
            CHECK(draw(assets,s,view).flatten().pixels==draw(assets,s,layout(type,s,state)).flatten().pixels);
        };
        if (!chatter && notifications(g).speech) {
            chatter=true;
            verify(sizes[0]);
        }
        if (!hunger && player.health<=player.warning) {
            hunger=true;
            for (const auto& size:sizes) {
                const auto danger=layout(type,s,size);
                CHECK(danger.danger.a);
                bounds(danger);
            }
            verify(v);
        }
        if (!fight || !attack) for (const auto& entry:s.plane_scene(1)) {
            if (!entry.actor) continue;
            const auto x=entry.at.x, y=entry.at.y;
            if (!fight && entry.actor->caste==simant::scene::Caste::fight) {
                fight=true;
                if (logical_view(g).plane!=1) break;
                verify(sizes[0]);
            }
            if (!attack && logical_view(g).plane==1 && entry.actor->colony==simant::Side::red &&
                entry.actor->caste==simant::scene::Caste::soldier) {
                const auto t=target(g,x.raw(),y.raw());
                if (t.verbs.empty() || t.verbs.front().command.kind!=K::attack) continue;
                CHECK(t.name.starts_with("Red "));
                attack=true;
                auto raid=sizes[0];
                raid.location=simant::Anchor{simant::Anchor::Kind::cell,1,x,y};
                auto tile=layout(type,s,raid).cell(x.raw(),y.raw());
                raid.mouse_x=tile.cx();
                raid.mouse_y=tile.cy();
                verify(raid);
            }
        }
        CHECK(simant::oracle::snapshot(g,1)==before);
    }
    CHECK(chatter && hunger && attack && fight);
    s.issue({K::focus_black_queen});
    bool brood=false;
    for (const auto& e:s.plane_scene(2)) if (e.actor && e.actor->caste==simant::scene::Caste::brood) {
        const auto t=target(g,e.at.x.raw(),e.at.y.raw());
        CHECK(t.name=="Egg" || t.name=="Larva" || t.name=="Pupa");
        brood=true;
    }
    CHECK(brood);
}

void experiment(const Assets& assets,Type& type) {
    Session s(assets,mode_number("experimental"),12345);
    script(s,48);
    const auto& g=s.game();
    View v=sizes[0];
    auto key=[&](std::string_view name) {
        auto l=layout(type,s,v);
        apply_action(s,v,l,l.shortcut(name));
    };
    key("F1");
    key("1");
    CHECK(tools(g).experimental && tools(g).tool==0);
    for (const auto& entry:s.plane_scene(1)) {
        if (!entry.actor || !entry.actor->colony || entry.actor->tail) continue;
        const auto at=entry.at;
        auto inspect=target(g,at.x.raw(),at.y.raw());
        if (inspect.verbs.empty()) continue;
        v.location=simant::Anchor{simant::Anchor::Kind::cell,1,at.x,at.y};
        apply_action(s,v,layout(type,s,v),inspect.verbs.front().command);
        break;
    }
    CHECK(v.inspection && last_inspection(g));
    const auto before=simant::oracle::snapshot(g,0);
    for (auto size:sizes) {
        size.location=v.location;
        size.inspection=v.inspection;
        auto layout1=layout(type,s,size);
        bounds(layout1);
        CHECK(layout1.inspection.w && !intersects(layout1.inspection,layout1.overview));
        CHECK(draw(assets,s,layout1).flatten().pixels==draw(assets,s,layout(type,s,size)).flatten().pixels);
    }
    CHECK(before==simant::oracle::snapshot(g,0));
    for (int i=1;i<=6;++i) {
        key(std::to_string(i+1));
        CHECK(tools(g).tool.raw()==i);
        const int count=i==5 ? 5 : 2;
        for (int n=0;n<count;++n) {
            const auto l=layout(type,s,v);
            CHECK(l.variants.w);
            apply_action(s,v,l,l.click(l.variants.x+(2*n+1)*l.variants.w/(2*count),l.variants.cy()));
            CHECK(tools(g).subtypes[simant::i16::wrap(i)].raw()==n);
        }
        for (auto size:sizes) bounds(layout(type,s,size));
        const auto target_cell=target(g,32,28);
        CHECK(!target_cell.verbs.empty());
        const auto cmd=target_cell.verbs.at(0).command;
        CHECK(availability(g,cmd,simant::TargetView::after_scroll).allowed());
        s.issue(cmd);
    }
    key("F2");
    key("2");
    CHECK(tools(g).tool!=1);
    key("8");
    CHECK(!tools(g).experimental && progress(g).mode==simant::game_type::quick);
}

void title_and_results(const Assets& assets,Type& type) {
    auto compare=[&](const Session& session,const View& view) {
        const auto first=layout(type,session,view);
        CHECK(first.title);
        bounds(first);
        const auto image=draw(assets,session,first).flatten();
        CHECK(image.pixels==draw(assets,session,layout(type,session,view)).flatten().pixels);
        CHECK(std::ranges::all_of(image.pixels,[](auto p){return p.a==255;}));
    };
    Session menu(assets,-1,12345);
    CHECK(menu.choosing() && !menu.pass());
    for (auto v:sizes) {
        compare(menu,v);
        for (auto panel:{Panel::guide,Panel::settings,Panel::credits,Panel::load}) {
            apply_action(menu,v,layout(type,menu,v),panel);
            auto page=layout(type,menu,v);
            CHECK(page.dock.w && page.viewport.h>0);
            bounds(page);
            v.scroll=page.limit;
            bounds(layout(type,menu,v));
            apply_action(menu,v,page,Panel::closed);
        }
    }
    const char* keys[]={"T","Q","F","E"};
    for (int i=0;i<4;++i) {
        Session choice(assets,-1,12345),direct(assets,i,12345);
        View v=sizes[0];
        auto l=layout(type,choice,v);
        apply_action(choice,v,l,l.shortcut(keys[i]));
        CHECK(!choice.choosing());
        CHECK(simant::oracle::snapshot(choice.game(),0)==simant::oracle::snapshot(direct.game(),0));
    }
    View v=sizes[0];
    const auto flags=option_flags(menu.game());
    apply_action(menu,v,layout(type,menu,v),Command{K::option_toggle,5});
    CHECK(menu.choosing() && option_flags(menu.game())==flags);
    auto l=layout(type,menu,v);
    apply_action(menu,v,l,l.shortcut("Q"));
    CHECK(option_flags(menu.game())[5]!=flags[5]);
    for (bool win:{false,true}) {
        Session s(assets,mode_number("quick"),win ? 1u : 12345u);
        s.issue({K::speed,3});
        for (int pass=0;pass<12000 && s.pass();++pass) s.audio();
        CHECK(s.ended() && progress(s.game()).over && progress(s.game()).black_won==win);
        CHECK(pending_request(s.game())->kind==simant::RequestKind::result);
        const auto before=simant::oracle::snapshot(s.game(),0);
        for (auto size:sizes) compare(s,size);
        CHECK(before==simant::oracle::snapshot(s.game(),0));
        auto result=layout(type,s,v);
        apply_action(s,v,result,result.shortcut(win ? "Return" : "Escape"));
        if (!win) {
            CHECK(s.choosing() && !s.ended());
            auto start=layout(type,s,v);
            apply_action(s,v,start,start.shortcut("E"));
        }
        CHECK(!s.ended() && !s.choosing() && !progress(s.game()).over);
        CHECK(progress(s.game()).mode.raw()==mode_number(win ? "quick" : "experimental"));
        CHECK(s.pass());
    }
}

void saves(const Assets& assets,Type& type,const std::filesystem::path& directory) {
    namespace fs=std::filesystem;
    Session s(assets,mode_number("quick"),12345);
    script(s,60);
    auto& files=s.archive;
    files.directory=directory;
    if (!fs::create_directory(directory)) throw simant::Fault("Save test requires an empty directory");
    View view=sizes[0];
    auto l=layout(type,s,view);
    apply_action(s,view,l,l.shortcut("P"));
    CHECK(view.panel==Panel::pause && progress(s.game()).paused);
    const auto expected=simant::save(s.game());
    apply_file(s,view,{FileAction::name});
    view.name="Nest one";
    apply_file(s,view,{FileAction::save});
    CHECK(files.entries.size()==1 && files.entries.at(0).name==view.name);
    CHECK(files.entries.at(0).thumbnail && !files.entries.at(0).score.empty());
    CHECK(files.read(0)==expected);
    Session menu(assets,-1,12345);
    menu.archive.directory=directory;
    menu.archive.refresh();
    for (auto size:sizes) bounds(layout(type,menu,size));
    View start=sizes[0];
    auto title=layout(type,menu,start);
    apply_action(menu,start,title,title.shortcut("Return"));
    CHECK(!menu.choosing() && progress(menu.game()).mode==simant::game_type::quick);
    CHECK(progress(menu.game()).elapsed_steps==progress(s.game()).elapsed_steps);
    s.save_as("Nest two");
    CHECK(files.entries.size()==2);
    apply_file(s,view,{FileAction::replace,0});
    const auto before=simant::oracle::snapshot(s.game(),0);
    for (auto v:sizes) {
        v.pending=view.pending;
        v.panel=Panel::pause;
        auto a=layout(type,s,v);
        bounds(a);
        CHECK(a.viewport.h>0 && a.limit>=0);
        const auto first=draw(assets,s,a).flatten();
        CHECK(first.pixels==draw(assets,s,layout(type,s,v)).flatten().pixels);
        v.scroll=a.limit;
        auto end=layout(type,s,v);
        CHECK(end.body.back().box.bottom()<=end.viewport.bottom());
        bounds(end);
        for (auto mode:{FileAction::choose_mode,FileAction::name,FileAction::load,FileAction::start}) {
            v.pending={mode,0};
            bounds(layout(type,s,v));
        }
    }
    CHECK(simant::oracle::snapshot(s.game(),0)==before);
    apply_file(s,view,{FileAction::confirm});
    CHECK(view.feedback=="Save replaced" && files.entries.size()==2);
    fs::copy_file(files.entries[0].file,directory/"Legacy.ANT");
    std::ofstream(directory/"Broken.ant",std::ios::binary)<<"short";
    files.refresh();
    auto index=[&](const char* name) {
        const auto at=std::ranges::find(files.entries,name,&SaveEntry::name);
        return static_cast<int>(at-files.entries.begin());
    };
    CHECK(!files.entries.at(static_cast<std::size_t>(index("Legacy"))).thumbnail);
    const auto current=simant::oracle::snapshot(s.game(),1);
    apply_file(s,view,{FileAction::load,index("Broken")});
    apply_file(s,view,{FileAction::confirm});
    CHECK(!view.feedback.empty() && simant::oracle::snapshot(s.game(),1)==current);
    apply_file(s,view,{FileAction::start,mode_number("full")});
    apply_file(s,view,{FileAction::confirm});
    CHECK(progress(s.game()).mode==simant::game_type::full);
    apply_file(s,view,{FileAction::load,index("Legacy")});
    apply_file(s,view,{FileAction::confirm});
    CHECK(progress(s.game()).mode==simant::game_type::quick && view.feedback.empty());
    CHECK(view.panel==Panel::pause);
    apply_action(s,view,layout(type,s,view),Panel::closed);
    CHECK(!progress(s.game()).paused);
    for (const auto& file:fs::directory_iterator(directory)) fs::remove(file.path());
    fs::remove(directory);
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

int main(int,char** argv) try {
#if defined(_MSC_VER) && defined(_DEBUG)
    _CrtSetReportMode(_CRT_ASSERT,_CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT,_CRTDBG_FILE_STDERR);
#endif
    const auto dir=std::getenv("SIMANT_ASSETS");
    if (!dir) return 77;
    const play::Assets assets(dir);
    play::Type type;
    experiment(assets,type);
    title_and_results(assets,type);
    inspect(assets,type);
    input(assets,type);
    saves(assets,type,std::filesystem::absolute(argv[0]).parent_path()/"test-game-saves");
    panels(assets,type);
    overlays(assets,type);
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
