#include "builder.hpp"

#include <algorithm>

namespace play {
using namespace simant;
namespace {
std::string name(const PatchStatus& p) {
    return std::string(1,static_cast<char>('A'+p.x.raw()))+std::to_string(p.y.raw()+1);
}
std::string strength(const PatchStatus& p) {
    return "Black  "+std::to_string(p.black.raw())+"      Red  "+std::to_string(p.red.raw());
}
}

// Inverse of the patch projection documented in scene.hpp. Include the
// narrow gaps between trapezoids in the nearest cell's hit area.
std::optional<Point> Layout::patch(int x,int y) const {
    if (!yard_art.contains(x,y)) return {};
    const int row=(y-yard_art.y)/yard_scale-66;
    if (row<0 || row>=160) return {};
    const int col=(x-yard_art.x)/yard_scale+row-168;
    if (col<0 || col>=12*28) return {};
    Point at;
    at[0]=i16::wrap(col/28);
    at[1]=i16::wrap(row/10);
    return at;
}

void Builder::property() {
    const auto mode=logical_view(g).yard_mode;
    const int w=out.right_edge(), center=w/2;
    const int scale=std::max(1,std::min((w-px(16))/513,(out.world.h-px(126))/226));
    out.yard_scale=scale;
    const Box art{center-513*scale/2,out.world.cy()-113*scale,513*scale,226*scale};
    out.yard_art=art;
    box(art.inset(-px(2)),clear,rule,2);
    const int span=std::min(px(138),(w-px(20))/4);
    const char* names[]={"Yard","House","Strategic map","Colony map"};
    for (int i=0;i<4;++i)
        button({center+(i-2)*span,art.y-px(50),span,px(34)},names[i],
               Command{K::yard_mode,i16::wrap(i),0,Window::yard},{},i==mode.raw());
    const auto patches=overview(g);
    const auto pointed=out.patch(view.mouse_x,view.mouse_y);
    std::string caption="Select a patch to see its colonies";
    for (const auto& column:patches) for (const auto& p:column) {
        const bool hover=pointed && (*pointed)[0]==p.x && (*pointed)[1]==p.y;
        if (!p.current && !p.selected && !hover) continue;
        const int x=art.x+(169+28*p.x.raw()-10*p.y.raw())*scale;
        const int y=art.y+(67+10*p.y.raw())*scale;
        const auto color=hover ? bone : p.current ? blue : amber;
        for (int j=0;j<7*scale;++j) {
            const bool edge=j<scale || j>=6*scale;
            box({x-j,y+j,edge ? 24*scale : scale,1},color);
            if (!edge) box({x-j+23*scale,y+j,scale,1},color);
        }
        if (hover || (!pointed && p.selected))
            caption="Patch "+name(p)+(p.house ? "    House      " : "    Yard      ")+strength(p)+(p.current ? "      You" : "");
    }
    label({0,art.bottom()+px(10),w,px(26)},caption,bone,16,Face::bold);
    const auto notice=notifications(g);
    const auto* event=session.ambient();
    const auto note=event ? event->content.text : notice.overview ? notice.overview->text : std::string{};
    label({0,art.bottom()+px(36),w,px(22)},note.empty() ? "Blue marks your colony. Gold marks the selected patch." :
          fit(type,{px(14)},note,w-px(12)),event ? amber : muted).action=event ? Action{Panel::messages} : Action{};
}

int Builder::property_page(Box page) {
    const auto patches=overview(g);
    const auto status=progress(g);
    const int x=page.x,w=page.w;
    int y=page.y;
    auto heading=[&](const std::string& text) {
        label({x,y,w,px(26)},text,bone,17,Face::bold,true);
        y+=px(32);
    };
    auto note=[&](std::string_view text) {
        y=paragraph({x,y,w,0},text,14)+px(12);
    };
    std::vector<PatchStatus> colonies;
    for (const auto& column:patches) for (const auto& p:column) {
        if (p.black || p.current) colonies.push_back(p);
        if (!p.selected) continue;
        heading("Patch "+name(p)+(p.house ? "    House" : "    Yard")+(p.current ? "    You" : ""));
        label({x,y,w,px(22)},strength(p),muted,15,Face::medium,true);
        y+=px(30);
        const Command transfer{K::yard_transfer_patch,p.x,p.y};
        const auto move=availability(g,transfer);
        button({x,y,w,px(31)},p.current ? "Current patch" : "Move to this patch",transfer,{},false,move.allowed());
        y+=px(37);
        if (!move.allowed() && !p.current) note(move.reason);
        heading("New queens");
        const auto queen=colony_status(g,Side::black);
        const bool automatic=tools(g).automatic_queen_release;
        const int half=w/2;
        for (int i=0;i<2;++i)
            button({x+i*half,y,half,px(30)},i ? "Automatic" : "By hand",Command{K::yard_queen_placement_mode,i16::wrap(i)},{},automatic==(i==1));
        y+=px(38);
        const Command place{K::yard_place_queen,p.x,p.y};
        const auto allowed=availability(g,place);
        button({x,y,half-px(3),px(31)},"Place queen at "+name(p),place,{},allowed.allowed(),allowed.allowed());
        const Command flight{K::yard_mating_flight};
        const auto ready=availability(g,flight);
        button({x+half+px(3),y,half-px(3),px(31)},"Mating flight",flight,{},false,ready.allowed());
        y+=px(38);
        note(std::to_string(queen.stored_queens.raw())+" waiting. "+
             (allowed.allowed() ? "Placing a queen switches to manual placement." : std::string(allowed.reason)+"."));
        if (!ready.allowed()) note(ready.reason);
        else if (queen.flight_remaining) note("Mating flight in progress");
    }
    heading("Full Game goal");
    note("Eliminate all red colonies and drive the people out of the house.");
    label({x,y,w,px(24)},"Red colonies   "+std::to_string(status.red_colonies.raw())+
          "          Eviction   "+std::to_string(status.house_colonies.raw())+" of "+std::to_string(status.eviction_threshold.raw()),amber,15,Face::bold,true);
    y+=px(28);
    note(status.evicted ? "The people have moved out." :
         "Eviction counts occupied patches in a separate area, excluding your active patch.");
    heading("Black colony strength");
    std::ranges::stable_sort(colonies,[](const auto& a,const auto& b){return a.black>b.black;});
    for (const auto& p:colonies) {
        const Box row{x,y,w,px(31)};
        box(row,p.selected ? raised : night,p.selected ? amber : rule,4).action=Command{K::yard_select_patch,p.x,p.y};
        label({x+px(9),y,px(48),row.h},name(p),bone,14,Face::bold,true);
        label({x+px(64),y,px(58),row.h},p.current ? "You" : p.house ? "House" : "Yard",p.current ? blue : muted);
        const int length=(w-px(216))*p.black.raw()/std::max(1,int(colonies.front().black.raw()));
        if (length) box({x+px(130),row.cy()-px(3),length,px(6)},bone,clear,3);
        label({row.right()-px(72),y,px(42),row.h},std::to_string(p.black.raw()),bone,14,Face::bold);
        icon({row.right()-px(26),y,px(20),row.h},Icon::right,muted);
        y+=px(36);
    }
    return y;
}
} // namespace play
