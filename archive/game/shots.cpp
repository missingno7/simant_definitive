#include "play.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>

namespace {
using namespace play;
using namespace simant;

// Exercise the exact layouts used for review, including the synchronous
// prompts. Inline links own their text. Framed controls also own the runs
// drawn over them, including key hints and disabled labels.
void check_layout(const Layout& l) {
    auto describe=[](Box b) {
        return std::to_string(b.x)+","+std::to_string(b.y)+" "+std::to_string(b.w)+"x"+std::to_string(b.h);
    };
    auto overlap=[](Box a,Box b) {
        return a.x<b.right() && b.x<a.right() && a.y<b.bottom() && b.y<a.bottom();
    };
    auto check=[&](const std::vector<Item>& items) {
        std::vector<Box> controls;
        for (const auto& item:items) {
            const auto* local=std::get_if<Local>(&item.action);
            const bool active=!local || *local!=Local::none;
            if (!active && !item.padding) continue;
            const auto b=item.box;
            if (!item.keycap) {
                for (auto sibling:controls) if (overlap(b,sibling))
                    throw Fault("Overlapping controls "+describe(b)+" and "+describe(sibling));
                controls.push_back(b);
            }
            if (item.label.width) continue;
            const int pad=item.padding ? item.padding : l.px(4);
            const Box inner{b.x+pad,b.y+l.px(2),b.w-2*pad,b.h-2*l.px(2)};
            for (const auto& run:items) if (run.label.width) {
                const auto& mask=run.label;
                const Box ink{run.box.cx()-mask.width/2,mask.top(run.box.cy()),mask.width,mask.height};
                if (overlap(ink,b) && !inner.contains(ink))
                    throw Fault("Text "+describe(ink)+" violates padding in "+describe(b));
            }
        }
    };
    for (const auto& item:l.body)
        if (item.box.x<l.viewport.x || item.box.right()>l.viewport.right())
            throw Fault("Panel item outside viewport "+describe(item.box));
    check(l.items);
    check(l.body);
}

struct Review {
    Type& type;
    const Assets& assets;
    Session& session;
    std::filesystem::path directory;
    std::string filter;

    void capture(const std::string& name,play::View state,std::optional<scene::Position> point={}) {
        if (!filter.empty() && filter!="--layout" && filter!=name) return;
        const auto& g=session.game();
        if (session.choosing()) std::cout<<name<<" at game selection"<<std::endl;
        else std::cout << name << " after " << progress(g).elapsed_steps.raw()
                  << " steps, plane " << logical_view(g).plane.raw()
                  << ", " << player_status(g).followers.raw()<<" followers, health "
                  <<player_status(g).health.raw()<<std::endl;
        for (auto size:{play::View{1280,720},play::View{1920,1080},play::View{2560,1440},play::View{3440,1440},play::View{3840,2160}}) {
            auto v=state;
            v.width=size.width;
            v.height=size.height;
            if (point) {
                const auto cell=layout(type,session,v).cell(point->x.raw(),point->y.raw());
                v.mouse_x=cell.cx();
                v.mouse_y=cell.cy();
            } else if (name=="focus" || name=="hover") {
                const auto bar=layout(type,session,v);
                apply_action(session,v,bar,bar.shortcut("F6"));
                if (name=="hover") {
                    const auto icon=layout(type,session,v).focus;
                    v.focus_key.clear();
                    v.mouse_x=icon.cx();
                    v.mouse_y=icon.cy();
                }
            } else if (v.panel==Panel::closed && v.chooser==Local::none) {
                v.mouse_x=v.width*3/5;
                v.mouse_y=v.height*2/5;
            }
            const auto l=layout(type,session,v);
            try { check_layout(l); }
            catch (const Fault& e) { throw Fault(name+" "+std::to_string(v.width)+": "+e.what()); }
            if (filter=="--layout") continue;
            auto frame=draw(assets,session,l).flatten();
            const auto path=directory/(name+"-"+std::to_string(v.width)+"x"+std::to_string(v.height)+".rgba");
            std::ofstream out(path,std::ios::binary);
            out.write(reinterpret_cast<const char*>(frame.pixels.data()),
                      static_cast<std::streamsize>(frame.pixels.size()*sizeof(Pixel)));
            out.close();
            if (!out) throw Fault("Cannot write "+path.string());
        }
    }

