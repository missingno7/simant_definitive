#include "builder.hpp"

#include <algorithm>
#include <cmath>

namespace play {
using namespace simant;
namespace {
std::string since(u32 now,u32 then) {
    const auto seconds=static_cast<unsigned>((now-then).raw()*(12.*65536/14318180));
    if (seconds>=3600) return std::to_string(seconds/3600)+" h";
    if (seconds>=60) return std::to_string(seconds/60)+" min";
    if (seconds) return std::to_string(seconds)+" s";
    return "now";
}
}

int Builder::messages_page(Box page) {
    const int x=page.x, w=page.w;
    int y=page.y;
    const auto& log=session.messages();
    const auto tick=progress(g).logical_ticks;
    const auto black=colony_status(g,Side::black);
    const auto p=player_status(g);
    const auto attack=content_text(g,Topic::advice,1020,5).ref;
    const auto b=history_series(g,Series::black_population), r=history_series(g,Series::red_population);
    const int n=b.count.raw();
    Box plot{};
    if (n>1) {
        label({x,y,w,px(22)},"POPULATION    LAST "+std::to_string(n)+" READINGS",muted,14,Face::bold,true);
        label({page.right()-px(164),y,px(80),px(22)},"Black",bone,14,Face::bold);
        label({page.right()-px(80),y,px(80),px(22)},"Red",red,14,Face::bold);
        y+=px(28);
        int peak=1;
        for (int i=64-n;i<64;++i)
            peak=std::max({peak,int(b.samples[i16::wrap(i)].raw()),int(r.samples[i16::wrap(i)].raw())});
        const int h=px(76);
        plot={x,y,w,h};
        auto& chart=box(plot,night,rule,5).picture.emplace(w,h);
        auto canvas=chart.canvas();
        for (const auto* line:{&b,&r}) {
            auto pos=[&](int i){return px(6)+i*(w-px(12))/(n-1);};
            auto at=[&](int i){return h-px(6)-(h-px(12))*line->samples[i16::wrap(64-n+i)].raw()/peak;};
            for (int i=1;i<n;++i) for (int j=0;j<px(2);++j)
                canvas.line(pos(i-1),at(i-1)+j,pos(i),at(i)+j,line==&b ? bone : red);
        }
        y+=h+px(14);
    }
    struct Pin { int index,number,center; bool selected; };
    std::vector<Pin> pins;
    int number=0;
    for (int index=static_cast<int>(log.size());index-->0;) {
        const auto& message=log[static_cast<std::size_t>(index)];
        const bool warning=message.content.ref.topic==Topic::advice;
        if (view.warnings && !warning) continue;
        const bool selected=view.selected<0 ? !number : index==view.selected;
        ++number;
        // Anchor to the latest reading observed by the time of posting.
        // Timestamps before a load are unknown, even when the file has history.
        const auto& times=session.reading_times();
        if (plot.w && (number<=12 || selected)) {
            for (std::size_t i=times.size();i-->0;) {
                if (tick-times[i]<tick-message.tick) continue;
                const int sample=n-static_cast<int>(times.size()-i);
                if (sample<0) break;
                const int center=x+px(14)+sample*(w-px(28))/(n-1);
                pins.push_back({index,number,center,selected});
                break;
            }
        }
        using A=Anchor::Kind;
        const auto kind=message.anchor.kind;
        const bool raid=message.content.ref==attack;
        const bool colony=kind==A::black_colony && !raid;
        const bool player=kind==A::player;
        const std::string who=raid ? "Red" : colony ? "Colony" : player ? "You" : kind==A::spider ? "Spider" :
                              kind==A::ant ? "Ant" : kind==A::cell ? "Cell" : "Yard";
        const auto accent=raid ? red : player ? amber : bone;
        const int span=w-px(192);
        auto text=message.content.text;
        for (auto pos=text.find("\\n");pos!=text.npos;pos=text.find("\\n",pos))
            text.replace(pos,2," ");
        std::replace_if(text.begin(),text.end(),[](char c){return static_cast<unsigned char>(c)<32;},' ');
        auto split=text.npos;
        if (type.width({px(16),Face::voice},text)>span) {
            for (auto k=text.find(' ');k!=text.npos;k=text.find(' ',k+1))
                if (type.width({px(16),Face::voice},text.substr(0,k))<=span) split=k;
        }
        const int header=px(split==text.npos ? 40 : 60);
        const int height=header+(selected ? px(110) : 0);
        const Box row{x,y,w,height};
        page_rows.push_back(row);
        box(row,selected ? raised : panel,selected ? muted : rule,5);
        box({x,y,w,header}).action=Select{Select::message,index};
        label({x+px(4),y,px(37),header},std::to_string(number),muted,13);
        box({x+px(45),y+header/2-px(5),px(10),px(10)},colony ? night : accent,accent,5);
        label({x+px(62),y,px(62),header},who,accent,14,Face::bold,true);
        label({x+px(126),y,span,split==text.npos ? header : px(36)},text.substr(0,split),accent,16,Face::voice,true);
        if (split!=text.npos) label({x+px(126),y+px(24),span,px(28)},fit(type,{px(16),Face::voice},text.substr(split+1),span),accent,16,Face::voice,true);
        label({page.right()-px(64),y,px(62),header},since(tick,message.tick),muted,13);
        if (selected) {
            const int top=y+header;
            auto fact=[&](int j,std::string_view title,int value) {
                label({x+px(16),top+px(24*j),px(270),px(23)},title,muted,14,Face::regular,true);
                label({x+px(290),top+px(24*j),px(70),px(23)},std::to_string(value),bone,15,Face::bold);
            };
            if (raid) {
                const auto surface=scene::world(g,1,{0,0,128,64});
                const auto count=std::ranges::count_if(surface,[](const scene::Entry& e) {
                    return e.actor && e.actor->colony==Side::red && !e.actor->tail;
                });
                fact(0,"Red ants on the surface",static_cast<int>(count));
                fact(1,"Black soldiers",black.soldiers.raw());
            } else if (player) {
                fact(0,"Your health",p.health.raw());
                fact(1,"Health warning below",p.warning.raw());
            } else {
                fact(0,"Colony health",black.health.raw());
                fact(1,"Food in the nest",black.food.raw());
            }
            const int bottom=row.bottom()-px(43);
            button({x+px(16),bottom,px(104),px(30)},"Show me",Select{Select::show,index},{},true,(!player || availability(g,{K::focus_player}).allowed()) &&
                   ((kind!=A::human && kind!=A::yard) || progress(g).mode==game_type::full));
            if (colony) button({x+px(128),bottom,px(125),px(30)},"Set behavior",Panel::colony);
            button({x+px(colony ? 261 : 128),bottom,px(86),px(30)},"Guide",Select{Select::article,raid ? 145 : player ? 141 : 146});
        }
        y+=height+px(4);
    }
    std::vector<int> placed;
    for (bool current:{true,false}) for (const auto& pin:pins) {
        if (pin.selected!=current || std::ranges::any_of(placed,[&](int i){return std::abs(pin.center-i)<px(28);})) continue;
        placed.push_back(pin.center);
        const auto color=current ? amber : bone;
        const Box circle{pin.center-px(12),plot.y+px(4),px(24),px(24)};
        box({pin.center,plot.y+px(28),px(1),plot.h-px(30)},color);
        box(circle,color,night,12).action=Select{Select::message,pin.index};
        label(circle,std::to_string(pin.number),night,13,Face::bold);
    }
    if (!number) {
        label({x,y,w,px(64)},view.warnings ? "No warnings yet." : "Nothing has been said yet.",muted,18,Face::voice);
        y+=px(64);
    }
    return y;
}
} // namespace play
