#include "builder.hpp"

#include <algorithm>

namespace play {
using namespace simant;

void Builder::inspect_card() {
    const auto& inspection=view.inspection.value();
    const auto& info=inspection.text;
    const int k=std::max(2,px(3));
    const auto cell=out.cell(inspection.x,inspection.y);
    out.pointed=cell;
    const int w_card=px(304),h_card=px(118);
    const int edge=out.overview.w ? out.overview.x : out.right_edge();
    const int x_card=std::clamp(cell.right()+px(12)+w_card<edge ? cell.right()+px(12) : cell.x-px(12)-w_card,
                                px(10),edge-px(10)-w_card);
    const int top=cell.y-h_card-px(10);
    const Box card{x_card,std::clamp(top>out.world.y ? top : cell.bottom()+px(10),
                                    out.world.y+px(10),out.world.bottom()-h_card-px(56)),w_card,h_card};
    out.inspection=card;
    box(card,panel,rule,7).shadow=px(7);
    auto& picture=box({card.x+px(12),card.cy()-8*k,16*k,16*k});
    picture.picture=inspection.tile;
    picture.magnification=k;
    const int x=card.x+px(74);
    const int w=card.right()-x-px(12);
    label({x,card.y+px(8),w-px(32),px(24)},info.identity.text,bone,17,Face::bold,true);
    button({card.right()-px(32),card.y+px(6),px(26),px(25)},"",Local::close_inspection,{},false,true,Icon::close);
    auto row=[&](int dy,std::string_view key,std::string_view value) {
        label({x,card.y+px(dy),px(80),px(20)},key,muted,14,Face::regular,true);
        label({x+px(84),card.y+px(dy),w-px(84),px(20)},value,bone,14,Face::medium,true);
    };
    if (info.activity) row(34,"Behavior",info.activity->text);
    row(56,"Carrying",info.load.text);
    label({x,card.y+px(82),w,px(24)},"Read about castes in the guide",blue,14,Face::medium,true).action=Select{Select::article,139};
}

void Builder::experiment() {
    const auto status=tools(g);
    const int active=status.tool.raw();
    const int mid=out.strip.cy();
    label({0,mid-px(14),px(64),px(28)},"TOOLS",blue,14,Face::bold);
    const char* names[]={"Inspect","Wall","Dig","Ant","Food","Scent","Kill","Return"};
    const char* hints[]={"Inspect an ant or its brood.","Draw walls or rocks. Shift clears them.",
        "Dig or fill. Shift reverses the tool.","Place a black or red ant.","Add food. Shift removes it.",
        "Paint a scent. Shift weakens it.","Remove ants.","Return to Quick Game and play your ant."};
    int left=px(66);
    const auto& renderer=session.renderer();
    for (int i=0;i<8;++i) {
        const auto key=std::to_string(i+1);
        const auto picture=static_cast<resources::SignedWord>(5100+i);
        const auto& source=std::get<resources::Picture>(renderer.ui(2,picture)).image;
        const int k=std::max(1,px(32)/std::max(source.width,source.height));
        const int w=px(tight ? 101 : 115);
        const Box slot{left,mid-px(22),w-px(4),px(44)};
        const auto color=i==active ? night : bone;
        const bool available=(i!=1 && i!=5) || logical_view(g).plane==1;
        const bool hover=slot.contains(view.mouse_x,view.mouse_y);
        const auto action=i==7 ? Command{K::experiment_leave} : Command{K::experiment_select_tool,i16::wrap(i)};
        auto& control=box(slot,i==active ? bone : hover ? raised : night,rule,5);
        control.padding=px(4);
        if (available) {
            control.action=action;
            control.key=key;
        }
        if (hover) {
            out.hint_key=key;
            out.hint=available ? hints[i] : "Switch to the surface to use this tool.";
        }
        auto& art=box({slot.x+px(5),mid-source.height*k/2,source.width*k,source.height*k});
        art.magnification=k;
        renderer.picture(art.picture.emplace(source.width,source.height).canvas(),0,0,picture);
        const int x=slot.x+px(40), span=slot.right()-x-px(5);
        label({x,mid-px(20),span,px(21)},names[i],available ? color : dim,14,Face::bold);
        keycap({x+span/2-px(10),mid+px(1),px(20),px(18)},key);
        left+=w;
    }
    colony(left+px(8));
    if (active<1 || active>6) return;
    const char* labels[][5]={{},{"Wall","Rock"},{"Dig","Fill"},{"Black","Red"},{"One","Scatter"},
        {"Black home","Black trail","Red home","Red trail","Alarm"},{"Scatter","One"}};
    const int n=active==5 ? 5 : 2;
    const int width=px(active==5 ? 102 : 90);
    const int x=px(118);
    const int y=out.world.bottom()-px(44);
    const auto id=i16::wrap(active);
    out.variants={x,y,px(10)+n*width,px(36)};
    box(out.variants,panel,rule,6);
    for (int i=0;i<n;++i) {
        Command choice{K::experiment_select_tool,id};
        choice.subtype=i16::wrap(i);
        const Box tab{x+px(5)+i*width,y+px(4),width-px(2),px(28)};
        button(tab,labels[active][i],choice,{},status.subtypes[id].raw()==i);
        if (tab.contains(view.mouse_x,view.mouse_y)) out.hint=hints[active];
    }
}
} // namespace play