    void relocation() {
        // Inputs from the full-relocation scenario. The core offers the
        // destination at death. No recorded outcomes enter this driver.
        session.respond=[&](const Request& r,const auto&) {
            play::View modal{1280,720};
            modal.prompt=&r;
            if (r.kind==RequestKind::death) capture("death",modal);
            if (r.kind==RequestKind::relocate) capture("relocation",modal);
            if (r.kind==RequestKind::save_changes) {
                capture("decision",modal);
                return r.choice(Answer::cancel).command;
            }
            auto reply=r.choices.front().command;
            reply.elapsed=r.ticks;
            return reply;
        };
        session.issue({K::speed,3});
        session.pass();
        session.issue({.kind=K::cheat,.cheat=Cheat::black_queen_stock});
        session.issue({K::yard_mode,2});
        session.issue({K::yard_queen_placement_mode,0});
        session.issue({K::yard_select_patch,8,6});
        capture("queen",play::View{1280,720});
        session.issue({K::yard_place_queen,8,6});
        session.issue({K::return_patch});
        for (int pass=1;pass<70;++pass) {
            if (pass==1 || pass==18 || pass==36) {
                session.issue({K::focus_player});
                Command walk{K::walk,i16::wrap(pass==1 ? 39 : pass==18 ? 48 : 56),i16::wrap(pass==36 ? 29 : 32)};
                walk.plane=i16{1};
                session.issue(walk);
            }
            if (!session.pass()) throw Fault("Unexpected decision on the way to relocation");
        }
        session.ask_to_save(true);
        session.respond={};
    }

    void pages() {
        play::View v{1280,720};
        auto open=[&](std::string_view key) {
            const auto l=layout(type,session,v);
            apply_action(session,v,l,l.shortcut(key));
        };
        open("Tab");
        capture("colony",v);
        open("R");
        capture("history",v);
        open("L");
        for (std::size_t i=session.messages().size();i-->0;) {
            if (session.messages()[i].content.ref.topic!=Topic::advice) continue;
            apply_action(session,v,layout(type,session,v),Select{Select::message,static_cast<int>(i)});
            break;
        }
        capture("log",v);
        open("G");
        for (const auto& link:session.cards().at(139).links) if (link.definition) {
            apply_action(session,v,layout(type,session,v),Select{Select::definition,link.command.value.raw()});
            break;
        }
        capture("guide",v);
        apply_action(session,v,layout(type,session,v),Local::help);
        capture("help",v);
        apply_action(session,v,layout(type,session,v),Local::help);
        if (filter.empty() || filter=="--layout" || filter=="saves" || filter=="menu") {
            session.archive.directory=directory/"saves";
            open("P");
            session.save_as("First expedition");
            session.archive.refresh();
            apply_file(session,v,{FileAction::replace,0});
            capture("saves",v);
            Session title(assets,-1,12345);
            title.archive.directory=session.archive.directory;
            title.archive.refresh();
            Review{type,assets,title,directory,filter}.capture("menu",play::View{1280,720});
        }
    }

    void founding() {
        // Opening orders from full-founding-flight. Raise reproductives,
        // launch successive flights and place only queens that return.
        const auto& g=session.game();
        session.issue({K::speed,3});
        for (int step=0;step<2400;++step) {
            if (step==1) session.issue({K::pick_up,31,33,Window::other,i16{1}});
            if (step==6) session.issue({K::plane,2});
            if (step==7) session.issue({K::dig,33,11,Window::other,i16{2}});
            if (step==30) session.issue({K::dig,29,12,Window::other,i16{2}});
            if (step==55) session.issue({K::queen_become_worker});
            if (step==86) {
                Command produce{K::caste_weights};
                produce.weights[0]=65535;
                session.issue(produce);
            }
            if (step==360) session.issue({K::yard_mode,2});
            if (step>=730 && (step-730)%210==0 && availability(g,{K::yard_mating_flight}).allowed())
                session.issue({K::yard_mating_flight});
            if (step>=730 && colony_status(g,Side::black).stored_queens) {
                for (auto target:{Command{K::yard_place_queen,8,5},Command{K::yard_place_queen,9,10},
                                  Command{K::yard_place_queen,10,7}}) {
                    const auto p=overview(g)[target.value][target.y];
                    if (p.black || p.red || !availability(g,target).allowed()) continue;
                    session.issue(target);
                    session.issue({K::yard_select_patch,p.x,p.y});
                    break;
                }
            }
            if (progress(g).black_colonies>=4) {
                capture("full",play::View{1280,720});
                return;
            }
            if (!session.pass()) throw Fault("Decision during colony founding");
            session.audio();
        }
        throw Fault("Mating flights did not establish four colonies");
    }

