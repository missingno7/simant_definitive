#include "screen.hpp"
#include <cmath>

namespace painter {
namespace {
constexpr Color panel=0x192329, bar=0x1e2b32, deep=0x121b21, border=0x34444b,
    fg=0xf2f6f7, sub=0xb2c2ca, dim=0x8c9ca3, mint=0x79e2bf, gold=0xffd479,
    red=0xff887e, selected=0x26443f, hover=0x364b54, pressed=0x456470;
constexpr Color palette[]{mint,red,gold,0x8ebcff,0xe5a7ff,0xaac973,0x5bcdee,0xffaf73,0xada6ff,0xee90b7};
}

void Screen::begin(Box b,Color bg) {
    auto part=b.cut(clip);
    if (part.w<=0 || part.h<=0) part={0,0,0,0};
    blocks.push_back({part,bg});
}
void Screen::fill(Box r,Color color,int radius,int stroke) {
    blocks.back().ops.push_back({Op::shape,r,color,px(radius),px(stroke)});
}
void Screen::line(int x,int y,int u,int v,Color color,int thickness) {
    blocks.back().ops.push_back({Op::segment,{x,y,u,v},color,0,px(thickness)});
}
void Screen::label(Box r,string_view s,int size,Color color,bool bold,Align align) {
    blocks.back().ops.push_back({Op::label,r,color,0,0,{px(size),bold},align,string(s)});
}
void Screen::widget(Id id,Box r,bool enabled) { controls.push_back({id,r,enabled}); }
void Screen::ring(Id id,Box r) {
    if (keyboard && focus==id) fill(r,gold,5,2);
}
void Screen::button(Id id,Box r,string_view s,bool enabled) {
    widget(id,r,enabled);
    bool down=keyHeld==id || (held==id && hot==id);
    fill(r,!enabled ? panel : down ? pressed : hot==id ? hover : 0x2c3d46,5);
    fill(r,hot==id ? sub : enabled ? 0x48606a : border,5,1);
    label(r,s,14,enabled ? fg : dim,true,center);
    ring(id,r);
}
void Screen::scrollbar(Scroll& s) {
    if (!s.limit) return;
    auto b=s.viewport;
    auto track=b.end(px(8)).inset(px(2),0);
    int h=std::max(px(12),int(double(track.h)*track.h/(track.h+s.limit)));
    fill(track,border,2);
    s.thumb={track.x,track.y+(track.h-h)*s.offset/s.limit,track.w,h};
    fill(s.thumb,scrolling==&s ? mint : dim,2);
}

void Screen::layout() {
    controls.clear();
    clip=window;
    Box main=window;
    int lower=px(320), upper=std::min(px(600),window.w-px(312));
    inspector=std::clamp(inspector,lower,upper);
    auto sidePanel=main.end(inspector);
    Box splitter=main.end(px(8));
    int dock=expanded ? std::min(window.h-px(164),px(window.h>=px(900) ? 432 : 340)) : px(52);
    auto top=main.row(px(56));
    map=main.row(main.h-dock);
    updateView();
    toolbar(top);
    widget(world,map);
    widget(edge,splitter);
    begin(splitter,hot==edge || held==edge ? hover : deep);
    fill({splitter.cx()-px(1),splitter.cy()-px(24),px(2),px(48)},dim,1);
    ring(edge,splitter);
    inspect(sidePanel);
    clip=window;
    dashboard(main);
    clip=window;
}

void Screen::toolbar(Box r) {
    begin(r,bar);
    auto row=r.inset(px(16),px(12));
    auto restore=row.end(grid(width(tr(Label::reset),14,true))+px(24));
    row.end(px(8));
    auto inc=row.end(px(36));
    row.end(px(4));
    auto dec=row.end(px(36));
    row.end(px(16));
    string step=string(tr(Label::step))+"  "+std::to_string(session.step());
    int title=grid(width(tr(Label::title),20,true))+px(24);
    int plane=grid(width(tr(view.plane),15))+px(20);
    int number=width(step,15);
    if (row.w>=title+plane+number) label(row.column(title),tr(Label::title),20,mint,true);
    if (row.w>=plane+number) label(row.column(plane),tr(view.plane),15,sub);
    label(row,step,15,fg,false,right);
    button(minus,dec,"",view.zoom>px(8));
    button(plus,inc,"",view.zoom<px(64));
    for (auto b : {dec,inc}) line(b.cx()-px(5),b.cy(),b.cx()+px(5),b.cy(),fg);
    line(inc.cx(),inc.cy()-px(5),inc.cx(),inc.cy()+px(5),fg);
    button(reset,restore,tr(Label::reset));
}

void Screen::inspect(Box r) {
    bool tall=d.height>=px(900);
    int pad=px(tall ? 24 : 16);
    auto head=r.row(px(56));
    begin(head,bar);
    auto header=head.inset(pad,px(12));
    if (session.pinned()) button(unpin,header.end(px(84)),tr(Label::unpin));
    label(header,tr(Label::inspector),19,fg,true);
    if (!session.pinned()) {
        begin(r,panel);
        auto hint=r.inset(pad,pad);
        auto s=tr(Label::select_hint);
        while (width(s,15)>hint.w) {
            auto split=s.rfind(' ');
            while (split!=string_view::npos && width(s.substr(0,split),15)>hint.w)
                split=s.rfind(' ',split-1);
            if (split==string_view::npos) break;
            label(hint.row(px(24)),s.substr(0,split),15,sub);
            s.remove_prefix(split+1);
        }
        label(hint.row(px(24)),s,15,sub);
        return;
    }

    clip=r;
    int fieldH=px(tall ? 32 : 24), titleH=px(tall ? 52 : 40);
    int detailsH=titleH+fieldH*int(data.fields.size())+px(12)+(data.loss.empty()?0:px(32));
    int commandH=px(tall ? 52 : 40);
    int buttonW=px(128), statusW=0;
    for (const auto& o : data.orders) {
        buttonW=std::max(buttonW,grid(width(tr(o.name),14,true))+px(16));
        statusW=std::max(statusW,width(o.status,14));
    }
    bool stacked=buttonW+statusW+px(12)>r.w-2*pad;
    if (stacked) commandH=px(56);
    int ordersH=titleH+4*commandH+px(12);
    bool twoLines=std::ranges::any_of(data.recent,[&](const auto& entry) {
        return width(entry[1],14)+width(entry[2],14)+px(68)>r.w-2*pad;
    });
    listRow=px(twoLines ? 44 : tall ? 36 : 28);
    int listH=std::max(r.h-detailsH-ordersH,titleH+listRow*2+px(12));
    side.fit(r,detailsH+listH+ordersH);
    if (side.limit) clip.w-=px(8);
    r.y-=side.offset;
    auto details=r.row(detailsH);
    begin(details,panel);
    auto fields=details.inset(pad,0);
    auto identity=fields.row(titleH);
    label(identity,tr(Label::identity),15,sub);
    label(identity,data.identity,18,mint,true,right);
    if (!data.loss.empty()) {
        auto loss=fields.row(px(32));
        label(loss,tr(Label::last_seen),14,sub);
        label(loss,data.loss,15,red,true,right);
    }
    for (auto& [key,value] : data.fields) {
        Box field=fields.row(fieldH);
        label(field,tr(key),15,sub);
        label(field,value,15,fg,false,right);
    }

    auto recent=r.row(listH);
    begin(recent,deep);
    auto list=recent.inset(pad,0);
    auto title=list.row(titleH);
    label(title,tr(Label::transitions),16,fg,true);
    label(title,std::to_string(data.recent.size()),14,sub,false,right);
    list.h-=px(12);
    int rows=std::min(8,list.h/listRow);
    list.h=rows*listRow;
    widget(transitions,list);
    history.fit(list,int(data.recent.size())*listRow);
    history.offset-=history.offset%listRow;
    auto item=list;
    if (history.limit) item.end(px(12));
    for (int i=history.offset/listRow; i<int(data.recent.size()) && item.h>=listRow; ++i) {
        auto row=item.row(listRow);
        const auto& [step,action,detail]=data.recent[i];
        label(row.column(px(48)),step,14,dim);
        if (twoLines) {
            label(row.row(px(22)),action,14,sub);
            label(row,detail,14,fg);
        } else {
            label(row,action,14,sub);
            label(row,detail,14,fg,false,right);
        }
    }
    if (data.recent.empty()) label(list.row(listRow),tr(Label::none),14,dim);
    scrollbar(history);
    ring(transitions,history.viewport.inset(-px(4),-px(4)));

    auto orders=r.row(ordersH);
    begin(orders,panel);
    auto body=orders.inset(pad,0);
    label(body.row(titleH),tr(Label::commands),16,fg,true);
    int index=0;
    for (const auto& o : data.orders) {
        auto row=body.row(commandH);
        Box b=stacked ? row.row(px(32)) : row.column(buttonW).inset(0,px(tall ? 8 : 4));
        button(Id(attack+index++),b,tr(o.name),o.enabled);
        label(row,o.status,14,o.enabled ? mint : sub,false,stacked ? center : right);
    }
    if (side.limit) {
        auto strip=side.viewport;
        clip=window;
        begin(strip.end(px(8)),deep);
        scrollbar(side);
    }
}

void Screen::tooltip() {
    const auto& o=data.orders[hot-attack];
    auto b=control(hot).box;
    int font=width(tr(o.tip),15,true)+px(44)>inspector ? 14 : 15;
    int w=width(tr(o.tip),font,true)+px(24);
    int top=b.y>=px(52) ? b.y-px(44) : b.bottom()+px(8);
    Box box{side.viewport.right()-px(12)-w,top,w,px(36)};
    begin(box,0x0d151a);
    fill(box,sub,0,1);
    label(box,tr(o.tip),font,fg,true,center);
    tip=std::move(blocks.back());
    blocks.pop_back();
}
void Screen::dashboard(Box dock) {
    auto head=dock.row(px(52));
    begin(head,bar);
    auto row=head.inset(px(12),px(8));
    auto toggle=row.column(grid(width(tr(Label::statistics),18,true))+px(44));
    widget(statistics,toggle);
    if (held==statistics || keyHeld==statistics) fill(toggle,pressed,5);
    else if (hot==statistics) fill(toggle,hover,5);
    auto name=toggle;
    auto arrow=name.column(px(28));
    int sign=expanded ? 1 : -1;
    for (int i : {-1,1})
        line(arrow.cx(),arrow.cy()+sign*px(3),arrow.cx()+i*px(6),arrow.cy()-sign*px(3),mint);
    label(name,tr(Label::statistics),18,fg,true);
    ring(statistics,toggle);
    if (!expanded) return;

    int segment=px(tr.long_text ? 84 : 76);
    bool compact=row.w<segment*3+px(84);
    if (compact) segment=std::min(segment,(row.w-px(4))/3);
    bool cycle=segment<px(68);
    auto selector=row.end(cycle ? px(96) : segment*3);
    fill(selector,deep,5);
    if (!compact) {
        row.end(px(12));
        label(row,tr(Label::range),14,sub,false,right);
    }
    const Label options[]{Label::all,Label::last32,Label::last16};
    for (int i=0; i<3; ++i) {
        if (cycle && i!=period) continue;
        Box b=selector;
        if (!cycle) { b.x+=i*segment; b.w=segment; }
        bool active=i==period, over=hot==range && b.has(pointer.x,pointer.y);
        if (active || over) fill(b.inset(px(2),px(2)),(held==range && over) || keyHeld==range ?
            pressed : over ? hover : selected,4);
        label(b,tr(options[i]),14,active ? mint : sub,active,center);
    }
    ring(range,selector);

    bool tall=d.height>=px(900);
    int pad=px(tall ? 24 : 16);
    int legendW=2*pad+px(28);
    int maxLabel=0;
    for (auto series : trial::series) maxLabel=std::max(maxLabel,width(tr(series),14));
    legendW+=grid(maxLabel);
    int tableW=2*pad+px(tr.long_text ? 284 : 236);
    bool stack=dock.w<legendW+tableW+px(280);
    int height=stack ? std::max(px(300),dock.h) : dock.h;
    stats.fit(dock,stack ? 3*height : height);
    clip=dock;
    Box content=dock;
    content.y-=stats.offset;
    if (stats.limit) content.end(px(8));
    auto legend=stack ? content.row(height) : content.column(legendW);
    auto graph=stack ? content.row(height) : content.column(content.w-tableW);
    auto numbers=stack ? content.row(height) : content;

    begin(legend,panel);
    auto keys=legend.inset(pad,px(tall ? 12 : 8));
    label(keys.row(px(tall ? 36 : 28)),tr(Label::series),16,fg,true);
    int itemH=px(tall ? 32 : 24);
    for (int i=0; i<10; ++i) {
        Id id=Id(firstSeries+i);
        auto item=keys.row(itemH), target=item.inset(-px(8),0);
        widget(id,target);
        if (held==id || keyHeld==id) fill(target,pressed,4);
        else if (hot==id) fill(target,hover,4);
        auto mark=item.column(px(28));
        Box check{mark.x,mark.cy()-px(8),px(16),px(16)};
        fill(check,shown[i] ? palette[i] : 0x60747c,4,shown[i] ? 0 : 1);
        if (shown[i]) {
            int x=check.x, y=check.y;
            line(x+px(4),y+px(8),x+px(7),y+px(11),deep);
            line(x+px(7),y+px(11),x+px(12),y+px(5),deep);
        }
        label(item,tr(trial::series[i]),14,shown[i] ? fg : sub);
        ring(id,target);
    }
    widget(range,selector);
    rangeIndex=cycle ? -1 : segment;
    chart(graph);
    table(numbers);
    if (stats.limit) {
        auto strip=dock.end(px(8));
        begin(strip,deep);
        scrollbar(stats);
    }
}

void Screen::table(Box r) {
    begin(r,panel);
    bool tall=d.height>=px(900);
    int col=px(tr.long_text ? 76 : 56);
    auto body=r.inset(px(tall ? 24 : 16),px(tall ? 12 : 8));
    auto title=body.row(px(tall ? 36 : 28));
    label(title.end(col),tr(simant::Side::red),14,red,true,right);
    label(title.end(col),tr(simant::Side::black),14,mint,true,right);
    label(title,tr(Label::overview),16,fg,true);
    for (const auto& [key,values] : data.table) {
        if (tall && (key==Label::brood || key==Label::food)) body.row(px(12));
        auto row=body.row(px(tall ? 24 : 20));
        bool major=key==Label::adults || key==Label::brood || key==Label::food || key==Label::health;
        if (major) fill(row.inset(-px(8),0),bar,3);
        for (int i : {1,0}) label(row.end(col),std::to_string(values[i]),14,fg,major,right);
        if (!major) row.column(px(12));
        label(row,tr(key),14,major ? fg : sub,major);
    }
}

void Screen::chart(Box r) {
    begin(r,deep);
    auto samples=session.history();
    int total=int(samples.size());
    if (period) samples=samples.last(std::min(total,period==1 ? 32 : 16));
    bool tall=d.height>=px(900);
    auto area=r.inset(px(tall ? 24 : 16),px(tall ? 12 : 8));
    label(area.row(px(tall ? 36 : 28)),tr(Label::history),16,fg,true);
    if (samples.empty() || std::ranges::none_of(shown,[](bool b){return b;})) {
        label(area,tr(Label::none),15,dim,false,center);
        return;
    }
    int peak=1;
    for (int i=0; i<10; ++i)
        if (shown[i]) for (auto& sample : samples)
            peak=std::max(peak,value(sample,trial::series[i]));
    int tick=1;
    while (5*tick<peak) tick*=10;
    if (5*tick/5>=peak && tick>=10) tick/=5;
    else if (5*tick/2>=peak && tick>=10) tick/=2;
    int divisions=std::max(2,(peak+tick-1)/tick);
    int n=int(samples.size());
    auto plot=area;
    plot.column(grid(width(std::to_string(divisions*tick),13))+px(16));
    plot.end(px(16));
    plot.row(px(16));
    plot.h-=px(32);
    auto y=[&](int v){ return plot.bottom()-int(std::round(double(v)*plot.h/(divisions*tick))); };
    auto x=[&](int index){ return plot.x+index*plot.w/std::max(1,n-1); };
    for (int i=0; i<=divisions; ++i) {
        auto v=i*tick;
        fill({plot.x,y(v),plot.w,px(1)},i ? 0x2a373f : 0x53656e);
        label({area.x,y(v)-px(12),plot.x-area.x-px(12),px(24)},std::to_string(v),13,sub,false,right);
    }
    int ticks=std::min(n-1,plot.w/px(64));
    for (int i=0; i<=ticks; ++i) {
        int j=i*(n-1)/std::max(1,ticks);
        label({x(j)-px(24),plot.bottom()+px(4),px(48),px(24)},"#"+std::to_string(total-n+j+1),
              13,sub,false,center);
    }
    for (int i=0; i<10; ++i) if (shown[i]) {
        auto level=[&](int j){ return y(value(samples[j],trial::series[i])); };
        for (int j=1; j<n; ++j) line(x(j-1),level(j-1),x(j),level(j),palette[i]);
        int radius=px(3);
        fill({x(n-1)-radius,level(n-1)-radius,2*radius,2*radius},palette[i],3);
    }
}
} // namespace painter
