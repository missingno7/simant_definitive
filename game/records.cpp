#include "builder.hpp"

#include <algorithm>
#include <cmath>

namespace play {
using namespace simant;
namespace {
constexpr const char* names[]={"Black population","Red population","Black food","Red food","Black health",
                               "Red health","Surface food","Ants eaten","Ants expired","Ants killed"};
constexpr Pixel colors[]={bone,red,blue,rgb(0xff9a70),bone,red,green,muted,amber,rgb(0xc8a2f0)};
constexpr int dash[]={0,0,6,6,2,2,0,0,6,2};
int sample(const HistorySeries& line,int i) {
    return line.samples[i16::wrap(64-line.count.raw()+i)].raw();
}
std::string grouped(int n) {
    auto s=std::to_string(n);
    for (int i=static_cast<int>(s.size())-3;i>0;i-=3) s.insert(static_cast<std::size_t>(i),",");
    return s;
}
}

int Layout::reading(int x,int y) const {
    if (samples && visible.contains(x,y))
        for (auto b:charts) if (b.contains(x,y))
            return ((x-b.x)*(samples-1)+b.w/2)/(b.w-1);
    return -1;
}

void Builder::chart(Box b,const std::vector<HistorySeries>& selected,bool health,int cross) {
    const int n=selected.front().count.raw(), x=b.x-px(48);
    auto match=[&](const HistorySeries& line){ return (line.unit==Unit::percent)==health; };
    int peak=health ? 100 : 2;
    for (const auto& line:selected) if (match(line))
        for (int i=0;i<n;++i) peak=std::max(peak,sample(line,i));
    if (peak%2) ++peak;
    const int pad=px(5);
    auto& plot=box(b.inset(-pad));
    auto& image=plot.picture.emplace(plot.box.w,plot.box.h);
    Draw d(image.canvas());
    for (int j=0;j<=4;++j) {
        const int yy=(b.h-1)*j/4;
        for (int k=0;k<b.w;k+=px(4)) d.rect({pad+k,pad+yy,px(1),px(1)},rule);
        if (j%2==0) label({x,b.y+yy-px(9),px(44),px(18)},std::to_string(peak*(4-j)/4)+(health ? "%" : ""),muted,13);
    }
    auto at=[&](int i){return pad+(n==1 ? b.w-1 : (b.w-1)*i/(n-1));};
    d.rect({at(cross),pad,px(1),b.h},muted);
    for (const auto& line:selected) if (match(line)) {
        const int id=static_cast<int>(line.series);
        const auto color=colors[id];
        auto height=[&](int i){return pad+(b.h-1)*(peak-std::clamp(sample(line,i),0,peak))/peak;};
        const int run=px(dash[id]);
        for (int i=1;i<n;++i) {
            const int x0=at(i-1), dx=at(i)-x0, y0=height(i-1), dy=height(i)-y0;
            const int length=std::max(dx,std::abs(dy));
            for (int j=0;j<length;++j) {
                const int xx=x0+dx*j/length, yy=y0+dy*j/length;
                if (!run || xx%(run+px(3))<run)
                    d.rect({xx-px(1),yy-px(1),px(2),px(2)},color);
            }
        }
        const Box dot{at(cross)-px(4),height(cross)-px(4),px(8),px(8)};
        d.rect(dot,night,px(4));
        d.rect(dot,color,px(4),px(2));
    }
}

int Builder::records_page(Box page) {
    const int x=page.x, w=page.w;
    int y=page.y;
    auto active=[&](int i){ return std::ranges::find(view.series,i)!=view.series.end(); };
    std::vector<HistorySeries> selected;
    const int n=history_series(g,Series::black_population).count.raw();
    out.samples=n;
    label({x,y,w,px(22)},n ? "HISTORY    LAST "+std::to_string(n)+" READINGS" : "HISTORY",muted,14,Face::bold,true);
    auto swatch=[&](int left,int top,int i) {
        const int run=px(dash[i] ? dash[i] : 20);
        for (int j=0;j<px(20);j+=run+px(3))
            box({left+j,top-px(1),std::min(run,px(20)-j),px(2)},colors[i]);
    };
    const int stride=(w+px(6))/3;
    y+=px(30);
    for (int i=0;i<10;++i) {
        auto line=history_series(g,static_cast<Series>(i));
        const int span=stride-px(6), left=x+i%3*stride;
        if (i && i%3==0) y+=px(32);
        const Box chip{left,y,span,px(26)};
        page_rows.push_back(chip);
        const auto color=active(i) ? bone : muted;
        box(chip,chip.contains(view.mouse_x,view.mouse_y+view.scroll) ? rgb(0x453c31) : active(i) ? raised : panel,rule,4).action=Select{Select::series,i};
        box({left+px(6),y+px(6),px(14),px(14)},active(i) ? bone : night,muted,2);
        if (active(i)) icon({left+px(6),y+px(4),px(14),px(18)},Icon::check,night);
        swatch(left+px(26),chip.cy(),i);
        label({left+px(51),y,span-px(58),chip.h},names[static_cast<int>(line.series)],color,14,Face::medium,true);
        if (active(i)) selected.push_back(std::move(line));
    }
    label({page.right()-px(112),page.y,px(112),px(22)},std::to_string(selected.size())+" of 4 shown",bone);
    y+=px(40);
    if (!n || selected.empty()) {
        label({x,y,w,px(52)},!n ? "Waiting for the first history reading." : "Choose up to four series above.",muted,17,Face::voice);
        y+=px(62);
    } else {
        const int cross=view.marker<0 ? (n-1)*3/4 : std::min(n-1,view.marker);
        for (bool health : {false,true}) {
            auto match=[&](const HistorySeries& line){ return (line.unit==Unit::percent)==health; };
            if (!std::ranges::any_of(selected,match)) continue;
            label({x,y,w,px(20)},health ? "HEALTH" : "ANTS AND FOOD",muted,14,Face::bold,true);
            y+=px(29);
            const Box b{x+px(48),y,w-px(56),px(110)};
            out.charts[health ? 1 : 0]=b;
            chart(b,selected,health,cross);
            y+=b.h+px(4);
            label({b.x,y,px(60),px(18)},"earlier",dim,13,Face::regular,true);
            label({b.right()-px(32),y,px(32),px(18)},"now",dim,13);
            y+=px(28);
        }
        const int height=px(90)+static_cast<int>(selected.size())*px(24);
        page_rows.push_back({x,y,w,px(75)});
        box({x,y,w,height},rgb(0x211c17),rule,6);
        label({x+px(14),y+px(8),px(210),px(20)},"AT THE MARKER",muted,14,Face::bold,true);
        const int back=n-cross-1;
        label({x+px(14),y+px(29),px(210),px(20)},back ? std::to_string(back)+(back==1 ? " reading ago" : " readings ago") : "Now",bone,14,Face::medium,true);
        for (int j=0;j<2;++j) label({page.right()-px(166-j*78),y+px(29),px(76),px(20)},j ? "now" : "then",muted);
        int row=y+px(51);
        for (const auto& line:selected) {
            page_rows.push_back({x,row,w,px(24)});
            swatch(x+px(14),row+px(12),static_cast<int>(line.series));
            label({x+px(42),row,px(270),px(24)},names[static_cast<int>(line.series)],bone,15,Face::medium,true);
            for (int j=0;j<2;++j)
                label({page.right()-px(166-j*78),row,px(76),px(24)},std::to_string(sample(line,j ? n-1 : cross))+
                      (line.unit==Unit::percent ? "%" : ""),j ? muted : bone,16,Face::bold);
            row+=px(24);
        }
        page_rows.push_back({x,row,w,height-(row-y)});
        label({x+px(14),row+px(5),w-px(28),px(22)},"Move the pointer over a chart to read another moment.",muted,14,Face::regular,true);
        y+=height+px(16);
    }
    return score_block({x,y,w,0});
}

int Builder::score_block(Box page) {
    const auto standing_now=standing(g);
    const auto& score=standing_now.score;
    const int x=page.x, w=page.w;
    int y=page.y;
    if (!standing_now.show_score) {
        label({x,y,w,px(36)},"Experimental games have no score.",muted,18,Face::voice,true);
        return y+px(36);
    }
    page_rows.push_back({x,y,w,px(60)});
    label({x,y,px(170),px(21)},"SCORE",muted,14,Face::bold,true);
    label({x+px(180),y,w-px(180),px(21)},out.title ? "RATING" : "RATING SO FAR",muted,14,Face::bold,true);
    label({x,y+px(22),px(170),px(38)},grouped(score.total.raw()),bone,34,Face::bold,true);
    label({x+px(180),y+px(22),w-px(180),px(38)},standing_now.rating.text,bone,24,Face::voice,true);
    y+=px(72);
    label({x,y,w,px(24)},"WHAT THE SCORE IS MADE OF",muted,14,Face::bold,true);
    label({page.right()-px(150),y,px(150),px(24)},"each part out of 100",muted);
    y+=px(33);
    const char* parts[]={"Colony health","Foraging","Brood survival","Black share of losses",
                         "Colonies started","Colonies held","Yard filled","House filled"};
    const int span=(w-px(24))/2;
    for (int j=0;j<2;++j) {
        const int left=x+j*(span+px(24));
        label({left,y,span,px(22)},j ? "UNIVERSE" : "COLONY",muted,14,Face::bold,true);
        for (int i=0;i<4;++i) {
            const int id=i+4*j, value=score.components[i16::wrap(id)].raw(), top=y+px(23+i*32);
            page_rows.push_back({left,top,span,px(27)});
            label({left,top,span-px(64),px(20)},parts[id],bone,14,Face::regular,true);
            label({left+span-px(64),top,px(64),px(20)},std::to_string(value),bone);
            box({left,top+px(22),span,px(5)},night,clear,2);
            const int length=span*std::clamp(value,0,100)/100;
            if (length) box({left,top+px(22),length,px(5)},bone,clear,2);
        }
    }
    return y+px(151);
}
void Builder::result_screen() {
    const auto state=progress(g);
    const bool victory=state.black_won;
    const bool full=state.mode==game_type::full;
    const auto& renderer=session.renderer();
    const auto picture=static_cast<resources::SignedWord>(victory ? 16200 : 9100);
    const auto& source=std::get<resources::Picture>(renderer.ui(2,picture)).image;
    const auto screen=out.screen;
    const int width=std::min(screen.w-px(68),px(1472));
    const int height=std::min(screen.h-px(50),px(664));
    const Box card{screen.cx()-width/2,screen.cy()-height/2,width,height};
    box(screen,night);
    box(card,panel,rule,10);
    const int w=std::min(px(744),width/2-px(28));
    const int x=card.right()-px(26)-w;
    const Box left{card.x+px(20),card.y+px(28),x-card.x-px(44),height-px(56)};
    const int k=std::max(1,std::min((left.w-px(18))/source.width,(left.h-px(130))/source.height));
    const int top=card.cy()-px(300)+px(14);
    box({left.x,top-px(14),left.w,source.height*k+px(116)},night,rule,6);
    auto& illustration=box({left.cx()-source.width*k/2,top,source.width*k,source.height*k});
    illustration.magnification=k;
    auto& art=illustration.picture.emplace(source.width,source.height);
    renderer.picture(art.canvas(),0,0,picture);
    if (full && victory) {
        const auto& sign=std::get<resources::Picture>(renderer.ui(2,1260)).image;
        renderer.picture(art.canvas(),source.width-sign.width-4,source.height-sign.height-4,1260);
    }
    const int caption_y=illustration.box.bottom()+px(18);
    // Keep each wrapped line centred on the art, including short defeats.
    const auto first=out.items.size();
    paragraph({left.x+px(28),caption_y,left.w-px(56),0},session.outcome().content.text,17);
    for (auto line=first;line<out.items.size();) {
        auto end=line+1;
        while (end<out.items.size() && out.items[end].box.y==out.items[line].box.y) ++end;
        const int offset=left.cx()-(out.items[line].box.x+out.items[end-1].box.right())/2;
        for (;line<end;++line) out.items[line].box.x+=offset;
    }
    int y=card.cy()-px(300);
    label({x,y,w,px(25)},state.name.text+(victory ? "    VICTORY" : "    DEFEAT"),
          victory ? amber : red,18,Face::bold,true);
    y=score_block({x,y+px(43),w,0})+px(22);
    const std::vector<HistorySeries> lines{
        history_series(g,Series::black_population),
        history_series(g,full ? Series::black_expired : Series::red_population),
        history_series(g,Series::black_eaten)};
    const int n=lines.front().count.raw();
    if (n) {
        label({x,y,w,px(22)},"HISTORY    LAST "+std::to_string(n)+" READINGS",muted,14,Face::bold,true);
        chart({x+px(48),y+px(37),w-px(56),px(100)},lines,false,n-1);
        for (int i=0;i<3;++i) {
            const int id=static_cast<int>(lines[static_cast<std::size_t>(i)].series);
            const int start=x+i*w/3;
            const int run=px(dash[id] ? dash[id] : 20);
            for (int j=0;j<px(20);j+=run+px(3))
                box({start+j,y+px(162),std::min(run,px(20)-j),px(2)},colors[id]);
            label({start+px(27),y+px(151),w/3-px(28),px(24)},names[id],colors[id],14,Face::medium,true);
        }
    } else label({x,y,w,px(40)},"No history readings in this patch.",muted,16,Face::voice,true);
    y=card.cy()+px(254);
    keyed({x,y,px(192),px(42)},"Play again",Local::again,"Return",true);
    keyed({x+px(204),y,px(236),px(42)},"Choose another game",Local::choose,"Escape");
}
} // namespace play
