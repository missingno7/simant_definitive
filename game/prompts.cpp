#include "builder.hpp"

#include <algorithm>

namespace play {
using namespace simant;
namespace {
using R=RequestKind;
std::string title(R kind) {
    switch (kind) {
    case R::death: return "Your ant has died";
    case R::rebirth: return "A new life";
    case R::lesson: return "SimAnt tutorial";
    case R::payoff: return "The house is yours";
    case R::relocate: return "Choose another black colony";
    case R::save_changes: return "Unsaved game";
    case R::retry: return "Try again?";
    case R::confirmation: return "Confirm your choice";
    case R::score: return "Your score";
    case R::player_help: return "Your ant";
    case R::select_cell: return "Choose a cell";
    default: throw Fault("Unexpected interruption");
    }
}

void picture(Builder& b,ContentRef ref,Box slot) {
    const auto id=static_cast<resources::SignedWord>(ref.key.raw());
    const auto& renderer=b.session.renderer();
    const auto& art=std::get<resources::Picture>(renderer.ui(2,id)).image;
    const int k=std::max(1,std::min(slot.w/art.width,slot.h/art.height));
    auto& image=b.box({slot.cx()-art.width*k/2,slot.cy()-art.height*k/2,art.width*k,art.height*k});
    image.magnification=k;
    renderer.picture(image.picture.emplace(art.width,art.height).canvas(),0,0,id);
}
}

void Builder::interruption(const Request& request) {
    const auto screen=out.screen;
    const int cx=screen.cx(),cy=screen.cy();
    if (request.kind==R::relocate) {
        // SpecialXfer is synchronous. Only offered patches are live and
        // Back returns to the map without submitting a reply.
        out.yard=true;
        const int k=std::max(1,std::min((screen.w-px(48))/513,(screen.h-px(238))/226));
        out.yard_art={cx-513*k/2,cy-113*k,513*k,226*k};
        const auto art=out.yard_art;
        label({0,art.y-px(88),screen.w,px(44)},title(request.kind),bone,26,Face::bold);
        label({0,art.y-px(44),screen.w,px(32)},request.content.text,amber,17,Face::bold);
        if (request.choices.empty()) throw Fault("Relocation has no available colonies");
        const int count=static_cast<int>(request.choices.size());
        const int selected=view.destination.value_or(count==1 ? 0 : -1);
        const int y=art.bottom()+px(10);
        box({cx-px(179),y+px(5),px(18),px(13)},blue,clear,3);
        label({cx-px(154),y,px(146),px(24)},"Previous patch",bone,15,Face::medium,true);
        box({cx+px(6),y+px(5),px(18),px(13)},amber,clear,3);
        label({cx+px(31),y,px(185),px(24)},"Surviving colony",bone,15,Face::medium,true);
        if (selected>=0) {
            const auto& cmd=request.choices.at(static_cast<std::size_t>(selected)).command;
            const auto patch=std::string(1,static_cast<char>('A'+cmd.value.raw()))+std::to_string(cmd.y.raw()+1);
            keyed({cx-px(185),y+px(36),px(178),px(38)},"Back to map",Local::back_to_map,"Escape");
            keyed({cx+px(7),y+px(36),px(178),px(38)},"Move to "+patch,cmd,"Return",true);
        } else {
            label({0,y+px(36),screen.w,px(38)},"Select a gold patch or press Tab to review a destination.",amber,16);
        }
        for (const auto& response:request.choices) {
            const auto& cmd=response.command;
            const int a=cmd.value.raw(),b=cmd.y.raw();
            const int left=art.x+(169+28*a-10*b)*k,top=art.y+(67+10*b)*k;
            for (int j=0;j<9*k;++j) {
                auto& row=box({left-j,top+j,25*k,1},amber);
                row.action=cmd;
            }
        }
        return;
    }
    // Keep the current patch visible through the scrim, including when a
    // synchronous picture is requested in the middle of a pass.
    const auto plane=logical_view(g).plane;
    if (!plane && !out.backdrop) {
        out.yard=true;
        const int k=std::max(1,std::min(screen.w/513,screen.h/226));
        out.yard_art={cx-513*k/2,cy-113*k,513*k,226*k};
    } else if (!out.backdrop) {
        const auto p=player_status(g);
        out.zoom=std::max({px(3),(screen.w+1023)/1024,(screen.h+1023)/1024});
        const int unit=16*out.zoom;
        out.left=std::clamp(cx-p.x.raw()*unit-unit/2,screen.w-(plane==1 ? 128 : 64)*unit,0);
        out.top_pixel=std::clamp(cy-p.y.raw()*unit-unit/2,screen.h-64*unit,0);
    }
    box(screen,rgb(0x100e0b,178));
    const bool map=request.kind==R::select_cell;
    const int w=px(request.kind==R::death ? 490 : 650),x=cx-w/2+px(26),span=w-px(52);
    // Lay out at zero first so the card hugs short captions and small art.
    const auto first=out.items.size();
    box({cx-w/2,0,w,0},panel,rule,10).shadow=px(16);
    int y=px(18);
    label({x,y,span,px(44)},title(request.kind),request.kind==R::death ? red : amber,26,Face::bold,true);
    y+=px(54);
    if (map) {
        const int cols=plane==1 ? 128 : 64;
        const int k=4;
        const Box grid{cx-cols*k/2,y,cols*k,64*k};
        auto& image=box(grid).picture.emplace(grid.w,grid.h);
        session.renderer().draw(image.canvas(),scene::map(g,plane,{0,0,0,0}),{render::Space::map,0,0,k});
        out.map=grid;
        out.map_choice=request.choice(Answer::cell).command;
        y+=grid.h+px(12);
    } else if (request.illustration.key) {
        const auto id=static_cast<resources::SignedWord>(request.illustration.key.raw());
        const auto& art=std::get<resources::Picture>(session.renderer().ui(2,id)).image;
        const int k=std::max(1,std::min(span/art.width,px(330)/art.height));
        picture(*this,request.illustration,{x,y,request.kind==R::death ? k*art.width : span,k*art.height});
        y+=k*art.height+px(16);
    }
    std::string text=request.content.text;
    if (request.kind==R::lesson) {
        const auto lesson=tutorial(g);
        if (lesson && lesson->number==56)
            text="You have finished the SimAnt tutorial. Explore the Guide for more strategies and keep playing!";
    }
    if (request.kind==R::death) {
        if (request.content.ref.topic==Topic::prompt) text.clear();
        if (!text.empty()) text+=" ";
        text+="You will take over another black ant if one is available.";
        const auto state=progress(g);
        if (state.mode==game_type::full && state.black_colonies>=2)
            text+=" If this colony is lost, choose another surviving colony.";
    }
    if (request.kind==R::save_changes)
        text=request.content.ref.key==128 ? "Save your game before quitting?" : "Save your game before loading another one?";
    if (!text.empty()) y=paragraph({x,y,span,0},text,17);
    const int bottom=y+px(24);
    int end=x+span;
    for (const auto& response:request.choices) {
        if (response.meaning==Answer::cell) continue;
        const int width=px(162);
        const bool proceed=response.meaning==Answer::proceed;
        const bool cancel=response.meaning==Answer::cancel ||
            (response.meaning==Answer::no && request.choices.size()==2);
        const Box slot{end-width,bottom,width,px(42)};
        if (proceed || response.meaning==Answer::save) keyed(slot,response.label,response.command,"Return",true);
        else if (cancel) keyed(slot,response.label,response.command,"Escape");
        else if (response.meaning==Answer::discard) {
            box(slot,rgb(0x401e17),red,4).action=response.command;
            label(slot,response.label,rgb(0xff9982),14,Face::bold);
        } else button(slot,response.label,response.command);
        end-=width+px(9);
    }
    const int height=bottom+px(68);
    out.items[first].box.h=height;
    const int shift=cy-height/2;
    for (auto i=first;i<out.items.size();++i) out.items[i].box.y+=shift;
    if (map) out.map.y+=shift;
}

void Builder::ambient() {
    const auto* request=session.ambient();
    if (!request) return;
    const bool milestone=request->kind==R::red_eliminated || request->kind==R::eviction;
    const int w=std::min(out.right_edge()-px(42),px(milestone || request->illustration.key ? 556 : 392));
    const auto& log=session.messages();
    const int x=px(14),y=out.world.y+px(14);
    const auto index=out.items.size();
    box({x,y,w,0},panel,amber,7).shadow=px(6);
    int start=x+px(14),minimum=px(52);
    if (request->illustration.key) {
        const auto id=static_cast<resources::SignedWord>(request->illustration.key.raw());
        const auto& source=std::get<resources::Picture>(session.renderer().ui(2,id)).image;
        const int width=std::max(px(88),int(source.width));
        minimum=std::max(px(92),int(source.height)+px(18));
        picture(*this,request->illustration,{start,y+px(9),width,minimum-px(18)});
        start+=width+px(12);
    }
    const int end=paragraph({start,y+px(11),x+w-start-px(14),0},request->content.text,milestone ? 18 : 15);
    auto& card=out.items[index];
    card.box.h=std::max(minimum,end-y+px(12));
    out.notice=card.box;
    auto match=std::find_if(log.rbegin(),log.rend(),[&](const auto& n){return n.content.text==request->content.text;});
    if (match!=log.rend()) card.action=Select{Select::show,static_cast<int>(log.rend()-match)-1};
}
} // namespace play
