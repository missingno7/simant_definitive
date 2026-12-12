#include "play.hpp"

#include <algorithm>
#include "simant/session_resources.hpp"

namespace play {
using namespace simant;

Assets::Assets(const std::filesystem::path& dir)
    : graphics(resources::read_database(dir,"HCEGANT")), shared(resources::read_database(dir,"SHARED")),
      first(resources::read_font(dir,1)), second(resources::read_font(dir,2)),
      third(resources::read_font(dir,3)), fourth(resources::read_font(dir,4)),
      bios(resources::read_bios_font(dir)), renderer(graphics,shared,first,second,third,fourth,bios) {}

int mode_number(std::string_view mode) {
    if (mode=="tutorial") return game_type::tutorial.raw();
    if (mode=="quick") return game_type::quick.raw();
    if (mode=="full") return game_type::full.raw();
    if (mode=="experimental") return game_type::experimental.raw();
    throw Fault("Unknown game type " + std::string(mode));
}

Session::Session(const Assets& assets, int mode, unsigned seed, const AudioData* sound)
    : storage(std::make_unique<Game>()) {
    resources::prepare_session(*storage,assets.shared,assets.graphics);
    connect_session(*storage,*this,sound);
    const auto request = pending_request(game());
    if (!request || request->kind!=RequestKind::choose_game) throw Fault("Missing game chooser");
    for (auto response : request->choices) {
        if (response.meaning!=Answer::new_game || response.command.value.raw()!=mode) continue;
        SessionSeeds seeds{u16::wrap(seed),u32::wrap(seed),{}};
        seeds.startup_ticks[0]=2;
        seeds.startup_ticks[1]=3;
        seeds.startup_ticks[2]=4;
        response.command.startup=seeds;
        submit(*storage,response.command);
        return;
    }
    throw Fault("Game mode unavailable");
}

u16 Session::notice(const Request& r) { return r.ticks; }
Command Session::relocate(const Game&, const Request&) {
    throw Fault("Mandatory relocation requires the Property panel");
}
void Session::posted(const Notification& n) {
    if (n.content.ref.topic==Topic::advice) advice=n;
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

void Session::issue(Command c) {
    auto& g=*storage;
    if (c.kind==K::plane || c.kind==K::focus_player || c.kind==K::focus_black_queen ||
        c.kind==K::focus_spider) {
        if (in_yard(g)) submit(g,{K::return_patch});
        const auto open=logical_view(g).open_views;
        if (open.empty() || open.front()!=Window::edit) submit(g,{K::open_view,0,0,Window::edit});
    }
    if (c.plane) {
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
    if (pending_request(game())) return false;
    begin_pass(*storage);
    if (pending_request(game())) return false;
    finish_pass(*storage);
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
    if (c.description && c.occupant)
        return (c.occupant->colony==Side::red ? "Red " : "Black ")+c.description->identity.text;
    if (c.creature) {
        if (c.creature->species==scene::Species::antlion) return "Antlion";
        if (c.creature->species==scene::Species::sowbug) return "Sowbug";
        if (c.creature->species==scene::Species::caterpillar) return "Caterpillar";
    }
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
    const auto p=player_status(g);
    const auto plane=logical_view(g).plane;
    const auto c=inspect_cell(g,plane,i16::wrap(x),i16::wrap(y));
    Target result{name(c),{}};
    auto add=[&](K kind, std::string label, std::string key) {
        Command cmd{kind,c.x,c.y};
        cmd.plane=plane;
        if (availability(g,cmd,TargetView::after_scroll).allowed())
            result.verbs.push_back({std::move(label),std::move(key),cmd});
    };
    add(K::exchange,"Exchange lives","X");
    add(K::attack,"Attack","F");
    add(K::request_food,"Ask for food","E");
    add(K::dig,"Dig","D");
    if (p.body.load==scene::Load::none && c.liftable)
        add(K::pick_up,c.ground.food && p.hungry ? "Eat" : "Pick up","E");
    add(K::spider_target,"Target","F");
    add(K::spider_walk,"Walk here","W");
    add(K::experiment_inspect,"Inspect","I");
    add(K::walk,c.passage ? (plane==1 ? "Enter the nest" : "Leave the nest") : "Walk here","W");
    if (p.body.load!=scene::Load::none) add(K::drop,"Drop","D");
    return result;
}
} // namespace play
