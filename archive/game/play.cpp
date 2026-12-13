#include "play.hpp"

#include <algorithm>
#include "simant/session_resources.hpp"

namespace play {
using namespace simant;

Assets::Assets(const std::filesystem::path& dir)
    : directory(dir), graphics(resources::read_database(dir,"HCEGANT")), shared(resources::read_database(dir,"SHARED")),
      first(resources::read_font(dir,1)), second(resources::read_font(dir,2)),
      third(resources::read_font(dir,3)), fourth(resources::read_font(dir,4)),
      bios(resources::read_bios_font(dir)), renderer(graphics,shared,first,second,third,fourth,bios) {
    // Match the prototype's overview palette using the caller's own terrain art.
    for (unsigned i=0;i<2;++i) {
        const auto& tiles=std::get<resources::Tiles>(graphics.at(9,static_cast<resources::SignedWord>(10-i)).value);
        for (const auto& tile:tiles.tiles) {
            unsigned r=0,g=0,b=0;
            for (auto color:tile.pixels) {
                const auto p=renderer.colour(color);
                r+=p.r;
                g+=p.g;
                b+=p.b;
            }
            if (tile.pixels.size()!=256) throw Fault("Overview requires 16x16 terrain tiles");
            soil[i].push_back({Byte(r/256),Byte(g/256),Byte(b/256)});
        }
    }
}

int mode_number(std::string_view mode) {
    if (mode=="tutorial") return game_type::tutorial.raw();
    if (mode=="quick") return game_type::quick.raw();
    if (mode=="full") return game_type::full.raw();
    if (mode=="experimental") return game_type::experimental.raw();
    throw Fault("Unknown game type " + std::string(mode));
}

Session::Session(const Assets& assets, int mode, unsigned seed)
    : storage(std::make_unique<Game>()), art(assets) {
    resources::prepare_session(*storage,assets.shared,assets.graphics,assets.directory);
    articles=information_cards(game());
    for (const auto& entry:articles)
        for (const auto& link:entry.second.links)
            if (link.definition) terms.emplace(link.command.value.raw(),link.definition->text);
    connect_session(*storage,*this);
    const auto request = pending_request(game());
    if (!request || request->kind!=RequestKind::choose_game) throw Fault("Missing game chooser");
    startup=SessionSeeds{u16::wrap(seed),u32::wrap(seed),{}};
    startup->startup_ticks[0]=2;
    startup->startup_ticks[1]=3;
    startup->startup_ticks[2]=4;
    if (mode>=0) replace_game(mode,false);
}

u16 Session::notice(const Request& r) {
    return animation(r,{});
}

u16 Session::animation(const Request& r,const Progress& advance) {
    using R=RequestKind;
    const auto now=simant::progress(game()).logical_ticks;
    if (r.kind==R::victory || r.kind==R::defeat) {
        conclusion=r;
        if (respond) return 0;
        return r.ticks;
    }
    const auto lesson=tutorial(game());
    if (r.kind==R::lesson && lesson && lesson->number!=1 && lesson->number!=56) {
        // On live input, leave time to read an automatic step. Action
        // instructions stay in the dock until the core advances the lesson.
        if (!respond) return r.ticks;
        if (lesson->goal==LessonGoal::advance) return std::min(r.ticks,u16{72});
        return 0;
    }
    if (r.kind==R::lesson || r.kind==R::death || r.kind==R::rebirth || r.kind==R::payoff) {
        if (!respond) return r.ticks;
        const auto answer=respond(r,advance);
        if (r.meaning(answer)!=Answer::proceed) throw Fault("Expected a picture dismissal");
        return std::min(answer.elapsed,r.ticks);
    }
    if (r.kind!=R::relocation_required) {
        const auto p=player_status(game());
        bulletin=r;
        posted_at=now;
        if (bulletin->content.text.empty()) {
            switch (r.kind) {
            case R::eating: bulletin->content.text="Your ant is eating."; break;
            case R::antlion: bulletin->content.text="Ant lion encounter"; break;
            case R::spider: bulletin->content.text="Spider encounter"; break;
            default: throw Fault("Missing picture notice text");
            }
        }
        if (r.kind!=R::eating || log.empty() || log.back().content.text!=bulletin->content.text ||
            now-log.back().tick>30) {
            const bool yard=r.kind==R::red_eliminated || r.kind==R::eviction || !p.plane;
            log.push_back({bulletin->content,{yard ? Anchor::Kind::yard : Anchor::Kind::cell,p.plane,p.x,p.y},now});
        }
    }
    if (!respond) return r.ticks;
    return 0;
}

const Request* Session::ambient() const {
    if (!bulletin || simant::progress(game()).logical_ticks-posted_at>=90) return nullptr;
    return &*bulletin;
}

Command Session::relocate(const Game&, const Request& r) {
    if (!respond) throw Fault("Relocation requires a black colony selection");
    const auto answer=respond(r,{});
    if (r.meaning(answer)!=Answer::patch) throw Fault("Expected a black colony selection");
    return answer;
}

Answer Session::ask_to_save(bool quitting) {
    if (!respond) throw Fault("Save decision requires a response");
    const auto request=confirm_changes(*storage,quitting);
    if (!request) return Answer::discard;
    const auto answer=respond(*request,{});
    const auto meaning=request->meaning(answer);
    issue(answer);
    return meaning;
}

void Session::posted(const Notification& n) {
    if (n.content.ref.topic==Topic::advice) advice=n;
    // A warning may be refreshed every simulation pass while it remains
    // true. Keep one row per uninterrupted run, with the most recent anchor.
    if (!log.empty() && log.back().content.ref==n.content.ref && n.content.ref.topic==Topic::advice &&
        (n.tick-log.back().tick)<120) log.back()=n;
    else log.push_back(n);
}

std::optional<Notification> Session::warning() const {
    if (advice) {
        auto n=notifications(game());
        for (const auto& channel : {n.local,n.overview})
            if (channel && channel->ref==advice->content.ref) return advice;
    }
    return {};
}

bool in_yard(const Game& g) {
    const auto views=logical_view(g).open_views;
    return !views.empty() && views.front()==Window::yard;
}

const scene::DrawList& Session::plane_scene(int plane) const {
    auto& entries=planes.at(static_cast<std::size_t>(plane-1));
    if (!entries) entries=scene::untinted_world(game(),i16::wrap(plane),{0,0,i16::wrap(plane==1 ? 128 : 64),64});
    return *entries;
}

void Session::issue(Command c) {
    planes={};
    auto& g=*storage;
    if (c.kind==K::end_game_continue) {
        submit(g,c);
        end_chooser=true;
        return;
    }
    if (c.kind==K::return_patch) {
        submit(g,c);
        submit(g,{K::open_view,0,0,Window::edit});
        return;
    }
    if (c.kind>=K::behavior_automatic && c.kind<=K::caste_display_toggle) {
        const auto window=c.kind<K::caste_automatic ? Window::behavior : Window::caste;
        const auto open=logical_view(g).open_views;
        const bool present=std::ranges::find(open,window)!=open.end();
        const auto previous=open.front();
        submit(g,{K::open_view,0,0,window});
        submit(g,c);
        if (present) submit(g,{K::window_focus_or_dismiss,0,0,previous});
        else submit(g,{K::window_close});
        return;
    }
    if (c.kind==K::plane || c.kind==K::focus_player || c.kind==K::focus_black_queen ||
        c.kind==K::focus_spider || c.kind==K::focus_red_queen) {
        if (in_yard(g)) submit(g,{K::return_patch});
        const auto open=logical_view(g).open_views;
        if (open.empty() || open.front()!=Window::edit) submit(g,{K::open_view,0,0,Window::edit});
    }
    if (c.plane && c.kind!=K::center_tile) {
        auto allowed=availability(g,c,TargetView::after_scroll);
        if (!allowed.allowed()) throw Fault(std::string(allowed.reason));
        const auto v=logical_view(g);
        const i16 dx=c.value-v.origin[0], dy=c.y-v.origin[1];
        if (dx<0 || dx>=v.columns) submit(g,{K::scroll,dx-v.columns/2});
        if (dy<0 || dy>=v.rows) submit(g,{K::scroll,0,dy-v.rows/2});
    }
    submit(g,c);
    if (c.kind==K::speed && progress(g).paused) submit(g,{K::pause});
}

bool Session::pass() {
    planes={};
    if (pending_request(game())) return false;
    const auto previous=history_revision(game());
    begin_pass(*storage);
    if (pending_request(game())) return false;
    finish_pass(*storage);
    if (history_revision(game())!=previous) {
        const auto count=history_series(game(),Series::black_population).count.raw();
        readings.push_back(progress(game()).logical_ticks);
        if (readings.size()>static_cast<std::size_t>(count)) readings.erase(readings.begin(),readings.end()-count);
    }
    return true;
}

std::vector<AudioRequest> Session::audio() { return take_audio_requests(*storage); }

namespace {
void forage(Session& s) {
    const auto& g=s.game();
    const auto p=player_status(g);
    if (p.plane!=1 || logical_view(g).plane!=1) return;
    std::optional<Command> nearest;
    int distance=128+64;
    for (i16 y=0;y<64;++y) for (i16 x=0;x<128;++x) {
        const int d=std::abs(x.raw()-p.x.raw())+std::abs(y.raw()-p.y.raw());
        if (d>=distance || !inspect_cell(g,1,x,y).ground.food) continue;
        Command cmd{K::pick_up,x,y};
        cmd.plane=p.plane;
        if (!availability(g,cmd,TargetView::after_scroll).allowed()) continue;
        nearest=cmd;
        distance=d;
    }
    if (nearest) s.issue(*nearest);
}
}

void script(Session& s, int passes) {
    const auto& g=s.game();
    const bool quick=progress(g).mode==game_type::quick;
    for (int i=0; i<passes; ++i) {
        if (i==0) s.issue({K::speed,3});
        // Let the colony grow first, then send the ant to forage on the
        // surface. This is a sequence of ordinary player orders.
        if (quick && i==std::max(1,passes-105)) {
            s.issue({K::plane,1});
            Command walk{K::walk,30,25};
            walk.plane=i16{1};
            s.issue(walk);
        } else if (i==1 && !quick && player_status(g).control==PlayerStatus::Control::ant) {
            const auto p=player_status(g);
            Command walk{K::walk,p.x+1,p.y};
            walk.plane=p.plane;
            if (availability(g,walk).allowed()) s.issue(walk);
        }
        if (i==(quick ? std::max(2,passes-85) : passes-2) && availability(g,{K::recruit,10}).allowed())
            s.issue({K::recruit,10});
        if (quick && i==passes-70) forage(s);
        if (quick && i==passes-16 && logical_view(g).plane==1) {
            Command home{K::walk,22,30};
            home.plane=i16{1};
            if (availability(g,home,TargetView::after_scroll).allowed()) s.issue(home);
        }
        if (i==passes-1) {
            if (availability(g,{K::focus_player}).allowed()) s.issue({K::focus_player});
            s.issue({K::speed,1});
        }
        if (!s.pass()) throw Fault("Screenshot script reached a pending decision on pass "+std::to_string(i));
        s.audio();
    }
}

namespace {
std::string name(const Cell& c) {
    if (c.occupant && c.occupant->player) return "Your ant";
    if (c.description && c.occupant) {
        const auto& actor=*c.occupant;
        if (actor.caste==scene::Caste::fight) return "Ants fighting";
        if (actor.caste==scene::Caste::brood) return actor.phase<=2 ? "Egg" : actor.phase<=5 ? "Larva" : "Pupa";
        auto identity=c.description->identity.text;
        if (!identity.empty() && identity.front()>='A' && identity.front()<='Z')
            identity.front()=static_cast<char>(identity.front()-'A'+'a');
        return (actor.colony==Side::red ? "Red " : "Black ")+identity;
    }
    if (c.creature) {
        if (c.creature->species==scene::Species::antlion) return "Antlion";
        if (c.creature->species==scene::Species::sowbug) return "Sowbug";
        if (c.creature->species==scene::Species::caterpillar) return "Caterpillar";
    }
    if (c.passage && c.plane!=1) return "Way out";
    if (c.passage) return c.passage->nest==Side::red ? "Red nest entrance" : "Black nest entrance";
    if (c.ground.food) return "Food";
    if (c.ground.pebble) return "Pebble";
    if (c.ground.dirt) return "Dirt";
    if (c.ground.water) return "Water";
    if (c.ground.wall) return "Wall";
    if (c.ground.grass) return "Grass";
    return c.plane==1 ? "Ground" : "Tunnel";
}
}

Target target(const Game& g, int x, int y) {
    using V=CellVerb;
    const auto plane=logical_view(g).plane;
    const auto c=inspect_cell(g,plane,i16::wrap(x),i16::wrap(y));
    Target result{name(c),{}};
    const auto actions=cell_actions(g,plane,c.x,c.y,TargetView::after_scroll);
    auto add=[&](V verb,const char* label,const char* key) {
        for (const auto& a:actions) if (a.verb==verb) result.verbs.push_back({label,key,a.command});
    };
    add(V::exchange,"Exchange lives","X");
    add(V::attack,"Attack","F");
    add(V::request_food,"Ask for food","E");
    add(V::dig,"Dig","D");
    add(V::eat,"Eat","E");
    add(V::pick_up,"Pick up","Space");
    add(V::enter_nest,"Enter the nest","W");
    add(V::spider_target,"Target","F");
    add(V::spider_walk,"Walk here","W");
    add(V::walk,c.passage && plane!=1 ? "Leave the nest" : "Walk here","W");
    add(V::drop,"Drop","Space");
    add(V::inspect,"Inspect","I");
    const auto editor=tools(g);
    if (result.verbs.empty() && editor.experimental) {
        const K kinds[]={K::experiment_inspect,K::experiment_wall,K::experiment_dig,K::experiment_add_ant,
                         K::experiment_add_food,K::experiment_scent,K::experiment_kill};
        const char* names[]={"Inspect","Draw wall","Dig or fill","Add ant","Add food","Lay scent","Kill"};
        const int tool=editor.tool.raw();
        if (tool>=0 && tool<7) {
            Command cmd{kinds[tool],c.x,c.y,Window::other,plane};
            if (availability(g,cmd,TargetView::after_scroll).allowed()) result.verbs.push_back({names[tool],"Space",cmd});
        }
    }
    return result;
}
} // namespace play
