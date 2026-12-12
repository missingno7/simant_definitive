#include "builder.hpp"

#include <cmath>

namespace play {
using namespace simant;
namespace {
using Triple = std::array<int,3>;
using Palette = std::array<Pixel,3>;

Triple values(const Array<u16,3>& v) {
    return {v[0].raw(),v[1].raw(),v[2].raw()};
}
int sum(Triple v) { return v[0]+v[1]+v[2]; }
int percent(Triple v, unsigned i) {
    return (v[i]*100+sum(v)/2)/std::max(1,sum(v));
}

Image triangle(Box b, Palette colors, Triple set, Triple now, int scale) {
    auto px=[&](int n){ return (n*scale+50)/100; };
    const int pad=px(12), width=b.w-1, height=b.h-1;
    Image image(b.w+2*pad,b.h+2*pad);
    Draw d(image.canvas());
    auto line=[&](int x,int y,int x1,int y1,Pixel ink,int size=1,bool dotted=false) {
        const int steps=std::max({1,std::abs(x1-x),std::abs(y1-y)});
        for (int i=0;i<=steps;++i) {
            if (dotted && i%px(5)>=px(2)) continue;
            const int a=pad+x+(x1-x)*i/steps, c=pad+y+(y1-y)*i/steps;
            d.rect({a-size/2,c-size/2,size,size},ink);
        }
    };
    for (int y=0;y<=height;++y) {
        const int inset=(height-y)*width/(height*2);
        for (int x=inset;x<=width-inset;++x) {
            const double a=1.-double(y)/height, c=double(x)/width-a/2;
            auto shade=[&](int base,int top,int left,int right) {
                return Byte(base*.48+.52*(a*top+(1-a-c)*left+c*right));
            };
            image.pixels[std::size_t((y+pad)*image.w+x+pad)]={
                shade(33,colors[0].r,colors[1].r,colors[2].r),
                shade(28,colors[0].g,colors[1].g,colors[2].g),
                shade(20,colors[0].b,colors[1].b,colors[2].b)};
        }
    }
    for (int i=1;i<=3;++i) {
        const auto color=i==3 ? bone : rgb(0xefe7d6,45);
        const int size=i==3 ? px(2) : 1;
        const int y=height*i/3, dx=width*i/6;
        line(width/2-dx,y,width/2+dx,y,color,size);
        line(dx,height-y,2*dx,height,color,size);
        line(width-dx,height-y,width-2*dx,height,color,size);
    }
    auto dot=[&](int x,int y,int r,Pixel ink,Pixel edge) {
        r=px(r);
        Box mark{pad+x-r,pad+y-r,r*2+1,r*2+1};
        d.rect(mark,ink,r);
        d.rect(mark,edge,r,px(2));
    };
    dot(width/2,0,5,colors[0],night);
    dot(0,height,5,colors[1],night);
    dot(width,height,5,colors[2],night);
    auto sx=[&](Triple v){return width*(v[0]+2*v[2])/(2*std::max(1,sum(v)));};
    auto sy=[&](Triple v){return height-height*v[0]/std::max(1,sum(v));};
    if (sum(now)) {
        line(sx(now),sy(now),sx(set),sy(set),bone,px(1),true);
        dot(sx(now),sy(now),7,night,bone);
    }
    dot(sx(set),sy(set),10,amber,night);
    dot(sx(set),sy(set),2,night,night);
    return image;
}
}

void Builder::allocation_card(Box card,AllocationKind kind) {
    const bool jobs=kind==AllocationKind::behavior;
    const auto status=allocation(g,kind);
    const auto details=allocation_details(g,kind);
    const auto weight=jobs ? K::behavior_weights : K::caste_weights;
    const auto set=values(view.preview && view.preview->kind==weight ? view.preview->weights : status.shares);
    const Triple now{details.counts[0].raw(),details.counts[1].raw(),details.counts[2].raw()};
    const Palette colors=jobs ? Palette{green,rgb(0xd09a45),rgb(0xe9a0a6)}
                              : Palette{rgb(0xc8a2f0),rgb(0xe9d9a6),rgb(0x8fa3b8)};
    const std::string names[]={"Forage","Dig","Nurse","Breeders","Workers","Soldiers"};
    const auto* words=names+(jobs ? 0 : 3);
    const auto mode=jobs ? K::behavior_automatic : K::caste_automatic;
    box(card,rgb(0x231e18),status.automatic ? rule : amber,6);
    const Box inner=card.inset(px(10));
    label({inner.x,inner.y,px(96),px(24)},jobs ? "BEHAVIOR" : "CASTE",bone,15,Face::bold,true);
    button({inner.right()-px(116),inner.y,px(50),px(24)},"Auto",Command{mode,1},{},status.automatic);
    button({inner.right()-px(66),inner.y,px(66),px(24)},"Manual",Command{mode,0},{},!status.automatic);
    label({inner.x,inner.y+px(27),inner.w,px(18)},jobs ? "What your ants do with their day." :
          "What the queen's eggs grow into.",muted,14,Face::regular,true);
    if (!jobs) label({inner.x,inner.y+px(45),inner.w,px(18)},"Breeders are needed for new queens.",muted,14,Face::regular,true);

    const int w=px(tight ? 148 : 166), h=px(tight ? 128 : 144);
    Box tri{inner.cx()-w/2,inner.y+px(69),w,h};
    out.triangles[jobs ? 0 : 1]=tri;
    auto& plot=box(tri.inset(-px(12)));
    plot.picture=triangle(tri,colors,set,now,out.scale);
    for (unsigned i=0;i<3;++i) {
        const int x=i==1 ? inner.x : inner.cx()+px(6);
        const int y=i==0 ? tri.y : tri.bottom()+px(6);
        const auto pc=std::to_string(percent(set,i))+"%";
        const std::string actual=sum(now) ? "now "+std::to_string(percent(now,i))+"%" : "No ants yet";
        if (tight) {
            const int left=i==0 ? inner.x : x;
            const int span=inner.w/2-px(6);
            label({left,y,span,px(18)},words[i]+" "+pc,colors[i],14,Face::bold,true);
            label({left,y+px(18),span,px(17)},actual,muted,13,Face::regular,true);
        } else {
            const int left=i==1 ? tri.x-px(158) : i==0 ? tri.cx()+px(62) : tri.right()+px(16);
            const int top=i==0 ? tri.y-px(5) : tri.bottom()-px(70);
            const int rows[]={3,5,1,8,2,6};
            sprite({left,top,px(32),px(32)},rows[i+(jobs ? 0 : 3)],jobs,false);
            label({left+px(38),top,px(102),px(32)},words[i],colors[i],16,Face::bold,true);
            label({left,top+px(33),px(132),px(25)},pc,bone,24,Face::bold,true);
            label({left,top+px(58),px(144),px(17)},sum(now) ? actual+"  /  "+std::to_string(now[i])+" ants" : actual,muted,13,Face::regular,true);
        }
        const auto v=values(details.presets[i]);
        const auto best=static_cast<unsigned>(std::max_element(v.begin(),v.end())-v.begin());
        std::string name=words[best];
        name[0]=static_cast<char>(name[0]-'A'+'a');
        const int share=percent(v,best);
        name=(share>=99 ? "All " : share==50 ? "Half " : share>50 ? "Mostly " : "More ")+name;
        const int span=(inner.w-px(8))/3;
        const Box preset{inner.x+static_cast<int>(i)*(span+px(4)),inner.bottom()-px(tight ? 56 : 43),span,px(tight ? 56 : 43)};
        const bool current=!status.automatic && status.preset.raw()==static_cast<int>(i);
        box(preset,preset.contains(view.mouse_x,view.mouse_y) ? raised : night,current ? amber : rule,4).action=
            Command{jobs ? K::behavior_preset : K::caste_preset,i16::wrap(i)};
        if (tight && type.width({px(13),Face::bold},name)>span-px(4)) {
            const auto space=name.find(' ');
            label({preset.x,preset.y+px(3),span,px(18)},name.substr(0,space),bone,13,Face::bold);
            label({preset.x,preset.y+px(20),span,px(18)},name.substr(space+1),bone,13,Face::bold);
        } else label({preset.x,preset.y,span,preset.h-px(14)},name,bone,14,Face::bold);
        int start=preset.x+px(5), acc=0;
        for (unsigned j=0;j<3;++j) {
            acc+=v[j];
            const int end=preset.x+px(5)+(span-px(10))*acc/std::max(1,sum(v));
            if (end>start) box({start,preset.bottom()-px(14),end-start,px(8)},colors[j],clear,1);
            start=end;
        }
    }
}

int Builder::colony_page(Box page) {
    const int x=page.x, w=page.w;
    int y=page.y;
    box({x,y+px(5),px(12),px(12)},amber,night,6);
    label({x+px(18),y,px(145),px(22)},"Set point  /  drag it",bone,14,Face::medium,true);
    box({x+px(166),y+px(5),px(12),px(12)},night,bone,6);
    label({x+px(184),y,px(250),px(22)},"What the ants are doing now",bone,14,Face::medium,true);
    y+=px(32);
    const int span=tight ? (w-px(10))/2 : w, h=px(tight ? 330 : 285);
    allocation_card({x,y,span,h},AllocationKind::behavior);
    if (!tight) y+=h+px(10);
    allocation_card({x+w-span,y,span,h},AllocationKind::caste);
    y+=h+px(9);
    const auto black=colony_status(g,Side::black), other=colony_status(g,Side::red);
    label({x,y,px(245),px(28)},"CENSUS  /  IN THIS PATCH",muted,14,Face::bold,true);
    label({x+w-px(198),y,px(105),px(28)},"Black  "+std::to_string(black.adults.raw()),bone,15,Face::bold);
    label({x+w-px(93),y,px(93),px(28)},"Red  "+std::to_string(other.adults.raw()),red,15,Face::bold);
    y+=px(30);
    auto census=[](const ColonyStatus& c) {
        return std::array<int,7>{c.census_brood.raw(),c.workers.raw(),c.soldiers.raw(),c.males.raw(),
                                 c.young_queens.raw(),c.queens.raw(),c.health.raw()};
    };
    const auto left=census(black), right=census(other);
    const int peak=std::max({1,*std::max_element(left.begin(),left.end()-1),*std::max_element(right.begin(),right.end()-1)});
    const char* names[]={"Brood","Workers","Soldiers","Males","New queens","Queens","Health, of 100"};
    const int rows[]={0,2,6,4,8,12};
    for (unsigned i=0;i<7;++i) {
        label({page.cx()-px(56),y,px(112),px(32)},names[i],left[i] || right[i] ? bone : dim);
        for (bool enemy : {false,true}) {
            if (i<6) sprite({enemy ? page.right()-px(32) : x,y,px(32),px(32)},rows[i],i==0 || i==5,enemy);
            const int n=enemy ? right[i] : left[i];
            const auto color=enemy ? red : bone;
            const int margin=px(i==6 ? 0 : 33);
            label({enemy ? page.right()-margin-px(44) : x+margin,y,px(44),px(32)},std::to_string(n),n ? color : dim,15,Face::bold);
            const int capacity=w/2-px(106)-margin;
            const int origin=enemy ? page.cx()+px(58) : page.cx()-px(58)-capacity;
            const int len=std::clamp(n*capacity/(i==6 ? 100 : peak),0,capacity);
            if (i==6) box({origin,y+px(11),capacity,px(10)},night,rule,2);
            if (len) box({enemy ? origin : origin+capacity-len,y+px(11),len,px(10)},color,clear,1);
        }
        y+=px(34);
    }
    return y;
}
} // namespace play