    void forage() {
        // Continue the scripted return trip until the load and trail
        // are both visible. A new camera never supplies a game input.
        session.issue({K::speed,3});
        for (int pass=0;pass<40;++pass) {
            if (!session.pass()) throw Fault("Decision while carrying food");
            session.audio();
            const auto& g=session.game();
            const auto p=player_status(g);
            if (pass<3 || p.plane!=1 || p.body.load!=scene::Load::food ||
                inspect_cell(g,1,p.x,p.y).black_trail<30) continue;
            play::View v{1280,720};
            v.scent=2;
            v.zoom=6;
            v.location=Anchor{Anchor::Kind::player,1,p.x,p.y};
            capture("forage",v,scene::Position{p.x,p.y});
            return;
        }
        throw Fault("Did not find the returning player carrying food on a black trail");
    }

    void expedition() {
        play::View v{1280,720};
        const auto& g=session.game();
        auto act=[&](const Action& action) { apply_action(session,v,layout(type,session,v),action); };
        act(Local::fold_previews);
        act(Local::fold_map);
        capture("folded",v);
        act(Local::fold_previews);
        act(Local::fold_map);
        act(Local::cycle_scent);
        capture("scent",v);
        act(Select{Select::scent,0});
        session.issue({K::speed,3});
        if (!logical_view(g).silly) session.issue({K::option_toggle,5});
        session.issue({K::recruit,1000});
        Command walk{K::walk,110,31};
        walk.plane=i16{1};
        session.issue(walk);
        bool danger=false, raid=false, busy=false, quick=false;
        for (int pass=0;pass<140 && !(danger && raid && busy && quick);++pass) {
            if (!session.pass()) throw Fault("Decision during expedition");
            session.audio();
            const auto player=player_status(g);
            v.location=Anchor{Anchor::Kind::player,player.plane,player.x,player.y};
            if (!danger && player.health<player.warning) {
                act(Select{Select::scent,1});
                capture("danger",v);
                act(Select{Select::scent,0});
                danger=true;
            }
            if (pass<12) continue;
            const auto actors=scene::untinted_world(g,1,{0,0,128,64});
            const auto fights=std::ranges::count_if(actors,[](const auto& e) {
                return e.actor && e.actor->caste==scene::Caste::fight;
            });
            for (const auto& e:actors) if (e.actor) {
                if (!quick && fights>=2 && e.actor->caste==scene::Caste::fight) {
                    auto close=v;
                    close.zoom=6;
                    close.location=Anchor{Anchor::Kind::cell,1,e.at.x,e.at.y};
                    capture("quick",close,e.at);
                    quick=true;
                }
                if (!raid && e.actor->colony==Side::red && e.actor->caste==scene::Caste::soldier &&
                    std::abs(e.at.x.raw()-player.x.raw())<=10 && std::abs(e.at.y.raw()-player.y.raw())<=6) {
                    auto attack=v;
                    attack.location=Anchor{Anchor::Kind::cell,1,i16::wrap((player.x.raw()+e.at.x.raw())/2),
                                           i16::wrap((player.y.raw()+e.at.y.raw())/2)};
                    capture("raid",attack,e.at);
                    raid=true;
                }
                if (!busy && e.actor->caste==scene::Caste::fight) {
                    if (logical_view(g).plane!=1) session.issue({K::plane,1});
                    auto battle=v;
                    battle.location=Anchor{Anchor::Kind::cell,1,e.at.x,e.at.y};
                    capture("busy",battle,e.at);
                    busy=true;
                }
            }
        }
        if (!danger || !raid || !busy || !quick)
            throw Fault("Expedition did not observe hunger, a red soldier and a fight");
        session.issue({K::focus_black_queen});
        const auto nest=scene::untinted_world(g,2,{0,0,64,64});
        for (const auto& e:nest) if (e.actor && e.actor->caste==scene::Caste::brood) {
            v.location=Anchor{Anchor::Kind::cell,2,e.at.x,e.at.y};
            capture("home",v,e.at);
            return;
        }
        throw Fault("No black brood to inspect");
    }
};
}

