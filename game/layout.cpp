#include "play.hpp"

#include <algorithm>
#include <cmath>

namespace play {
using namespace simant;
namespace {
constexpr auto night=rgb(0x14110e), panel=rgb(0x1f1b16), raised=rgb(0x2b261f), bone=rgb(0xefe7d6),
    muted=rgb(0xc4baa8), dim=rgb(0x968d7e), amber=rgb(0xffc21a), red=rgb(0xf2553d),
    rule=rgb(0x4d4538), green=rgb(0x62c94f), blue=rgb(0x62b8ea);

int scale_for(View v) {
    const auto resolution=v.height>=2000 ? 200 : v.height>=1700 ? 150 : v.height>=1300 ? 125 : 100;
    const auto preferred=std::max(resolution,static_cast<int>(std::lround(100*v.display_scale)));
    for (int n : {200,150,125})
        if (n<=preferred && v.width*100>=1280*n && v.height*100>=720*n) return n;
    return 100;
}

std::string goal(const Game& g, const Progress& state) {
    if (state.mode==game_type::quick) return "Kill the red queen";
    if (state.mode==game_type::experimental) return "No goal, no score";
    if (state.mode==game_type::tutorial) {
        const auto lesson=tutorial(g);
        return lesson ? "Lesson "+std::to_string(lesson->number.raw())+" of 56" : "Learn to play";
    }
    return "House colonies  "+std::to_string(state.house_colonies.raw())+" / "+
           std::to_string(state.eviction_threshold.raw());
}

std::string caste(const scene::Actor& a) {
    using C=scene::Caste;
    if (a.species==scene::Species::spider) return "Spider";
    switch (a.caste) {
    case C::brood: return "Brood";
    case C::worker: return "Worker";
    case C::soldier: return "Soldier";
    case C::male: return "Male";
    case C::new_queen: return "New queen";
    case C::queen: return "Queen";
    case C::replete: return "Replete";
    case C::fight: return "Fighting";
    default: return "Ant";
    }
}

std::string load(scene::Load l) {
    using L=scene::Load;
    switch (l) {
    case L::egg: return "carrying an egg";
    case L::pebble: return "carrying a pebble";
    case L::dirt: return "carrying dirt";
    case L::food: return "carrying food";
    case L::none: return "carrying nothing";
    }
    throw Fault("Unknown carried item");
}

struct Builder {
    Type& type;
    const Session& session;
    const Game& g;
    View view;
    Layout& out;
    bool tight;
    int px(int n) const { return out.px(n); }

