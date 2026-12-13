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
    const int row=(y-yard_art.y)*226/yard_art.h-66;
    if (row<0 || row>=160) return {};
    const int col=(x-yard_art.x)*513/yard_art.w+row-168;
    if (col<0 || col>=12*28) return {};
    Point at;
    at[0]=i16::wrap(col/28);
    at[1]=i16::wrap(row/10);
    return at;
}

void Builder::property() {
    const auto mode=logical_view(g).yard_mode;
    const int w=out.right_edge(), center=w/2;
    const int top=out.world.y+px(12);
    const int width=std::min(w-px(32),(out.world.h-px(132))*513/226);
    const Box art{center-width/2,top+px(46),width,(width*226+256)/513};
    out.yard_art=art;
    box(art.inset(-px(2)),clear,rule,2);
    const int span=std::min(px(138),(w-px(20))/4);
    const char* names[]={"Yard","House","Strategic map","Colony map"};
    for (int i=0;i<4;++i)
        button({center+(i-2)*span,top,span,px(34)},names[i],
               Command{K::yard_mode,i16::wrap(i),0,Window::yard},{},i==mode.raw());
    const auto patches=overview(g);
    const auto pointed=out.patch(view.mouse_x,view.mouse_y);
    out.yard_hover=pointed;
    const int y=art.bottom()+px(10);
    const int count=mode>=2 ? 4 : 2;
    const int step=std::min(px(148),(w-px(20))/count);
    int left=center-step*count/2;
    auto legend=[&](Pixel fill,Pixel edge,const char* text) {
        box({left,y+px(6),px(16),px(12)},fill,edge,4);
        label({left+px(22),y,step-px(24),px(24)},text,bone,14,Face::medium,true);
        left+=step;
    };
    legend(blue,blue,"Your patch");
    legend(amber,amber,"Selected");
    if (mode>=2) {
        legend(rgb(0x080808),bone,mode==2 ? "Black colony" : "Black strength");
        legend(red,bone,mode==2 ? "Red colony" : "Red strength");
    }
    const auto notice=notifications(g);
    const auto* event=session.ambient();
    std::string note=event ? event->content.text : notice.overview ? notice.overview->text : std::string{};
    const auto warning=session.warning();
    if (!event && warning && warning->content.text==note) note.clear();
    if (!event && pointed) {
        const auto& p=patches[(*pointed)[0]][(*pointed)[1]];
        note="Under pointer    "+name(p)+(p.house ? "    House      " : "    Yard      ")+strength(p);
    }
    if (note.empty()) note="Select a patch to inspect its colonies";
    label({0,y+px(26),w,px(24)},fit(type,{px(15)},note,w-px(16)),event ? amber : muted,15)
        .action=event ? Action{Panel::messages} : Action{};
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
        note(std::to_string(queen.stored_queens.raw())+" new queens waiting.");
        const Command place{K::yard_place_queen,p.x,p.y};
        const auto allowed=availability(g,place);
        button({x,y,w,px(31)},"Place queen at "+name(p),place,{},allowed.allowed(),allowed.allowed());
        y+=px(36);
        if (!allowed.allowed()) note(allowed.reason);
        else if (automatic) note("Placing a queen switches to manual placement.");
        const Command flight{K::yard_mating_flight};
        const auto ready=availability(g,flight);
        button({x,y,w,px(31)},"Mating flight",flight,{},false,ready.allowed());
        y+=px(36);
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
        page_rows.push_back(row);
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
