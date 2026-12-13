#include "builder.hpp"

#include <algorithm>
#include <cmath>

namespace play {
using namespace simant;
namespace {
constexpr const char* scents[]={"Off","Black home","Black trail","Red home","Red trail","Alarm"};
constexpr auto spider=rgb(0xd389ff);
}

void Builder::preview(int plane,Box b,int food) {
    const bool surface=plane==1;
    const auto layer=i16::wrap(plane);
    const auto colony=colony_status(g,plane==3 ? Side::red : Side::black);
    const int brood=colony.eggs.raw()+colony.larvae.raw()+colony.pupae.raw();
    const auto stat=surface ? std::to_string(food)+" food" : std::to_string(brood)+" brood";
    const std::string name=surface ? "Surface" : plane==2 ? "Black nest" : "Red nest";
    const int cap=px(26);
    auto& frame=box(b,panel,rule,5);
    frame.action=Command{K::plane,layer};
    frame.shadow=px(5);
    if (view.previews) {
        const int zoom=out.scale>=200 ? 2 : 1;
        const int cols=(b.w-2)/(16*zoom), rows=(b.h-cap-2)/(16*zoom);
        const int width=surface ? 128 : 64;
        const auto& entries=session.plane_scene(plane);
        // Centre on a queen, then brood or the entrance. Empty nests have
        // no colony to follow yet, so show the top of the nest.
        int cx=width/2, cy=0, priority=0;
        for (const auto& e:entries) {
            const int rank=e.actor && e.actor->player ? 5 :
                e.actor && e.actor->caste==scene::Caste::queen && !e.actor->tail ? 4 :
                e.actor && e.actor->caste==scene::Caste::brood ? 3 :
                e.ground && e.ground->entrance ? 2 : e.actor ? 1 : 0;
            if (rank>priority) { priority=rank; cx=e.at.x.raw(); cy=e.at.y.raw(); }
        }
        const int left=std::clamp(cx-cols/2,0,width-cols), top=std::clamp(cy-rows/2,0,64-rows);
        const Box bounds{b.cx()-cols*8*zoom,b.y+1,cols*16*zoom,rows*16*zoom};
        auto& picture=box(bounds);
        picture.magnification=zoom;
        auto& image=picture.picture.emplace(cols*16,rows*16);
        auto local=scene::untinted_world(g,layer,{i16::wrap(left),i16::wrap(top),i16::wrap(cols),i16::wrap(rows)});
        std::erase_if(local,[](const auto& e){return e.layer==scene::Layer::ribbon || e.layer==scene::Layer::balloon;});
        const render::Placement camera{render::Space::edit,-left*16,-top*16};
        if (surface && out.field) {
            auto ground=local;
            std::erase_if(ground,[](const auto& e){return e.layer!=scene::Layer::terrain;});
            std::erase_if(local,[](const auto& e){return e.layer==scene::Layer::terrain;});
            session.renderer().draw(image.canvas(),ground,camera);
            out.field->paint(image,left,top);
        }
        session.renderer().draw(image.canvas(),local,camera);
        Box tag{b.x+px(3),b.y+px(3),px(86),px(20)};
        box(tag,rgb(0x14110e,218),clear,3);
        label(tag,stat,bone,13,Face::bold);
    } else label({b.x+px(92),b.y,b.w-px(128),b.h},stat,muted,13);
    label({b.x+px(8),b.bottom()-cap,px(86),cap},name,bone,14,Face::bold,true);
    keycap({b.right()-px(34),b.bottom()-cap+px(3),px(30),px(20)},"F"+std::to_string(plane));
}

void Builder::overview_card(Box b,const scene::DrawList& surface,int food) {
    box(b,panel,rule,6).shadow=px(6);
    const int x=b.x+px(6), w=b.w-px(12);
    const int bottom=b.bottom()-px(34);
    const Box field{x,b.y+px(6),w,w/2};
    const int row=px(28);
    if (view.chooser==Local::choose_scent) {
        for (int i=0;i<6;++i)
            button({x,field.y+i*row,w,row-px(1)},i ? scents[i] : "Scent off",Select{Select::scent,i},{},view.scent==i);
    } else if (view.chooser==Local::find) {
        label({x,field.y,w,row},"FIND",muted,14,Face::bold);
        const K kinds[]={K::focus_player,K::focus_black_queen,K::focus_red_queen,K::focus_spider};
        const char* names[]={"My ant","Black queen","Red queen","Spider"};
        const auto state=progress(g);
        for (int i=0;i<4;++i) {
            const bool enabled=availability(g,{kinds[i]}).allowed() && (i!=1 || state.black_queen) && (i!=2 || state.red_queen);
            if (!i && enabled) keyed({x,field.y+row,w,row-px(1)},names[i],Command{kinds[i]},"Home");
            else button({x,field.y+(i+1)*row,w,row-px(1)},names[i],Command{kinds[i]},{},false,enabled);
        }
    } else {
        out.map=field;
        auto& im=box(field).picture.emplace(field.w,field.h);
        Draw d(im.canvas());
        auto cell=[&](int a,int c) {
            const int left=a*field.w/128, top=c*field.h/64;
            return Box{left,top,(a+1)*field.w/128-left,(c+1)*field.h/64-top};
        };
        for (const auto& e:surface) if (e.ground) {
            const int a=e.at.x.raw(), c=e.at.y.raw();
            const auto& art=std::get<scene::Resource>(e.content);
            auto ink=session.soil().at(static_cast<unsigned>(10-art.id.raw())).at(static_cast<std::size_t>(art.index.raw()));
            ink.r=Byte(ink.r*3/4); ink.g=Byte(ink.g*3/4); ink.b=Byte(ink.b*3/4);
            if (out.field) ink=out.field->tint(ink,a,c);
            d.rect(cell(a,c),e.ground->food ? green : ink);
        }
        if (logical_view(g).plane==1) {
            const int unit=out.zoom*16;
            d.rect({-out.left*field.w/(128*unit),(out.world.y-out.top_pixel)*field.h/(64*unit),
                    out.right_edge()*field.w/(128*unit),out.world.h*field.h/(64*unit)},muted,0,px(1));
        }
        for (const auto& e:surface) {
            const auto p=cell(e.at.x.raw(),e.at.y.raw());
            if (e.ground && e.ground->entrance) d.rect(p.inset(-px(2)),bone,px(3),px(1));
            if (!e.actor) continue;
            const auto& actor=*e.actor;
            if (actor.species==scene::Species::spider) {
                d.rect(p.inset(-px(4)),night,px(6));
                d.rect(p.inset(-px(3)),spider,px(4));
            } else if (actor.colony && !actor.player) {
                const bool follower=actor.colony==Side::black && actor.activity==scene::Activity::recruited;
                d.rect(follower ? p.inset(-px(1)) : p,follower ? amber : *actor.colony==Side::red ? red : muted);
            }
        }
        const auto player=player_status(g);
        if (player.plane==1 && player.control!=PlayerStatus::Control::experimental) {
            const auto here=cell(player.x.raw(),player.y.raw());
            d.rect(here.inset(-px(5)),night,px(7));
            d.rect(here.inset(-px(4)),amber,px(6));
        }
        auto legend=[&](int left,int top,Pixel color,std::string_view name,int width,bool ring=false) {
            box({x+px(left),top+px(5),px(9),px(9)},ring ? night : color,color,5);
            label({x+px(left+13),top,px(width),px(19)},name,muted,13,Face::medium,true);
        };
        int y=field.bottom()+px(2);
        legend(0,y,amber,"You",30);
        legend(46,y,amber,"Followers",60,true);
        legend(126,y,bone,"Nests",43,true);
        legend(190,y,spider,"Spider",50);
        y+=px(19);
        legend(0,y,muted,"Black ants",65);
        legend(85,y,red,"Red ants",60);
        legend(164,y,green,"Food "+std::to_string(food),79);
    }
    if (introduced(27)) button({x,bottom,px(148),row},std::string("Scent   ")+scents[view.scent],Local::choose_scent,{},view.chooser==Local::choose_scent);
    button({x+px(152),bottom,px(65),row},"Find",Local::find,{},view.chooser==Local::find,true,Icon::chevron);
    button({x+w-px(32),bottom,px(32),row},"",Local::fold_map,{},false,true,Icon::minus);
}

void Builder::markers(const scene::DrawList& surface) {
    const auto plane=logical_view(g).plane;
    const auto player=player_status(g);
    const int unit=16*out.zoom;
    const Box area{0,out.world.y,out.right_edge(),out.world.h};
    const int cx=(area.cx()-out.left)/unit, cy=(area.cy()-out.top_pixel)/unit;
    auto overlaps=[](Box a,Box b) {
        return a.w && b.w && a.x<b.right() && a.right()>b.x && a.y<b.bottom() && a.bottom()>b.y;
    };
    const bool local=plane==player.plane && player.control!=PlayerStatus::Control::experimental;
    const int from_x=local ? player.x.raw() : cx, from_y=local ? player.y.raw() : cy;
    const auto you=local ? out.cell(from_x,from_y).inset(-px(26)) : Box{};
    Box last;
    auto pointer=[&](int x,int y,const std::string& title,Pixel color,Action action) {
        const auto tile=out.cell(x,y);
        if (area.contains(tile.cx(),tile.cy())) return;
        const int distance=static_cast<int>(std::lround(std::hypot(x-from_x,y-from_y)));
        const auto text=title+"   "+std::to_string(distance)+" steps";
        const int width=type.width({px(14),Face::bold},text)+px(44);
        const int height=px(26);
        const int dx=tile.cx()-area.cx(), dy=tile.cy()-area.cy();
        const bool horizontal=std::abs(dx)*area.h>std::abs(dy)*area.w;
        const int margin=px(10);
        int left=std::clamp(tile.cx()-width/2,margin,area.right()-margin-width);
        int top=std::clamp(tile.cy()-height/2,area.y+margin,area.bottom()-height-margin);
        if (horizontal) left=dx<0 ? margin : area.right()-margin-width;
        else top=dy<0 ? area.y+margin : area.bottom()-height-margin;
        Box target{left,top,width,height};
        for (auto avoid:{out.previews,out.overview})
            if (overlaps(avoid,target)) target.x=avoid.x-target.w-margin;
        if (target.x<px(290) && target.bottom()>area.bottom()-px(46)) target.y=area.bottom()-px(84);
        if (overlaps(last,target) || overlaps(you,target))
            target.y+=target.cy()<area.cy() ? px(36) : -px(36);
        if (overlaps(you,target) || overlaps(out.overview,target) || overlaps(out.previews,target) ||
            overlaps(last,target) || overlaps(out.menu,target) || overlaps(out.notice,target) || overlaps(out.inspection,target)) return;
        box(target,rgb(0x14110e,238),rule,6).action=action;
        icon({target.x,target.y,px(26),target.h},horizontal ? dx<0 ? Icon::left : Icon::right :
             dy<0 ? Icon::up : Icon::down,color);
        label({target.x+px(26),target.y,target.w-px(26),target.h},text,color,14,Face::bold);
        last=target;
    };
    if (plane==1) {
        const scene::Entry* nest=nullptr;
        int closest=999;
        for (const auto& e:surface) {
            if (!e.ground || !e.ground->entrance || inspect_cell(g,1,e.at.x,e.at.y).passage->nest!=Side::red) continue;
            const int d=std::abs(e.at.x.raw()-from_x)+std::abs(e.at.y.raw()-from_y);
            if (d<closest) { closest=d; nest=&e; }
        }
        if (nest && introduced(51)) pointer(nest->at.x.raw(),nest->at.y.raw(),"Red nest",red,
                          Select{Select::locate,nest->at.y.raw()*128+nest->at.x.raw()});
        for (const auto& e:surface)
            if (e.actor && e.actor->species==scene::Species::spider)
                pointer(e.at.x.raw(),e.at.y.raw(),"Spider",bone,Command{K::focus_spider});
    } else {
        int closest=-1;
        for (int i=0;i<64;++i) {
            const auto entrance=inspect_cell(g,plane,i16::wrap(i),0).passage;
            if (entrance && (closest<0 || std::abs(i-from_x)<std::abs(closest-from_x))) closest=i;
        }
        if (closest>=0) pointer(closest,0,"Way out",bone,Select{Select::locate,plane.raw()*8192+closest});
    }
    const auto speech=notifications(g).speech;
    if (!speech) return;
    const auto& log=session.messages();
    const auto match=std::find_if(log.rbegin(),log.rend(),[&](const Notification& n){ return n.content.ref==speech->ref; });
    if (match==log.rend() || match->anchor.plane!=plane) return;
    const auto cell=out.cell(match->anchor.x.raw(),match->anchor.y.raw());
    if (!area.contains(cell.cx(),cell.cy())) return;
    const auto& words=speech->text;
    const Font font{px(16),Face::voice};
    std::vector<std::string> lines;
    for (std::size_t start=0;start<words.size();) {
        auto end=words.find("\\n",start);
        lines.push_back(words.substr(start,end-start));
        if (end==words.npos) break;
        start=end+2;
    }
    int w=0;
    for (auto& line:lines) w=std::max(w,type.width(font,line));
    w+=px(24);
    const int h=px(14)+px(21)*static_cast<int>(lines.size());
    const int left=std::clamp(cell.cx()-w/2,px(6),area.right()-px(6)-w);
    for (bool above:{true,false}) {
        const Box note{left,above ? cell.y-px(6)-h : cell.bottom()+px(6),w,h};
        if (!area.contains(note) || overlaps(note,out.previews) || overlaps(note,out.overview) ||
            overlaps(note,you) || overlaps(note,last) || overlaps(note,out.menu)) continue;
        box(note,bone,night,9).shadow=px(5);
        for (int i=0;i<px(7);++i)
            box({cell.cx()-i,above ? note.bottom()+px(5)-i : note.y-px(5)+i,2*i+1,1},bone);
        int y=note.y+px(7);
        for (auto& line:lines) {
            label({left,y,w,px(21)},line,night,16,Face::voice);
            y+=px(21);
        }
        break;
    }
}

void Builder::cards() {
    const int edge=out.right_edge()-px(12);
    const int cap=px(26), gap=px(5), zoom=out.scale>=200 ? 2 : 1;
    const int width=view.previews ? 16*zoom*(px(tight ? 144 : 192)/(16*zoom))+2 : px(218);
    const int height=cap+(view.previews ? 16*zoom*(px(tight ? 80 : 112)/(16*zoom))+2 : 0);
    int y=out.world.y+px(12);
    const int top=y;
    if (!introduced(10)) return;
    const auto& surface=session.plane_scene(1);
    if (out.dock.w) return;
    const int food=static_cast<int>(std::ranges::count_if(surface,[](const auto& e){ return e.ground && e.ground->food; }));
    if (introduced(20)) {
        for (int plane=1;plane<=3;++plane) {
            if (plane==3 && !introduced(51)) continue;
            if (plane==logical_view(g).plane.raw()) continue;
            preview(plane,{edge-width,y,width,height},food);
            y+=height+gap;
        }
        button({edge-width,y,width,cap},"Previews",Local::fold_previews,{},false,true,view.previews ? Icon::minus : Icon::plus);
        out.previews={edge-width,top,width,y+cap-top};
    }
    const int w=view.overview ? px(268) : px(152);
    const int h=view.overview ? px(214) : px(28);
    out.overview={edge-w,out.world.bottom()-px(12)-h,w,h};
    if (view.overview) overview_card(out.overview,surface,food);
    else button(out.overview,"Overview map",Local::fold_map,{},false,true,Icon::plus);
}
} // namespace play
