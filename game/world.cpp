#include "builder.hpp"

#include <algorithm>

namespace play {
using namespace simant;
namespace {
void brackets(Draw& d, Box b, int stroke, Pixel ink, bool outline) {
    for (int sy : {-1,1}) for (int sx : {-1,1}) {
        const int arm=b.w/3;
        const int left=sx<0 ? b.x : b.right()-stroke;
        const int top=sy<0 ? b.y : b.bottom()-stroke;
        const Box h{sx<0 ? left : b.right()-arm,top,arm,stroke};
        const Box v{left,sy<0 ? top : b.bottom()-arm,stroke,arm};
        if (outline) {
            d.rect(h.inset(-1),rgb(0x14110e));
            d.rect(v.inset(-1),rgb(0x14110e));
        }
        d.rect(h,ink);
        d.rect(v,ink);
    }
}

void icon(Draw& d, const Item& i, const Layout& l) {
    const Box b=i.box;
    const auto ink=i.ink;
    auto px=[&](int n) { return l.px(n); };
    const int x=b.cx()-px(8), y=b.cy()-px(8);
    auto bar=[&](int a,int t,int w,int h,int stroke=0) {
        d.rect({x+px(a),y+px(t),px(w),px(h)},ink,0,px(stroke));
    };
    auto line=[&](int a,int t,int u,int v) {
        const int steps=std::max(std::abs(px(u-a)),std::abs(px(v-t)));
        const int pen=px(2);
        for (int j=0;j<=steps;++j)
            d.rect({x+px(a)+(px(u)-px(a))*j/steps-pen/2,
                    y+px(t)+(px(v)-px(t))*j/steps-pen/2,pen,pen},ink);
    };
    switch (i.icon) {
    case Icon::check: line(3,8,7,12); line(7,12,14,4); break;
    case Icon::close: line(3,3,13,13); line(13,3,3,13); break;
    case Icon::plus: bar(7,2,2,12); [[fallthrough]];
    case Icon::minus: bar(2,7,12,2); break;
    case Icon::chevron: line(3,6,8,11); line(8,11,13,6); break;
    case Icon::left: case Icon::right: {
        const int end=i.icon==Icon::left ? 2 : 14;
        bar(2,7,12,2);
        line(8,2,end,8); line(8,14,end,8);
        break;
    }
    case Icon::up: case Icon::down: {
        const int end=i.icon==Icon::up ? 2 : 14;
        bar(7,2,2,12);
        line(2,8,8,end); line(14,8,8,end);
        break;
    }
    case Icon::sprite: case Icon::none: break;
    case Icon::brackets:
        if (l.world.contains(b)) brackets(d,b,px(3),ink,true);
        else brackets(d,{x+px(1),y+px(1),px(14),px(14)},px(2),ink,false);
        break;
    case Icon::menu: for (int j : {2,7,12}) bar(1,j,14,2); break;
    case Icon::pause: bar(3,2,4,12); bar(10,2,4,12); break;
    case Icon::records: bar(1,8,3,7); bar(6,5,3,10); bar(11,1,3,14); break;
    case Icon::messages: bar(1,1,14,11,1); bar(4,4,8,1); bar(4,7,6,1); bar(3,12,2,3); break;
    case Icon::guide: bar(0,2,8,12,1); bar(7,2,8,12,1); break;
    case Icon::silent: case Icon::sound:
        bar(0,6,4,5);
        for (int k=0;k<5;++k) bar(3+k,6-k,1,5+2*k);
        if (i.icon==Icon::silent) { line(10,6,15,11); line(15,6,10,11); }
        else { bar(10,6,2,5); bar(14,4,1,9); }
        break;
    case Icon::mouse:
        d.rect({x+px(2),y-px(1),px(13),px(18)},ink,px(6),px(1));
        bar(3,6,11,1);
        bar(8,0,1,7);
        bar(4,1,4,5);
        break;
    case Icon::triangle: {
        for (int j=0;j<b.h;++j) {
            const int r=j*b.w/(2*b.h);
            for (int sign : {-1,1}) d.rect({b.cx()+sign*r,b.y+j,px(1),1},ink);
        }
        d.rect({b.x,b.bottom()-1,b.w,1},ink);
        const int s=px(2);
        d.rect({b.cx()-s,b.y-s,s*2,s*2},rgb(0x62c94f),s);
        d.rect({b.x-s,b.bottom()-s,s*2,s*2},rgb(0x62b8ea),s);
        d.rect({b.right()-s,b.bottom()-s,s*2,s*2},ink,s);
        d.rect({b.x+i.ax-px(3),b.y+i.ay-px(3),px(6),px(6)},rgb(0xffc21a),px(3));
        break;
    }
    }
}

scene::DrawList local(const Game& g, i16 plane, int x, int y, int w, int h) {
    auto entries=scene::untinted_world(g,plane,{i16::wrap(x),i16::wrap(y),i16::wrap(w),i16::wrap(h)});
    std::erase_if(entries,[](const scene::Entry& e) { return e.layer==scene::Layer::ribbon || e.layer==scene::Layer::balloon; });
    return entries;
}

void landscape(Layers& frame, const Layout& l, const Game& g, const render::Renderer& renderer, Draw& hud) {
    const auto v=logical_view(g);
    if (l.yard) {
        const auto art=l.yard_art;
        frame.zoom=1;
        frame.x=art.x;
        frame.y=art.y;
        const int mode=l.modal ? 0 : v.yard_mode.raw();
        // The DOS strategic strips begin below a message slot and include
        // part of its right border. Use the actual property as the base.
        auto yard=scene::yard_overview(g,i16::wrap(mode==1 ? 1 : 0));
        std::erase_if(yard.entries,[mode](const scene::Entry& e) {
            return e.layer==scene::Layer::ribbon || e.layer==scene::Layer::balloon ||
                   e.layer==scene::Layer::cursor || (mode>=2 && e.layer!=scene::Layer::terrain);
        });
        Image source(513,226,night);
        renderer.draw(source.canvas(),yard.entries,{render::Space::yard});
        frame.world=Image(art.w,art.h);
        for (int j=0;j<art.h;++j) for (int i=0;i<art.w;++i)
            frame.world.pixels[std::size_t(j*art.w+i)]=
                source.pixels[std::size_t((j*226/art.h)*513+i*513/art.w)];
        auto map=hud.clipped(art);
        if (mode>=2) map.rect(art,rgb(0x100f09,150));
        const auto patches=overview(g);
        for (const auto& column:patches) for (const auto& p:column) {
            const bool hover=l.yard_hover && (*l.yard_hover)[0]==p.x && (*l.yard_hover)[1]==p.y;
            const int a=169+28*p.x.raw()-10*p.y.raw(), b=67+10*p.y.raw();
            const int top=l.yard_y(b),h=l.yard_y(b+8)-top,w=l.yard_x(a+25)-l.yard_x(a);
            const int line=std::max(l.px(2),h/6);
            const auto ink=p.current ? blue : p.selected && !l.modal ? amber : clear;
            if (mode>=2 || hover || ink.a) for (int j=0;j<h;++j) {
                const int x=l.yard_x(a)-j;
                if (mode>=2) map.rect({x,top+j,w,1},rgb(0xd0caad,52));
                if (!ink.a && !hover) continue;
                const int edge=std::min(j,h-1-j);
                auto outline=[&](Pixel color,int stroke) {
                    if (edge<stroke) map.rect({x,top+j,w,1},color);
                    else {
                        map.rect({x,top+j,stroke,1},color);
                        map.rect({x+w-stroke,top+j,stroke,1},color);
                    }
                };
                if (ink.a) outline(ink,line+1);
                if (hover) outline(bone,ink.a ? 1 : line);
            }
            if (mode<2) continue;
            for (bool enemy:{false,true}) {
                const int strength=enemy ? p.red.raw() : p.black.raw();
                if (!strength) continue;
                const int size=h-2;
                const int cx=l.yard_x(a+(p.red && p.black ? (enemy ? 14 : 5) : 9));
                const int height=mode==2 ? size : size+strength*h/255;
                Box marker{cx-size/2,top+h-1-height,size,height};
                const int radius=mode==2 ? size/2 : l.px(2);
                map.rect(marker,enemy ? red : rgb(0x080808),radius);
                map.rect(marker,bone,radius,l.px(1));
            }
        }
        return;
    }
    const int size=16*l.zoom;
    const int x=-l.left/size, y=(l.world.y-l.top_pixel)/size;
    frame.x=l.left+size*x;
    frame.y=l.top_pixel+size*y;
    const int w=(l.world.w-frame.x+size-1)/size, h=(l.world.bottom()-frame.y+size-1)/size;
    frame.world=Image(w*16,h*16,rgb(0x14110e));
    auto entries=local(g,v.plane,x,y,w,h);
    const render::Placement camera{render::Space::edit,-x*16,-y*16};
    if (l.field && v.plane==1) {
        auto ground=entries;
        std::erase_if(ground,[](const auto& e){return e.layer!=scene::Layer::terrain;});
        std::erase_if(entries,[](const auto& e){return e.layer==scene::Layer::terrain;});
        renderer.draw(frame.world.canvas(),ground,camera);
        l.field->paint(frame.world,x,y);
    }
    renderer.draw(frame.world.canvas(),entries,camera);
    for (const auto& entry:entries)
        if (entry.actor && entry.actor->activity==scene::Activity::recruited && entry.actor->colony==Side::black) {
            const auto cell=l.cell(entry.at.x.raw(),entry.at.y.raw());
            brackets(hud,cell,l.px(2),rgb(0xffc21a),true);
        }
}

void portrait(Draw& d,const Layout& l,const Game& g,const render::Renderer& renderer) {
    if (!l.portrait.w) return;
    const auto p=player_status(g);
    Image tile(16,16,rgb(0x14110e));
    renderer.draw(tile.canvas(),local(g,p.plane,p.x.raw(),p.y.raw(),1,1),
                  {render::Space::edit,-16*p.x.raw(),-16*p.y.raw()});
    const int k=(l.portrait.w-l.px(4))/16;
    d.image(l.portrait.cx()-8*k,l.portrait.cy()-8*k,tile,k,8*k);
    d.rect(l.portrait,p.health<p.critical_warning || p.health<p.warning ? rgb(0xf2553d) : rgb(0xffc21a),l.portrait.w/2,l.px(2));
}
}

Layers draw(const Assets& assets, const Session& session, const Layout& l) {
    auto frame=l.backdrop ? draw(assets,session,*l.backdrop) :
        Layers{Image(1,1),Image(l.screen.w,l.screen.h),l.world,0,0,l.zoom};
    Draw d(frame.overlay.canvas());
    auto hud=d.clipped(l.world);
    if (l.yard) {
        const auto a=l.yard_art;
        const auto bg=rgb(0x14110e);
        hud.rect({0,l.world.y,l.world.w,a.y-l.world.y},bg);
        hud.rect({0,a.bottom(),l.world.w,l.world.bottom()-a.bottom()},bg);
        hud.rect({0,a.y,a.x,a.h},bg);
        hud.rect({a.right(),a.y,l.world.right()-a.right(),a.h},bg);
    }
    if (!l.title && !l.backdrop) landscape(frame,l,session.game(),assets.renderer,hud);
    const int fade=l.px(16);
    hud.gradient({0,l.world.y,l.world.w,fade},rgb(0,75),clear);
    hud.gradient({0,l.world.bottom()-fade,l.world.w,fade},clear,rgb(0,75));
    if (l.danger.a) {
        auto color=l.danger;
        color.a=205;
        auto edge=l.world;
        edge.w=l.right_edge();
        hud.rect(edge,color,0,l.px(6));
        color.a=112;
        hud.gradient({0,edge.y,edge.w,l.px(38)},color,clear);
        hud.gradient({0,edge.bottom()-l.px(38),edge.w,l.px(38)},clear,color);
    }
    if (l.pointed.w) {
        hud.rect(l.pointed,rgb(0x14110e,170),l.px(3),l.px(3));
        hud.rect(l.pointed.inset(l.px(1)),rgb(0xefe7d6),l.px(2),l.px(1));
    }
    auto paint=[&](Draw& painter,const Item& item) {
        if (item.shadow) hud.shadow(item.box,item.radius,item.shadow);
        if (item.background.a) painter.rect(item.box,item.background,item.radius);
        if (item.border.a) painter.rect(item.box,item.border,item.radius,l.px(1));
        if (item.label.width) painter.text(item.box,item.label,item.ink);
        if (item.icon==Icon::sprite) {
            Image tile(16,16);
            const scene::Position pos{0,0};
            const scene::DrawList art{
                {scene::Layer::terrain,pos,scene::Resource{"HCEGANT",9,10,i16::wrap(item.ax>=18 ? 144 : 0)}},
                {scene::Layer::life,pos,scene::Resource{"HCEGANT",9,i16::wrap(item.ax),i16::wrap(item.ay)}}};
            assets.renderer.draw(tile.canvas(),art,{render::Space::edit});
            painter.image(item.box.x,item.box.y,tile,item.magnification);
        } else if (item.icon!=Icon::none) icon(painter,item,l);
        if (item.picture) painter.image(item.box.x,item.box.y,*item.picture,item.magnification);
    };
    for (const auto& item:l.items) paint(d,item);
    auto clipped=d.clipped(l.visible);
    for (const auto& item:l.body) paint(clipped,item);
    if (l.limit) {
        const int h=l.px(22);
        const auto vp=l.viewport;
        const auto shade=rgb(0x1f1b16);
        if (l.offset) clipped.gradient({vp.x,vp.y,vp.w,h},shade,clear);

    }
    portrait(d,l,session.game(),assets.renderer);
    return frame;
}
} // namespace play
