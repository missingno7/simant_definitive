#include "builder.hpp"

#include <algorithm>

namespace play {
using namespace simant;

int Builder::credits(Box page) {
    const auto& rows=std::get<resources::Strings>(session.renderer().ui(4,1700)).strings;
    int y=page.y;
    bool heading=true;
    for (const auto& text:rows) {
        if (text.empty()) {
            y+=px(16);
            heading=true;
            continue;
        }
        label({page.x,y,page.w,px(25)},std::string(text.begin(),text.end()),
              heading ? amber : bone,16,heading ? Face::bold : Face::regular);
        heading=false;
        y+=px(25);
    }
    return y;
}

void Builder::title_screen() {
    const auto& renderer=session.renderer();
    const auto& files=session.archive.entries;
    const auto screen=out.screen;
    const int height_scale=(screen.h-px(164))/372;
    const int split=std::clamp(std::max(screen.w*2/5,512*height_scale),512,screen.w-px(744));
    const int k=std::min(split/512,height_scale);
    const int center=split/2;
    const int start=(screen.h-372*k-px(146))/2;
    box(screen,rgb(0x0d0b09));
    auto& logo=box({center-255*k,start,510*k,370*k});
    logo.magnification=k;
    auto& art=logo.picture.emplace(510,370);
    renderer.picture(art.canvas(),-1,-1,2000);
    renderer.picture(art.canvas(),-1,171,2001);
    const int links=start+372*k+px(26);
    const int link_width=std::clamp(split*2/3,px(374),px(648));
    const int gap=px(10),half=(link_width-gap)/2,third=(link_width-2*gap)/3;
    keyed({center-gap/2-half,links,half,px(36)},"Load a game",Panel::load,"L",view.panel==Panel::load);
    keyed({center+gap/2,links,half,px(36)},"Field guide",Panel::guide,"G",view.panel==Panel::guide);
    keyed({center-third/2-gap-third,links+px(44),third,px(36)},"Settings",Panel::settings,"S",view.panel==Panel::settings);
    keyed({center-third/2,links+px(44),third,px(36)},"Credits",Panel::credits,"C",view.panel==Panel::credits);
    keyed({center+third/2+gap,links+px(44),third,px(36)},"Quit",Local::quit,"Escape");
    label({0,links+px(98),split,px(22)},"By Justin McCormick & Will Wright    IBM version by Daniel Goldman",muted,13);

    // A terrain texture, independent of the simulation or any future opening position.
    const int zoom=std::max(3,px(3));
    const int cols=(screen.w-split+16*zoom-1)/(16*zoom);
    const int rows=(screen.h+16*zoom-1)/(16*zoom);
    auto& ground=box({split,0,screen.w-split,screen.h});
    ground.magnification=zoom;
    auto& pattern=ground.picture.emplace(cols*16,rows*16);
    scene::DrawList texture;
    for (int y=0;y<rows;++y) for (int x=0;x<cols;++x) {
        const int tile=(x*17+y*23+x*y)%16;
        texture.push_back({scene::Layer::terrain,{i16::wrap(x),i16::wrap(y)},
                           scene::Resource{"HCEGANT",9,10,i16::wrap(tile)}});
    }
    renderer.draw(pattern.canvas(),texture,{render::Space::edit});
    box(ground.box,rgb(0x0d0b09,165));
    if (view.panel!=Panel::closed) {
        const int w=px(652);
        out.dock={split+(screen.w-split-w)/2,px(30),w,screen.h-px(60)};
        panel_view();
        return;
    }
    const int area=std::min(screen.w-split-px(38),px(1100));
    const int x=split+(screen.w-split-area)/2;
    const int w=(area-px(10))/2;
    const int m=std::max(1,std::min(w/250,px(2)));
    const int h=std::max(63*m+px(22),px(94));
    const int height=px(170);
    const int above=files.empty() ? 0 : height+px(66);
    const int y=screen.cy()-h+(above+px(24))/2;
    auto section=[&](int top,std::string_view s) {
        label({x,top-px(32),area,px(24)},s,bone,15,Face::bold,true);
    };
    section(y,"SELECT A GAME");
    const char* keys[]={"T","Q","F","E"};
    const char* voice[]={"Learn how to play and win","Black vs. Red Colony",
                         "Black Colonies vs. Red Colonies","Do whatever you like!"};
    const char* detail[]={"56 lessons in six chapters","One patch, one red queen to kill",
                          "Take over the yard and house","No goal and no score"};
    const int crops[][2]={{6,26},{176,26},{102,95},{6,164}};
    for (const auto& choice:game_choices(g).choices) {
        if (choice.meaning!=Answer::new_game) continue;
        const int i=choice.command.value.raw();
        const Box card{x+i%2*(w+px(10)),y+i/2*(h+px(10)),w,h};
        const bool hot=card.contains(view.mouse_x,view.mouse_y);
        auto& control=box(card,hot ? raised : panel,hot ? amber : rule,6);
        control.action=FileAction{FileAction::start,i};
        control.key=keys[i];
        auto& picture=box({card.x+px(10),card.cy()-63*m/2,63*m,63*m});
        picture.magnification=m;
        renderer.picture(picture.picture.emplace(63,63).canvas(),-crops[i][0],-crops[i][1],2500);
        const int left=picture.box.right()+px(12), span=card.right()-left-px(10);
        label({left,card.cy()-px(34),span-px(30),px(25)},choice.label,bone,18,Face::bold,true);
        const Box key{card.right()-px(32),card.cy()-px(34),px(22),px(22)};
        box(key,night,rule,4);
        label(key,keys[i],bone,14,Face::bold);
        label({left,card.cy()-px(9),span,px(23)},voice[i],bone,16,Face::voice,true);
        label({left,card.cy()+px(16),span,px(21)},detail[i],muted,14,Face::regular,true);
    }
    if (files.empty()) return;
    const auto& entry=files.front();
    const Box card{x,y-px(66)-height,area,height};
    section(card.y,"CONTINUE");
    box(card,panel,rule,7);
    const int scale=std::min(area/365,(height-px(24))/64);
    const int left=x+px(20)+96*scale+px(18);
    if (entry.thumbnail) {
        auto& thumb=box({x+px(20),card.cy()-32*scale,96*scale,64*scale});
        thumb.picture=entry.thumbnail;
        thumb.magnification=scale;
    } else label({x,card.y,left-x,height},".ANT",muted,20,Face::bold);
    const int span=card.right()-left-px(190);
    label({left,card.cy()-px(62),span,px(30)},fit(type,{px(22),Face::bold},entry.name,span),bone,22,Face::bold,true);
    label({left,card.cy()-px(30),span,px(24)},fit(type,{px(15)},entry.description,span),bone,15,Face::medium,true);
    label({left,card.cy()-px(4),span,px(24)},entry.date,muted,14,Face::regular,true);
    label({left,card.cy()+px(30),span,px(30)},entry.score,bone,17,Face::voice,true);
    keyed({card.right()-px(170),card.cy()-px(23),px(150),px(46)},"Continue",FileAction{FileAction::load,0},"Return",true);
}
} // namespace play
