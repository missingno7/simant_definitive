#pragma once

#include "play.hpp"

namespace play {
constexpr auto night=rgb(0x14110e), panel=rgb(0x1f1b16), raised=rgb(0x2b261f), bone=rgb(0xefe7d6),
    muted=rgb(0xc4baa8), dim=rgb(0x968d7e), amber=rgb(0xffc21a), red=rgb(0xf2553d),
    rule=rgb(0x4d4538), green=rgb(0x62c94f), blue=rgb(0x62b8ea);

std::string fit(Type&,Font,std::string,int max_width);

struct Builder {
    Type& type;
    const Session& session;
    const Game& g;
    const View& view;
    Layout& out;
    bool tight;
    bool scrolling=false;
    std::vector<Box> page_rows{}; // atomic rows at a scrolling page boundary
    int px(int n) const { return out.px(n); }

    Item& box(Box b, Pixel bg=clear, Pixel edge=clear, int r=0) {
        return (scrolling ? out.body : out.items).emplace_back(Item{b,bg,edge,px(r)});
    }
    Item& label(Box b, std::string_view s, Pixel color=bone, int size=14,
                Face face=Face::medium, bool left=false) {
        Font f{px(size),face};
        while (f.pixels>px(12) && type.width(f,s)>b.w) --f.pixels;
        auto mask=type.raster(f,s);
        if (mask.width>b.w || mask.height>b.h)
            throw simant::Fault("Play label exceeds slot: "+std::string(s)+" ("+std::to_string(mask.width)+"x"+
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
        const bool hover=enabled && b.contains(view.mouse_x,view.mouse_y+(scrolling ? view.scroll : 0));
        auto& item=box(b,!enabled ? rgb(0x25221e) : on ? bone : hover ? rgb(0x453c31) : flat ? clear : night,
                       !enabled || flat || on ? clear : rule,4);
        item.padding=px(6);
        if (const auto* c=std::get_if<Command>(&action)) item.topic=guide_topic(*c);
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
        if (!s.empty()) {
            b.x+=px(6);
            b.w-=2*px(6);
            label(b,s,color,14,on ? Face::bold : Face::medium);
        }
    }
    void keycap(Box b,std::string_view key) {
        auto& cap=box(b,night,rule,3);
        cap.padding=px(3);
        cap.keycap=true;
        label(b,key,muted,13,Face::bold);
    }
    void keyed(Box b,const std::string& s,Action action,const std::string& key,bool on=false) {
        button(b,"",action,key,on);
        const std::string display=key=="Return" ? "Enter" : key=="Escape" ? "Esc" : key;
        const int w=type.width({px(13),Face::bold},display)+px(12);
        keycap({b.right()-w-px(6),b.cy()-px(10),w,px(20)},display);
        label({b.x+px(6),b.y,b.w-w-px(18),b.h},s,on ? night : bone,14,on ? Face::bold : Face::medium);
    }
    void interruption(const simant::Request&);
    void ambient();
    void tutorial_dock();
    int lesson_page(Box);
    bool introduced(int n) const { return !out.lesson || out.lesson>=n; }
    void property();
    int property_page(Box);
    void title_screen();
    void result_screen();
    void chart(Box,const std::vector<simant::HistorySeries>&,bool health,int cross);
    int credits(Box);
    int settings(Box);
    int keys(Box);
    void top();
    void strip(const simant::PlayerStatus&);
    void colony(int left);
    void experiment();
    void inspect_card();
    void pointer();
    void panel_view();
    void cards();
    void markers(const simant::scene::DrawList&);
    void preview(int plane,Box,int food);
    void overview_card(Box,const simant::scene::DrawList&,int food);
    void sprite(Box,int row,bool nest,bool enemy);
    void allocation_card(Box,simant::AllocationKind);
    int colony_page(Box);
    int records_page(Box);
    int score_block(Box);
    int messages_page(Box);
    int guide_page(Box);
    int pause_page(Box);
    int glossary_popup(Box);
    int paragraph(Box,std::string_view,int,const simant::Information* = nullptr);
};

} // namespace play
