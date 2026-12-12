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
    const int split=std::clamp(screen.w*2/5,512,screen.w-px(744));
    const int k=std::min(split/512,(screen.h-px(164))/372);
    const int center=split/2;
    const int start=(screen.h-372*k-px(146))/2;
    box(screen,rgb(0x0d0b09));
    auto& logo=box({center-255*k,start,510*k,370*k});
    logo.magnification=k;
    auto& art=logo.picture.emplace(510,370);
    renderer.picture(art.canvas(),-1,-1,2000);
    renderer.picture(art.canvas(),-1,171,2001);
    const int links=start+372*k+px(26);
    button({center-px(187),links,px(182),px(36)},"Load a game     L",Panel::load,"L",view.panel==Panel::load);
    button({center+px(5),links,px(182),px(36)},"Field guide     G",Panel::guide,"G",view.panel==Panel::guide);
    button({center-px(187),links+px(44),px(118),px(36)},"Settings   S",Panel::settings,"S",view.panel==Panel::settings);
    button({center-px(59),links+px(44),px(118),px(36)},"Credits",Panel::credits,"C",view.panel==Panel::credits);
    button({center+px(69),links+px(44),px(118),px(36)},"Quit   Esc",Local::quit);
    label({0,links+px(98),split,px(22)},"By Justin McCormick & Will Wright   /   IBM version by Daniel Goldman",muted,13);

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
    const int bottom=screen.h-px(42);
    const int y=bottom-2*h-px(10);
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
    const int height=std::min(y-px(140),std::max(px(180),h*2));
    const Box card{x,y-px(74)-height,area,height};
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
    button({card.right()-px(170),card.cy()-px(23),px(150),px(46)},"Continue    Enter",FileAction{FileAction::load,0},"Return",true);
}
} // namespace play