int main(int argc,char** argv) try {
    using namespace play;
    if (argc<6 || argc>7) throw simant::Fault("game_shots ASSETS OUTPUT MODE SEED PASSES [VIEW]");
    Assets assets(argv[1]);
    Type type;
    const auto seed=static_cast<unsigned>(std::stoul(argv[4]));
    const int passes=std::stoi(argv[5]);
    Session session(assets,mode_number(argv[3]),seed);
    script(session,passes);
    Review review{type,assets,session,argv[2],argc==7 ? argv[6] : ""};
    const bool expedition=std::string_view(argv[3])=="quick" && seed==12345 && passes==1580;
    if (std::string_view(argv[3])=="full" && seed==12345 && passes==48) {
        Session colony(assets,mode_number("full"),seed);
        Review{type,assets,colony,review.directory,review.filter}.founding();
    } else if (!expedition) review.capture(argv[3],play::View{1280,720});
    if (std::string_view(argv[3])=="full") {
        play::View v{1280,720};
        session.issue({K::yard_mode});
        const auto yard=simant::overview(session.game());
        for (const auto& col:yard) for (const auto& p:col) if (p.current)
            session.issue({K::yard_select_patch,p.x,p.y});
        const char* names[]={"yard","house","strategic","colonies"};
        for (int i=0;i<4;++i) {
            session.issue({K::yard_mode,simant::i16::wrap(i),0,simant::Window::yard});
            review.capture(names[i],v);
        }
    }
    if (std::string_view(argv[3])=="full" && seed==12345) {
        Session second(assets,mode_number("full"),seed);
        Review{type,assets,second,review.directory,review.filter}.relocation();
    }
    if (std::string_view(argv[3])=="tutorial") {
        play::View v{1280,720};
        v.panel=Panel::lessons;
        v.lesson=2;
        review.capture("lessons",v);
    }
    if (std::string_view(argv[3])=="experimental") {
        play::View v{1280,720};
        session.issue({K::plane,1});
        session.issue({K::experiment_select_tool,0});
        for (const auto& entry:session.plane_scene(1)) {
            if (!entry.actor || !entry.actor->colony || entry.actor->tail) continue;
            const auto position=entry.at;
            auto cell=target(session.game(),position.x.raw(),position.y.raw());
            if (cell.verbs.empty() || cell.verbs.front().command.kind!=K::experiment_inspect) continue;
            v.location=simant::Anchor{simant::Anchor::Kind::cell,1,position.x,position.y};
            apply_action(session,v,layout(type,session,v),cell.verbs.front().command);
            if (!v.inspection) throw simant::Fault("No inspection at the selected ant");
            review.capture("experiment",v,position);
            return 0;
        }
        throw simant::Fault("No surface ant to inspect");
    }
    if (std::string_view(argv[3])=="quick") {
        if (expedition) {
            Session carrier(assets,mode_number("quick"),seed);
            script(carrier,passes);
            Review{type,assets,carrier,review.directory,review.filter}.forage();
            Session trip(assets,mode_number("quick"),seed);
            script(trip,passes);
            Review{type,assets,trip,review.directory,review.filter}.expedition();
        }
        if (review.filter=="--layout" || review.filter=="focus" || review.filter=="hover") {
            review.capture("focus",play::View{1280,720});
            review.capture("hover",play::View{1280,720});
        }
        review.pages();
        for (bool win:{false,true}) {
            const std::string name=win ? "victory" : "defeat";
            if (!review.filter.empty() && review.filter!="--layout" && review.filter!=name) continue;
            Session final_game(assets,mode_number("quick"),win ? 1u : 12345u);
            final_game.issue({K::speed,3});
            for (int pass=0;pass<12000 && final_game.pass();++pass) final_game.audio();
            if (!final_game.ended() || simant::progress(final_game.game()).black_won!=win)
                throw simant::Fault("Did not reach "+name);
            Review{type,assets,final_game,review.directory,review.filter}.capture(name,play::View{1280,720});
        }
    }
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
