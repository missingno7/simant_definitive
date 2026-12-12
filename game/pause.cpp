#include "builder.hpp"

#include <algorithm>

namespace play {
using namespace simant;

void apply_file(Session& session,View& v,FileAction action) {
    using F=FileAction;
    v.feedback.clear();
    try {
        switch (action.kind) {
        case F::name:
            v.name.clear();
            v.scroll=0;
            v.pending=action;
            return;
        case F::load: case F::start:
            if (session.choosing()) {
                v.pending=action;
                apply_file(session,v,{F::confirm});
                return;
            }
            [[fallthrough]];
        case F::replace: case F::choose_mode:
            v.pending=action;
            v.scroll=0;
            return;
        case F::scale: v.interface_scale=action.index; return;
        case F::zoom: v.zoom=action.index; return;
        case F::save:
            session.save_as(v.name);
            v.feedback="Saved "+v.name;
            break;
        case F::confirm:
            if (v.pending.kind==F::replace) {
                session.save_as({},v.pending.index);
                v.feedback="Save replaced";
            } else if (v.pending.kind==F::start || v.pending.kind==F::load) {
                session.replace_game(v.pending.index,v.pending.kind==F::load);
                const auto current=option_flags(session.game());
                for (std::size_t i=0;i<current.size();++i)
                    if (v.options[i] && *v.options[i]!=current[i]) session.issue({K::option_toggle,i16::wrap(static_cast<int>(i))});
                const auto scale=v.interface_scale;
                const auto zoom=v.zoom;
                v=View{v.width,v.height,v.display_scale,zoom};
                v.interface_scale=scale;
                if (progress(session.game()).paused) v.panel=Panel::pause;
            }
            break;
        case F::cancel: break;
        }
        v.pending={};
    } catch (const std::exception& e) {
        v.feedback=e.what();
        if (session.choosing()) { v.pending={}; v.panel=Panel::load; }
        v.scroll=0;
    }
}

std::string fit(Type& type,Font font,std::string text,int max_width) {
    if (type.width(font,text)<=max_width) return text;
    do {
        while (!text.empty() && (static_cast<unsigned char>(text.back())&0xc0)==0x80) text.pop_back();
        if (!text.empty()) text.pop_back();
    } while (!text.empty() && type.width(font,text+"...")>max_width);
    return text+"...";
}

int Builder::pause_page(Box page) {
    using F=FileAction;
    const auto& files=session.archive.entries;
    const auto mode=view.pending.kind;
    const int x=page.x, w=page.w, right=page.right();
    int y=page.y;
    auto heading=[&](std::string_view title) {
        label({x,y,w,px(22)},title,muted,14,Face::bold,true);
        y+=px(31);
    };
    if (!view.feedback.empty()) y=paragraph({x,y,w,0},view.feedback,14)+px(8);
    if (out.title) {
        if (files.empty()) return paragraph({x,y,w,0},"No saved games yet. Original .ANT files can be placed in the Saves folder.",16);
    } else {
        if (mode==F::replace || mode==F::load || mode==F::start) {
            const auto& target=mode==F::start ? std::string{} : files.at(static_cast<std::size_t>(view.pending.index)).name;
            const std::string question=mode==F::replace ? "Replace "+target+" with your current game?" :
                (mode==F::load ? "Load "+target+"?" : std::string("Start a new game?"))+
                (progress(g).dirty ? " Unsaved changes will be lost." : "");
            box({x,y,w,px(60)},raised,amber,5);
            label({x+px(12),y,w-px(210),px(60)},fit(type,{px(14)},question,w-px(210)),bone,14,Face::medium,true);
            button({right-px(188),y+px(15),px(82),px(30)},"Cancel",F{});
            button({right-px(98),y+px(15),px(86),px(30)},mode==F::replace ? "Replace" : mode==F::load ? "Load" : "Start",F{F::confirm},{},true);
            y+=px(72);
        }
        if (mode==F::choose_mode) {
            heading("NEW GAME");
            int j=0;
            for (auto response:game_choices(g).choices) if (response.meaning==Answer::new_game) {
                const int span=(w-px(8))/2;
                button({x+(j%2)*(span+px(8)),y+(j/2)*px(42),span,px(36)},response.label,
                       F{F::start,response.command.value.raw()});
                ++j;
            }
            y+=px(90);
            button({x,y,px(100),px(29)},"Cancel",F{});
            y+=px(40);
        }
        button({right-px(109),y,px(109),px(26)},"New game",F{F::choose_mode});
        heading("SAVE OR LOAD");
        if (mode==F::name) {
            const Box field{x,y,w-px(186),px(40)};
            box(field,night,amber,5);
            label(field.inset(px(8)),view.name.empty() ? "Type a save name" : view.name+"|",view.name.empty() ? muted : bone,15,Face::medium,true);
            button({right-px(177),y,px(84),px(40)},"Cancel",F{});
            button({right-px(86),y,px(86),px(40)},"Save",F{F::save},{},true,!view.name.empty());
        } else {
            const Box row{x,y,w,px(48)};
            box(row,raised,rule,5).action=F{F::name};
            label({x+px(16),y,w-px(126),px(48)},"+    Save as a new game",bone,16,Face::bold,true);
            button({right-px(98),y+px(9),px(86),px(30)},"Save",F{F::name});
        }
        y+=px(56);
    }
    int index=0;
    for (const auto& entry:files) {
        const bool current=(mode==F::replace || mode==F::load) && view.pending.index==index;
        const int h=px(84);
        box({x,y,w,h},current ? raised : night,current ? amber : rule,5);
        const int k=std::max(1,px(96)/96);
        const int left=x+px(12)+96*k+px(10);
        if (entry.thumbnail) {
            auto& image=box({x+px(10),y+h/2-32*k,96*k,64*k});
            image.picture=entry.thumbnail;
            image.magnification=k;
        } else label({x+px(10),y,96*k,h},".ANT",muted,16,Face::bold);
        const int span=right-left-px(out.title ? 76 : 162);
        label({left,y+px(4),span,px(20)},fit(type,{px(16),Face::bold},entry.name,span),bone,16,Face::bold,true);
        label({left,y+px(25),span,px(17)},fit(type,{px(13)},entry.description,span),muted,13,Face::medium,true);
        if (!entry.score.empty()) label({left,y+px(44),span,px(17)},fit(type,{px(14),Face::voice},entry.score,span),bone,14,Face::voice,true);
        label({left,y+px(63),span,px(17)},entry.date,muted,13,Face::regular,true);
        if (!out.title) button({right-px(155),y+px(27),px(83),px(30)},"Save over",F{F::replace,index});
        button({right-px(66),y+px(27),px(56),px(30)},"Load",F{F::load,index});
        ++index;
        y+=h+px(7);
    }
    if (out.title) return y;
    return settings({x,y+px(8),w,0});
}

std::array<bool,6> option_flags(const Game& g) {
    const auto o=logical_view(g);
    return {o.autotrack,o.music,o.sound_effects,o.events,o.messages,o.silly};
}

int Builder::settings(Box page) {
    using F=FileAction;
    const int x=page.x, w=page.w, right=page.right();
    int y=page.y;
    auto heading=[&](std::string_view title) {
        label({x,y,w,px(22)},title,muted,14,Face::bold,true);
        y+=px(31);
    };
    if (!out.title) heading("SETTINGS");
    const char* names[]={"Auto-track","Music","Sound effects","Events","Messages","Ant chatter"};
    const char* hints[]={"Follow your ant","Background songs","Game sounds","Picture notices","Colony advice","Ants and spiders speak"};
    auto flags=option_flags(g);
    for (std::size_t i=0;i<flags.size();++i) if (view.options[i]) flags[i]=*view.options[i];
    const int span=(w-px(12))/2;
    for (int i=0;i<6;++i) {
        const int left=x+i%2*(span+px(12)), top=y+i/2*px(49);
        const Box slot{left,top,span,px(44)};
        box(slot,raised,rule,5).action=Command{K::option_toggle,i16::wrap(i)};
        label({left+px(10),top+px(3),span-px(72),px(19)},names[i],bone,15,Face::bold,true);
        label({left+px(10),top+px(22),span-px(72),px(17)},hints[i],muted,13,Face::regular,true);
        const Box pill{slot.right()-px(50),slot.cy()-px(10),px(40),px(20)};
        box(pill,flags[static_cast<std::size_t>(i)] ? bone : night,rule,10);
        box({pill.x+px(flags[static_cast<std::size_t>(i)] ? 23 : 3),pill.cy()-px(7),px(14),px(14)},flags[static_cast<std::size_t>(i)] ? night : dim,clear,7);
    }
    y+=px(153);
    for (bool ui:{false,true}) {
        label({x,y,px(185),px(30)},ui ? "Interface scale" : "World scale",bone,15,Face::bold,true);
        int left=right;
        for (int j:{4,3,2,1,0}) {
            const int scales[]={0,100,125,150,200};
            const int scale=ui ? scales[j] : j+2;
            const auto title=scale ? std::to_string(scale)+(ui ? "%" : "x") : "Auto";
            const bool enabled=ui ? view.width*100>=1280*scale && view.height*100>=720*scale :
                scale*16*(logical_view(g).plane==1 ? 128 : 64)>=out.world.w && scale*1024>=out.world.h;
            left-=px(66);
            button({left,y,px(64),px(30)},title,F{ui ? F::scale : F::zoom,scale},{},
                   (ui ? view.interface_scale : out.zoom)==scale,enabled);
        }
        y+=px(38);
    }
    y+=px(12);
    heading("KEYS");
    const char* keys[][2]={{"Left click","Use the highlighted action"},{"Right click","Pin the pointer menu"},
        {"Home","Find your ant"},{"Arrows","Scroll the world"},{"Wheel","Scroll a panel or zoom"},
        {"F1 / F2 / F3","Surface / black / red nest"},{"F4","Yard in a Full Game"},{"1 / 2","Recruit 5 or 10 ants"},
        {"Shift 2","Recruit all"},{"3 / 4","Release half or all"},{"A","Toggle alarm scent"},{"X","Exchange lives"},
        {"Tab","Colony"},{"R","Records"},{"L","Messages"},{"G / 0","Guide / castes"},{"M","Sound"},
        {"P","Pause or resume"},{"Esc","Close or cancel"},{"F11","Fullscreen"}};
    int j=0;
    for (const auto& row:keys) {
        const int left=x+j%2*(span+px(12)), top=y+j/2*px(30);
        box({left,top,px(82),px(24)},night,rule,4);
        label({left,top,px(82),px(24)},row[0],muted,13,Face::bold);
        label({left+px(90),top,span-px(90),px(24)},row[1],bone,14,Face::regular,true);
        ++j;
    }
    return y+px(300);
}
} // namespace play