    Item& box(Box b, Pixel bg=clear, Pixel edge=clear, int r=0) {
        return out.items.emplace_back(Item{b,bg,edge,px(r)});
    }
    Item& label(Box b, std::string_view s, Pixel color=bone, int size=14,
                Face face=Face::medium, bool left=false) {
        Font f{px(size),face};
        while (f.pixels>px(12) && type.width(f,s)>b.w) --f.pixels;
        auto mask=type.raster(f,s);
        if (mask.width>b.w || mask.height>b.h)
            throw Fault("Play label exceeds slot: "+std::string(s)+" ("+std::to_string(mask.width)+"x"+
                std::to_string(mask.height)+" in "+std::to_string(b.w)+"x"+std::to_string(b.h)+")");
        if (left) b.w=mask.width;
        auto& i=box(b);
        i.label=std::move(mask);
        i.ink=color;
        return i;
    }
    void icon(Box b, Icon shape, Pixel color) {
        auto& i=box(b);
        i.icon=shape;
        i.ink=color;
    }
    void button(Box b, const std::string& s, Action action, std::string key={},
                bool on=false, bool enabled=true, Icon symbol=Icon::none, bool flat=false) {
        const auto color=!enabled ? dim : on ? night : bone;
        const bool hover=enabled && b.contains(view.mouse_x,view.mouse_y);
        auto& item=box(b,on ? bone : hover ? rgb(0x453c31) : flat ? clear : night,
                       flat || on ? clear : rule,4);
        if (enabled) {
            item.action=action;
            item.key=std::move(key);
        }
        if (symbol!=Icon::none) {
            const int gap=s.empty() ? b.w : px(24);
            icon({b.x+(s.empty() ? 0 : px(4)),b.y,gap,b.h},symbol,color);
            b.x+=gap;
            b.w-=gap;
        }
        if (!s.empty()) label(b,s,color,14,on ? Face::bold : Face::medium);
    }
    void top();
    void strip(const PlayerStatus&);
    void colony(int left);
    void pointer();
};

void Builder::top() {
    const auto state=progress(g);
    const auto v=logical_view(g);
    const int mid=out.top.cy();
    auto row=[&](int x,int w) { return Box{x,mid-px(14),px(w),px(28)}; };
    const int menu=tight ? 68 : 84;
    button(row(0,menu),"Menu",{}, {},false,false,Icon::menu,true);
    box({px(menu),0,1,out.top.h},rule);
    int left=px(menu+10);
    label({left,mid-px(17),px(169),px(18)},state.name.text,bone,15,Face::bold,true);
    label({left,mid+px(1),px(169),px(17)},goal(g,state),muted,14,Face::regular,true);
    left+=px(tight ? 160 : 184);
    int right=view.width-px(7);
    auto take=[&](int width) {
        right-=px(width);
        return row(right,width);
    };
    const bool audible=v.sound_effects || v.music;
    button(take(tight ? 76 : 102),audible ? "Sound on" : "Sound off",
           Local::sound,"M",false,true,tight ? Icon::none : Icon::sound,true);
    button(take(tight ? 52 : 80),"Guide",{}, {},false,false,tight ? Icon::none : Icon::guide,true);
    right-=px(6);
    const char* speeds[]={"Slow","Normal","Fast","Ultra"};
    for (int n=3; n>=0; --n)
        button(take((n==1 ? 64 : 48)+(tight ? 0 : 10)),speeds[n],Command{K::speed,i16::wrap(n)},
               {},!state.paused && state.speed.raw()==n);
    button(take(32),"",Command{K::pause},"P",state.paused,true,Icon::pause);
    if (!tight) label(take(66),"SPEED",muted,13,Face::bold);
    right-=px(tight ? 6 : 12);
    button(take(tight ? 46 : 62),"Yard",Command{K::yard_mode},"F4",out.yard,state.mode==game_type::full);
    const char* names[]={"Surface","Black nest","Red nest"};
    for (int i=3;i>0;--i) {
        const int width=i==1 ? 69 : i==2 ? 85 : 76;
        button(take(width+(tight ? 0 : 14)),names[i-1],Command{K::plane,i16::wrap(i)},
               "F"+std::to_string(i),!out.yard && v.plane.raw()==i);
    }
    right-=px(12);
    button(take(tight ? 68 : 93),"Records",{}, {},false,false,tight ? Icon::none : Icon::records,true);
    button(take(tight ? 80 : 109),"Messages",{}, {},false,false,tight ? Icon::none : Icon::messages,true);
    const auto warning=session.warning();
    const int width=right-left-px(6);
    if (!warning) {
        label({left,mid-px(13),width,px(26)},tight ? "All quiet" : "Nothing needs you right now",
              muted,16,Face::voice);
        return;
    }
    const auto& text=warning->content.text;
    const int w=std::min(width,type.width({px(16),Face::voice},text)+px(108));
    left+=(width-w)/2;
    box({left,mid-px(18),w,px(36)},raised,amber,16);
    const int space=w-px(88);
    auto message=[&](std::string_view part, int y) {
        label({left+px(8),y,space,px(17)},part,amber,15,Face::voice);
    };
    if (type.width({px(15),Face::voice},text)<=space) message(text,mid-px(8));
    else {
        std::size_t split=std::string::npos;
        int best=type.width({px(15),Face::voice},text);
        for (auto k=text.find(' ');k!=std::string::npos;k=text.find(' ',k+1)) {
            const int longer=std::max(type.width({px(15),Face::voice},text.substr(0,k)),
                                      type.width({px(15),Face::voice},text.substr(k+1)));
            if (longer<best) { best=longer; split=k; }
        }
        if (split==std::string::npos) message(text,mid-px(8));
        else {
            message(text.substr(0,split),mid-px(17));
            message(text.substr(split+1),mid);
        }
    }
    K focus=K::focus_player;
    const auto kind=warning->anchor.kind;
    if (kind==Anchor::Kind::black_colony) focus=K::focus_black_queen;
    if (kind==Anchor::Kind::spider) focus=K::focus_spider;
    if (kind==Anchor::Kind::yard || kind==Anchor::Kind::human) focus=K::yard_mode;
    button({left+w-px(74),mid-px(12),px(68),px(24)},"Show me",Command{focus});
}

void Builder::colony(int left) {
    const int right=view.width-px(10), y=out.strip.cy();
    const bool wide=right-left>=px(510);
    const int w=std::min(right-left,px(wide ? 592 : 316));
    int x=right-w;
    box({x,y-px(22),w,px(44)},raised,rule,6);
    x+=px(10);
    for (auto side : {Side::black,Side::red}) {
        const bool black=side==Side::black;
        const auto color=black ? bone : red;
        const int mid=wide ? y : y+px(9)*(black ? -1 : 1);
        box({x,mid-px(5),px(10),px(10)},black ? night : red,color,5);
        label({x+px(15),mid-px(9),px(76),px(18)},
              (black ? "Black  " : "Red  ")+std::to_string(colony_status(g,side).adults.raw()),
              color,wide ? 16 : 14,Face::bold,true);
        if (wide) x+=px(95);
    }
    if (!wide) x+=px(94);
    const int end=right-px(wide ? 92 : 67);
    const int section=wide ? (end-x)/2 : end-x;
    for (auto kind : {AllocationKind::behavior,AllocationKind::caste}) {
        const auto a=allocation(g,kind);
        const bool activity=kind==AllocationKind::behavior;
        const char* jobs[]={"Forage","Dig","Nest"};
        const char* castes[]={"Reproductive","Worker","Soldier"};
        int best=0;
        for (int i=1;i<3;++i) if (a.shares[i16::wrap(i)]>a.shares[i16::wrap(best)]) best=i;
        const int pc=(a.shares[i16::wrap(best)].raw()*100+32767)/65535;
        const auto desc=std::string(activity ? jobs[best] : castes[best])+" "+std::to_string(pc)+"%";
        int tx=x;
        if (wide) {
            auto& tri=box({x,y-px(13),px(30),px(26)});
            tri.icon=Icon::triangle;
            tri.ink=bone;
            tri.ax=(a.shares[0].raw()/2+a.shares[2].raw())*tri.box.w/65535;
            tri.ay=(65535-a.shares[0].raw())*tri.box.h/65535;
            tx+=px(39);
            const auto title=std::string(activity ? "Behavior" : "Caste")+(a.automatic ? " / auto" : "");
            label({tx,y-px(17),section-(tx-x),px(17)},title,muted,14,Face::regular,true);
        }
        label({tx,y+(wide ? 0 : activity ? -px(17) : 0),section-(tx-x),px(17)},desc,
              activity ? green : bone,14,Face::bold,true);
        if (wide) x+=section;
    }
    label({end,y-px(12),right-end,px(24)},"Colony",dim,15,Face::bold);
}

void Builder::strip(const PlayerStatus& p) {
    const int mid=out.strip.cy();
    int x=0;
    auto take=[&](int width,int height,int offset=0) {
        const Box b{x,mid-px(height)/2+px(offset),px(width),px(height)};
        x+=b.w;
        return b;
    };
    if (p.control==PlayerStatus::Control::experimental) {
        label(take(200,24),"Experimental",blue,16,Face::bold);
        colony(x);
        return;
    }
    const int card=tight ? 312 : 356;
    const auto accent=p.health<=20 ? red : amber;
    auto& home=box({0,out.strip.y,px(card),out.strip.h},p.hungry ? rgb(0x3a2c08) : rgb(0x26211a));
    home.action=Command{K::focus_player};
    home.key="Home";
    box({0,out.strip.y,px(card),px(3)},accent);
    x+=px(10);
    out.portrait=take(tight ? 40 : 46,tight ? 40 : 46);
    box(out.portrait,night,accent,24);
    x+=px(6);
    const auto health=take(tight ? 48 : 56,32,-7);
    label(health,std::to_string(p.health.raw()),accent,28,Face::bold);
    label({health.x,mid+px(8),health.w,px(17)},"health",muted);
    x+=px(8);
    const int span=px(card-12)-x;
    const auto title=caste(p.body);
    const int tw=type.width({px(15),Face::bold},title);
    label({x,mid-px(24),tw,px(18)},title,bone,15,Face::bold);
    auto carrying=load(p.body.load);
    const int available=span-tw-px(7);
    if (type.width({px(13),Face::regular},carrying)>available)
        carrying=p.body.load==scene::Load::none ? "empty-handed" : carrying.substr(9);
    label({x+tw+px(7),mid-px(24),available,px(18)},carrying,muted,14,Face::regular,true);
    Box bar{x,mid-px(4),span,px(10)};
    box(bar,night,rule,2);
    auto fill=bar.inset(1);
    fill.w=fill.w*std::clamp<int>(p.health.raw(),0,100)/100;
    if (fill.w) box(fill,accent,clear,1);
    const int threshold=x+span*p.warning.raw()/100;
    box({threshold-1,bar.y-px(3),px(2),bar.h+px(6)},bone);
    const auto note=p.hungry ? std::string("Eats what it picks up") : "Eats at "+std::to_string(p.warning.raw())+" or less";
    label({x,mid+px(9),span,px(17)},note,p.hungry ? amber : muted,14,Face::regular);
    x=px(card+(tight ? 8 : 14));
    const auto fol=take(tight ? 110 : 130,28);
    box(fol,p.followers ? amber : clear,rule,14);
    const auto fc=p.followers ? night : muted;
    icon({fol.x+px(4),fol.y,px(22),fol.h},Icon::brackets,fc);
    label({fol.x+px(24),fol.y,fol.w-px(27),fol.h},
          std::to_string(p.followers.raw())+(p.followers==1 ? " follower" : " followers"),fc,14,Face::bold);
    auto order=[&](int w,std::string title_,std::string key,Command cmd,bool on=false,bool enable=true) {
        const bool enabled=enable && availability(g,cmd).allowed();
        auto b=take(w+(tight ? 0 : 12),26,-8);
        const bool hover=enabled && b.contains(view.mouse_x,view.mouse_y);
        auto& item=box(b,on ? amber : !enabled ? clear : hover ? rgb(0x493f31) : raised,rule,4);
        if (enabled) { item.action=cmd; item.key=key; }
        label(b,title_,!enabled ? dim : on ? night : bone,14,Face::bold);
        const int kw=std::max(px(18),type.width({px(12)},key)+px(7));
        const Box cap{b.cx()-kw/2,b.bottom()+px(2),kw,px(16)};
        box(cap,night,rule,3);
        label(cap,key,enabled ? muted : dim,12);
        x+=px(tight ? 4 : 6);
    };
    label(take(tight ? 66 : 82,20,-8),"RECRUIT",muted,13,Face::bold);
    order(34,"+5","1",{K::recruit,5});
    order(39,"+10","2",{K::recruit,10});
    order(52,"All","Shift 2",{K::recruit,1000});
    label(take(tight ? 66 : 82,20,-8),"RELEASE",muted,13,Face::bold);
    order(44,"Half","3",{K::release,0},false,p.followers!=0);
    order(36,"All","4",{K::release,1},false,p.followers!=0);
    x+=px(5);
    box(take(1,28),rule);
    x+=px(8);
    order(tight ? 56 : 95,tight ? "Alarm" : "Alarm scent","A",{K::alarm_toggle},p.dropping_alarm,p.plane==1);
    order(78,"Exchange","X",{K::exchange_begin_or_cancel},simant::tools(g).exchanging);
    colony(x+px(6));
}

void Builder::pointer() {
    if (out.yard || !out.world.contains(view.mouse_x,view.mouse_y)) return;
    const int x=(view.mouse_x-out.left)/(16*out.zoom);
    const int y=(view.mouse_y-out.top_pixel)/(16*out.zoom);
    const auto t=target(g,x,y);
    out.pointed=out.cell(x,y);
    out.verbs=t.verbs;
    int w=std::max(px(162),type.width({px(15),Face::bold},t.name)+px(28));
    for (auto& v:t.verbs) w=std::max(w,type.width({px(14),Face::bold},v.label)+px(78));
    const int h=px(32)+px(29)*static_cast<int>(t.verbs.size());
    const int left=view.mouse_x+px(18)+w>view.width-px(8) ? view.mouse_x-w-px(8) : view.mouse_x+px(18);
    const int top=view.mouse_y+px(20)+h>out.world.bottom()-px(8) ? view.mouse_y-h-px(8) : view.mouse_y+px(20);
    const Box menu{left,top,w,h};
    out.menu=menu;
    box(menu,rgb(0x1f1b16,248),rule,8).shadow=px(9);
    box({left+1,top+1,w-2,px(31)},night,clear,7);
    label({left+px(12),top,w-px(22),px(32)},t.name,bone,15,Face::bold,true);
    int row=top+px(32);
    for (const auto& verb:t.verbs) {
        const bool first=row==top+px(32);
        auto& button=box({left+1,row,w-2,px(29)},first ? amber : clear,clear,4);
        button.action=verb.command;
        const auto color=first ? night : bone;
        if (first) icon({left+px(6),row,px(24),px(29)},Icon::mouse,color);
        const int offset=first ? px(34) : px(12);
        label({left+offset,row,w-offset-px(40),px(29)},verb.label,color,14,Face::bold,true);
        Box key{menu.right()-px(32),row+px(5),px(22),px(19)};
        box(key,clear,first ? night : rule,3);
        label(key,verb.key,color,13,Face::bold);
        row+=px(29);
    }
}
} // namespace

Box Layout::cell(int x,int y) const {
    const int size=16*zoom;
    return {left+x*size,top_pixel+y*size,size,size};
}

Action Layout::click(int x,int y) const {
    for (auto it=items.rbegin();it!=items.rend();++it)
        if (it->box.contains(x,y) && (std::holds_alternative<Command>(it->action) || std::get<Local>(it->action)!=Local::none)) return it->action;
    if (world.contains(x,y) && !verbs.empty() && !menu.contains(x,y)) return verbs.front().command;
    return {};
}

Action Layout::shortcut(std::string_view key) const {
    for (const auto& v:verbs) if (key==v.key) return v.command;
    for (const auto& i:items) if (!i.key.empty() && key==i.key) return i.action;
    return {};
}

Layout layout(Type& type,const Session& session,View view) {
    const auto& g=session.game();
    Layout l{};
    const auto p=player_status(g);
    const auto v=logical_view(g);
    l.screen={0,0,view.width,view.height};
    l.scale=scale_for(view);
    const bool tight=view.width<l.px(1680) || view.height<l.px(800);
    l.top={0,0,view.width,l.px(tight ? 40 : 44)};
    l.strip={0,view.height-l.px(tight ? 56 : 64),view.width,l.px(tight ? 56 : 64)};
    l.world={0,l.top.h,view.width,l.strip.y-l.top.h};
    l.yard=in_yard(g);
    const int width=v.plane==1 ? 128 : 64;
    const int min_zoom=std::max((view.width+width*16-1)/(width*16),(l.world.h+1023)/1024);
    l.zoom=std::max(min_zoom,view.zoom ? view.zoom : std::clamp((view.width+220)/440,2,6));
    auto offset=[&](int center,int count,int size) {
        const int unit=16*l.zoom;
        return std::clamp(size/2-center*unit-unit/2,size-count*unit,0);
    };
    const bool follow=v.autotrack && p.plane==v.plane && p.control!=PlayerStatus::Control::experimental;
    l.left=offset(follow ? p.x.raw() : v.origin[0].raw()+v.columns.raw()/2,width,view.width);
    l.top_pixel=l.world.y+offset(follow ? p.y.raw() : v.origin[1].raw()+v.rows.raw()/2,64,l.world.h);
    Builder b{type,session,g,view,l,tight};
    b.box(l.top,panel);
    b.box(l.strip,panel);
    b.top();
    b.strip(p);
    if (!l.yard) {
        const int x=l.px(14), y=l.world.bottom()-l.px(42);
        Box zoom{x,y,l.px(92),l.px(28)};
        b.box(zoom,panel,rule,5);
        b.button({x,y,l.px(28),zoom.h},"-",Local::zoom_out,{},false,l.zoom>min_zoom,Icon::none,true);
        b.label({x+l.px(28),y,l.px(36),zoom.h},std::to_string(l.zoom)+"x");
        b.button({zoom.right()-l.px(28),y,l.px(28),zoom.h},"+",Local::zoom_in,{},false,l.zoom<10,Icon::none,true);
        Box back;
        if (p.control!=PlayerStatus::Control::experimental) {
            const auto cell=l.cell(p.x.raw(),p.y.raw());
            if (p.plane==v.plane && l.world.contains(cell)) {
                b.icon(cell,Icon::brackets,amber);
                const int w=l.px(48), h=l.px(21);
                const int top=cell.y-h-l.px(4);
                Box tag{std::clamp(cell.cx()-w/2,1,view.width-w-1),top>=l.world.y ? top : cell.bottom()+l.px(4),w,h};
                b.box(tag,amber,night,5).shadow=l.px(4);
                b.label(tag,"YOU",night,14,Face::bold);
            } else {
                back={zoom.right()+l.px(8),y,l.px(168),zoom.h};
                b.button(back,"Back to my ant   Home",Command{K::focus_player});
            }
        }
        if (!zoom.contains(view.mouse_x,view.mouse_y) && !back.contains(view.mouse_x,view.mouse_y)) b.pointer();
    }
    return l;
}
} // namespace play
