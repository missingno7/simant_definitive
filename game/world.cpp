#include "play.hpp"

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
    switch (i.icon) {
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
    case Icon::sound:
        bar(0,6,4,5);
        for (int k=0;k<5;++k) bar(3+k,6-k,1,5+2*k);
        bar(10,6,2,5); bar(14,4,1,9); break;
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
        const int k=std::max(1,l.world.h/226);
        const int w=std::max(513,(l.world.w+k-1)/k), h=(l.world.h+k-1)/k;
        frame.zoom=k;
        frame.world=Image(w,h,rgb(0x2a2210));
        frame.x=(l.world.w-w*k)/2;
        frame.y=l.world.y;
        auto yard=scene::yard_overview(g,v.yard_mode);
        std::erase_if(yard.entries,[](const scene::Entry& e) { return e.layer==scene::Layer::ribbon || e.layer==scene::Layer::balloon; });
        renderer.draw(frame.world.canvas(),yard.entries,{render::Space::yard,(w-513)/2,(h-226)/2});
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
    Layers frame{Image(1,1),Image(l.screen.w,l.screen.h),l.world,0,0,l.zoom};
    Draw d(frame.overlay.canvas());
    auto hud=d.clipped(l.world);
    if (!l.title) landscape(frame,l,session.game(),assets.renderer,hud);
    const int fade=l.px(16);
    hud.gradient({0,l.world.y,l.world.w,fade},rgb(0,75),clear);
    hud.gradient({0,l.world.bottom()-fade,l.world.w,fade},clear,rgb(0,75));
    if (l.danger.a) {
        auto color=l.danger;
        color.a=122;
        auto edge=l.world;
        edge.w=l.right_edge();
        hud.rect(edge,color,0,l.px(4));
        color.a=82;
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
    auto clipped=d.clipped(l.viewport);
    for (const auto& item:l.body) paint(clipped,item);
    portrait(d,l,session.game(),assets.renderer);
    return frame;
}
} // namespace play
