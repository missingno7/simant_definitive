#include "builder.hpp"

#include <algorithm>
#include <cmath>

namespace play {
using namespace simant;

void Builder::sprite(Box slot,int row,bool nest,bool enemy) {
    // The same 16-pixel sprite rows and headings as the selected design.
    const int k=std::max(1,slot.w/16);
    auto& item=box({slot.cx()-8*k,slot.cy()-8*k,16*k,16*k});
    item.magnification=k;
    item.ax=(nest ? 18 : 15)+(enemy ? 1 : 0);
    item.ay=row*8+(enemy && !nest ? 6 : 2);
    item.icon=Icon::sprite;
}

void Builder::panel_view() {
    const auto page_id=out.yard && view.panel==Panel::closed ? Panel::property : view.panel;
    const Box dock=out.dock;
    const int x=dock.x+px(14), w=dock.w-px(32);
    const int head=px(44);
    box(dock,panel,rule).shadow=px(8);
    box({dock.x,dock.y+head,dock.w,px(1)},rule);
    const char* title=page_id==Panel::lessons ? "Lessons" : page_id==Panel::property ? "Property" : view.panel==Panel::colony ? "Colony" : view.panel==Panel::records ? "Records" :
                      view.panel==Panel::load ? "Load a game" : view.panel==Panel::settings ? "Settings" :
                      view.panel==Panel::credits ? "Credits" : view.panel==Panel::guide ? "Field guide" : view.panel==Panel::pause ? "Game paused" : "Messages";
    const int title_width=page_id==Panel::guide ? dock.w-px(477) : px(164);
    label({x,dock.y,title_width,head},title,bone,18,Face::bold,true);
    if (page_id==Panel::property)
        keyed({dock.right()-px(180),dock.y+px(8),px(168),px(28)},"Back to patch",Command{K::return_patch},"Escape");
    else if (view.panel==Panel::pause)
        keyed({dock.right()-px(128),dock.y+px(8),px(116),px(28)},"Resume",Panel::closed,"Escape",true);
    else keyed({dock.right()-px(112),dock.y+px(8),px(100),px(28)},"Close",Panel::closed,"Escape");
    out.viewport={dock.x+1,dock.y+head+1,dock.w-px(14),dock.h-head-2};
    if (view.panel==Panel::guide) {
        const int right=dock.right()-px(120);
        if (!out.title) button({right-px(331),dock.y+px(8),px(106),px(28)},"What is this?",Local::help);
        button({right-px(221),dock.y+px(8),px(41),px(28)},"",Select{Select::previous,0},{},false,!view.previous.empty(),Icon::left);
        button({right-px(176),dock.y+px(8),px(86),px(28)},"Contents",Select{Select::article,128},{},view.article==128);
        button({right-px(86),dock.y+px(8),px(86),px(28)},"Glossary",Select{Select::article,0},{},!view.article);
        if (view.definition) out.viewport.h-=glossary_popup({x,out.viewport.y,w,out.viewport.h});
    }
    if (view.panel==Panel::messages) {
        const auto& log=session.messages();
        const auto warnings=std::ranges::count_if(log,[](const Notification& n){return n.content.ref.topic==Topic::advice;});
        const int right=dock.right()-px(120);
        button({right-px(125)-px(93),dock.y+px(8),px(93),px(28)},"All "+std::to_string(log.size()),Select{Select::filter,0},{},!view.warnings);
        button({right-px(125),dock.y+px(8),px(125),px(28)},"Warnings "+std::to_string(warnings),Select{Select::filter,1},{},view.warnings);
        out.viewport.h-=px(48);
        const int y=out.viewport.bottom()+px(10);
        button({x,y,px(218),px(28)},logical_view(g).messages ? "Colony advice on" : "Colony advice off",Command{K::option_toggle,4},{},logical_view(g).messages);
        button({x+w-px(130),y,px(130),px(28)},"Clear the list",Select{Select::clear_log,0},{},false,!log.empty());
    }
    const Box page{x,out.viewport.y+px(12),w,out.viewport.h};
    scrolling=true;
    int end=page.y;
    switch (page_id) {
    case Panel::property: end=property_page(page); break;
    case Panel::lessons: end=lesson_page(page); break;
    case Panel::closed: return;
    case Panel::colony: end=colony_page(page); break;
    case Panel::records: end=records_page(page); break;
    case Panel::messages: end=messages_page(page); break;
    case Panel::guide: end=guide_page(page); break;
    case Panel::credits: end=credits(page); break;
    case Panel::settings: end=settings(page); break;
    case Panel::load:
    case Panel::pause: end=pause_page(page); break;
    }
    scrolling=false;
    if (end+px(14)>out.viewport.bottom()) out.viewport.h-=px(34);
    out.limit=std::max(0,end+px(14)-out.viewport.bottom());
    out.offset=std::clamp(view.scroll,0,out.limit);
    for (auto& i:out.body) i.box.y-=out.offset;
    for (auto& b:out.triangles) b.y-=out.offset;
    for (auto& b:out.charts) b.y-=out.offset;
    // Keep the scroll extent stable while clipping painting and hit testing
    // to the last complete row. Page down starts before that same boundary.
    out.visible=out.viewport;
    if (!out.limit) return;
    auto trim=[&](Box row) {
        if (row.y>=out.visible.y && row.y<out.visible.bottom() && row.bottom()>out.visible.bottom())
            out.visible.h=row.y-out.visible.y;
    };
    for (auto row:page_rows) {
        row.y-=out.offset;
        trim(row);
    }
    for (const auto& item:out.body)
        if (item.padding || item.label.width) trim(item.box);
    const auto& vp=out.viewport;
    out.rail={vp.right()+px(2),vp.y+px(6),px(8),vp.h-px(12)};
    const auto& rail=out.rail;
    const int height=std::max(px(30),rail.h*vp.h/(vp.h+out.limit));
    out.thumb={rail.x,rail.y+(rail.h-height)*out.offset/out.limit,rail.w,height};
    box(rail,night,clear,4);
    box(out.thumb,muted,clear,4);
    if (out.offset<out.limit) {
        const Box more{dock.cx()-px(80),vp.bottom()+px(5),px(160),px(24)};
        button(more,"More below",Select{Select::scroll,out.offset+out.visible.h-px(32)},"PageDown",true);
    }
}

std::optional<Command> Layout::drag(int index,int x,int y) const {
    const auto& t=triangles.at(static_cast<unsigned>(index));
    if (!t.w || !t.inset(-px(10)).contains(x,y)) return {};
    const int down=std::clamp(y-t.y,0,t.h-1);
    const int radius=down*t.w/(2*(t.h-1));
    if (std::abs(x-t.cx())>radius+px(10)) return {};
    // The direct share command avoids rounding the pointer through the old
    // display. Compute the third coordinate by subtraction to preserve the sum.
    const int base=down*65535/(t.h-1);
    const int right=std::clamp(base/2+(x-t.cx())*65535/(t.w-1),0,base);
    Command cmd{index==0 ? K::behavior_weights : K::caste_weights};
    cmd.weights[0]=u16::wrap(65535-base);
    cmd.weights[1]=u16::wrap(base-right);
    cmd.weights[2]=u16::wrap(right);
    return cmd;
}

void apply_action(Session& session,View& v,const Layout& l,const Action& action) {
    v.help_message.clear();
    const auto* local=std::get_if<Local>(&action);
    if (!local || *local!=Local::focus_next) v.focus_key.clear();
    if (const auto* file=std::get_if<FileAction>(&action)) {
        apply_file(session,v,*file);
    } else if (const auto* c=std::get_if<Command>(&action)) {
        if (c->kind==K::option_toggle && session.choosing()) {
            auto& flag=v.options.at(static_cast<std::size_t>(c->value.raw()));
            flag=!flag.value_or(option_flags(session.game()).at(static_cast<std::size_t>(c->value.raw())));
            return;
        }
        if (c->kind==K::pause) {
            apply_action(session,v,l,progress(session.game()).paused ? Panel::closed : Panel::pause);
            if (progress(session.game()).paused && v.panel!=Panel::pause) session.issue({K::pause});
            return;
        }
        v.chooser=Local::none;
        session.issue(*c);
        if (c->kind==K::yard_mode || c->kind==K::yard_select_patch || c->kind==K::return_patch ||
            c->kind==K::yard_transfer_patch) {
            v.panel=Panel::closed;
            v.scroll=0;
            v.location.reset();
        }
        v.inspection.reset();
        if (l.lesson) {
            if (c->kind==K::open_view) {
                v.panel=(c->window==Window::behavior || c->window==Window::caste) ? Panel::colony : Panel::closed;
                if (c->window==Window::map) v.overview=true;
                v.scroll=0;
            } else if (c->kind==K::population) { v.panel=Panel::colony; v.scroll=l.px(390); }
            else if (c->kind==K::help) { v.panel=Panel::guide; v.article=174; v.scroll=0; }
            else if (c->kind==K::plane) { v.panel=Panel::closed; v.scroll=0; }
        }
        if (c->kind==K::experiment_inspect) {
            if (auto info=last_inspection(session.game())) {
                Image tile(16,16);
                auto art=scene::untinted_world(session.game(),*c->plane,{c->value,c->y,1,1});
                std::erase_if(art,[](const auto& e){ return e.layer==scene::Layer::ribbon || e.layer==scene::Layer::balloon; });
                session.renderer().draw(tile.canvas(),art,{render::Space::edit,-16*c->value.raw(),-16*c->y.raw()});
                v.inspection=Inspection{*info,std::move(tile),c->value.raw(),c->y.raw()};
            }
        }
        if (c->kind==K::experiment_select_tool && c->value==5)
            v.scent=tools(session.game()).subtypes[5].raw()+1;
        if (c->kind==K::speed && v.panel==Panel::pause) v.panel=Panel::closed;
        if (c->kind==K::plane || (c->kind>=K::focus_player && c->kind<=K::focus_red_queen) || c->plane)
            v.location.reset();
    } else if (const auto* destination=std::get_if<Panel>(&action)) {
        v.definition=0;
        v.inspection.reset();
        v.chooser=Local::none;
        const auto next=v.panel==*destination ? Panel::closed : *destination;
        if (next==Panel::pause) {
            if (!progress(session.game()).paused) session.issue({K::pause});
            v.feedback.clear();
            try { session.archive.refresh(); }
            catch (const std::exception& e) { v.feedback=e.what(); }
        } else if (next==Panel::closed && v.panel==Panel::pause && progress(session.game()).paused) {
            session.issue({K::pause});
        }
        v.pending={};
        v.quit_after_save=false;
        v.load_after_save.clear();
        v.panel=next;
        v.scroll=0;
    } else if (const auto* select=std::get_if<Select>(&action)) {
        const auto value=select->value;
        switch (select->kind) {
        case Select::lesson: v.lesson=v.lesson==value ? 0 : value; return;
        case Select::scent: v.scent=value; v.chooser=Local::none; return;
        case Select::locate: {
            const auto plane=i16::wrap(std::max(1,value/8192));
            if (logical_view(session.game()).plane!=plane) session.issue({K::plane,plane});
            v.location=Anchor{Anchor::Kind::cell,plane,i16::wrap(value%128),i16::wrap((value/128)%64)};
            return;
        }
        case Select::article:
            v.inspection.reset();
            if (v.panel==Panel::guide && v.article!=value) v.previous.push_back(v.article);
            v.panel=Panel::guide;
            v.article=value;
            v.definition=v.scroll=0;
            return;
        case Select::previous:
            if (!v.previous.empty()) {
                v.article=v.previous.back();
                v.previous.pop_back();
                v.definition=v.scroll=0;
            }
            return;
        case Select::definition: v.definition=v.definition==value ? 0 : value; return;
        case Select::message: v.selected=value; return;
        case Select::clear_log: session.clear_messages(); v.selected=-1; v.scroll=0; return;
        case Select::filter: v.warnings=value!=0; v.selected=-1; v.scroll=0; return;
        case Select::show: {
            const auto anchor=session.messages().at(static_cast<std::size_t>(value)).anchor;
            using A=Anchor::Kind;
            v.location.reset();
            switch (anchor.kind) {
            case A::black_colony: session.issue({K::focus_black_queen}); break;
            case A::player: session.issue({K::focus_player}); break;
            case A::yard: case A::human: session.issue({K::yard_mode}); break;
            case A::spider:
                if (availability(session.game(),{K::focus_spider}).allowed()) {
                    session.issue({K::focus_spider});
                    break;
                }
                [[fallthrough]];
            case A::ant: case A::cell:
                session.issue({K::plane,anchor.plane});
                v.location=anchor;
                break;
            }
            v.panel=Panel::closed;
            v.scroll=0;
            return;
        }
        case Select::scroll: case Select::series: break;
        }
        if (select->kind==Select::scroll) v.scroll=std::clamp(select->value,0,l.limit);
        else {
            auto& series=v.series;
            auto at=std::find(series.begin(),series.end(),select->value);
            if (at!=series.end()) {
                std::move(at+1,series.end(),at);
                series.back()=-1;
            } else {
                at=std::find(series.begin(),series.end(),-1);
                if (at==series.end()) {
                    std::move(series.begin()+1,series.end(),series.begin());
                    at=series.end()-1;
                }
                *at=select->value;
            }
        }
    } else switch (std::get<Local>(action)) {
    case Local::focus_next: {
        const std::string keys=l.lesson && l.lesson<13 ? "RGM" : "LRGM";
        const auto i=keys.find(v.focus_key);
        v.focus_key=keys.substr(v.focus_key.empty() ? 0 : (i+1)%keys.size(),1);
        v.mouse_x=v.mouse_y=-1;
        break;
    }
    case Local::back_to_map: v.destination=-1; break;
    case Local::practice: {
        apply_action(session,v,l,Panel::closed);
        const auto p=player_status(session.game());
        if (logical_view(session.game()).plane!=p.plane || l.yard) session.issue({K::focus_player});
        v.location=Anchor{Anchor::Kind::player,p.plane,p.x,p.y};
        v.chooser=Local::none;
        break;
    }
    case Local::help:
        toggle_help(v);
        if (v.help && v.panel==Panel::guide) { v.panel=Panel::closed; v.definition=v.scroll=0; }
        break;
    case Local::close_inspection: v.inspection.reset(); break;
    case Local::choose: case Local::again: {
        const auto mode=progress(session.game()).mode.raw();
        session.issue({K::end_game_continue});
        const auto scale=v.interface_scale;
        v=View{v.width,v.height,v.display_scale,v.zoom};
        v.interface_scale=scale;
        if (std::get<Local>(action)==Local::again) apply_file(session,v,{FileAction::start,mode});
        else session.archive.refresh();
        break;
    }
    case Local::quit: v.quit=true; break;
    case Local::sound: {
        const auto state=logical_view(session.game());
        const bool on=state.sound_effects || state.music;
        if (state.music==on) session.issue({K::option_toggle,1});
        if (state.sound_effects==on) session.issue({K::option_toggle,2});
        break;
    }
    case Local::zoom_in: case Local::zoom_out:
        v.zoom=std::clamp(l.zoom+(std::get<Local>(action)==Local::zoom_in ? 1 : -1),1,10);
        break;
    case Local::fold_previews: v.previews=!v.previews; break;
    case Local::fold_map: v.overview=!v.overview; v.chooser=Local::none; break;
    case Local::choose_scent: case Local::find:
        v.chooser=v.chooser==std::get<Local>(action) ? Local::none : std::get<Local>(action);
        v.overview=true;
        break;
    case Local::cycle_scent: v.scent=(v.scent+1)%6; break;
    case Local::none: v.chooser=Local::none; v.inspection.reset(); break;
    }
}
} // namespace play
