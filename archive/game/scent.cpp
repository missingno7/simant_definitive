#include "scent.hpp"

#include <algorithm>

namespace play {
namespace {
constexpr int directions[][2]={{0,-1},{1,0},{0,1},{-1,0}};
constexpr std::size_t at(int x,int y) { return static_cast<std::size_t>(128*y+x); }
constexpr bool valid(int x,int y) { return x>=0 && x<128 && y>=0 && y<64; }
}

Field::Field(const simant::Game& g,int scent) {
    constexpr std::array palette{rgb(0x8650ff),rgb(0xffda73),rgb(0xff373b),rgb(0xff921b),rgb(0xf146ff)};
    color=palette.at(static_cast<unsigned>(scent-1));
    for (int y=0;y<64;y+=2) for (int x=0;x<128;x+=2) {
        const auto c=simant::inspect_cell(g,1,simant::i16::wrap(x),simant::i16::wrap(y));
        const int strengths[]={c.black_home.raw(),c.black_trail.raw(),c.red_home.raw(),c.red_trail.raw(),c.alarm.raw()};
        const int n=strengths[scent-1];
        const Byte step=n<3 ? 0 : n<30 ? 1 : n<90 ? 2 : n<170 ? 3 : 4;
        for (int dy=0;dy<2;++dy) for (int dx=0;dx<2;++dx) levels[at(x+dx,y+dy)]=step;
    }
    std::vector<std::pair<int,int>> open;
    auto visit=[&](int x,int y) {
        if (!valid(x,y) || levels[at(x,y)] || outside[at(x,y)]) return;
        outside[at(x,y)]=true;
        open.emplace_back(x,y);
    };
    for (int x=0;x<128;++x) { visit(x,0); visit(x,63); }
    for (int y=0;y<64;++y) { visit(0,y); visit(127,y); }
    for (std::size_t i=0;i<open.size();++i) {
        const auto [x,y]=open[i];
        for (auto& dir:directions) visit(x+dir[0],y+dir[1]);
    }
}

bool Field::exterior(int x,int y) const { return !valid(x,y) || outside[at(x,y)]; }
int Field::level(int x,int y) const { return levels.at(at(x,y)); }

Pixel Field::tint(Pixel source,int x,int y) const {
    // Screen blend lifts the channels of the chosen hue without knocking
    // out the warm red channel in soil or dimming pale objects.
    constexpr int gain[]={0,48,100,155,214};
    const int strength=gain[level(x,y)];
    auto mix=[&](int a,int b){ return Byte(a+(255-a)*b*strength/65025); };
    return {mix(source.r,color.r),mix(source.g,color.g),mix(source.b,color.b),source.a};
}

void Field::paint(Image& image,int left,int top) const {
    auto pixel=[&](int x,int y)->Pixel& { return image.pixels[static_cast<std::size_t>(y*image.w+x)]; };
    for (int j=0;j<image.h;j+=16) for (int i=0;i<image.w;i+=16) {
        const int x=left+i/16, y=top+j/16;
        if (!level(x,y)) continue;
        for (int dy=0;dy<16;++dy) for (int dx=0;dx<16;++dx) {
            auto& p=pixel(i+dx,j+dy);
            p=tint(p,x,y);
        }
        for (auto& dir:directions) {
            const int dx=dir[0], dy=dir[1];
            if (!exterior(x+dx,y+dy)) continue;
            for (int k=2;k<16;k+=4)
                pixel(i+(dx ? dx>0 ? 15 : 0 : k),j+(dy ? dy>0 ? 15 : 0 : k))=rgb(0xf9edda);
        }
    }
}
} // namespace play
