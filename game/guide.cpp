#include "builder.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace play {
using namespace simant;
namespace {
std::string plain(std::string_view text) {
    std::string result(text);
    for (auto& c:result) if (static_cast<unsigned char>(c)<32) c=' ';
    return result;
}
std::string term(const std::string& text) {
    const auto split=text.find(" - ");
    if (split!=text.npos && split<30) return text.substr(0,split);
    const auto end=text.rfind(' ',32);
    return text.substr(0,end)+"...";
}
}

// Wrap by measured glyph advances. Links use the rendered word as the hit
// area, including every occurrence of a highlighted word on this card.
int Builder::paragraph(Box b,std::string_view text,int size,const Information* card) {
    const Font font{px(size),Face::regular};
    const int height=px(size+7), space=type.width(font," ");
    std::istringstream input(plain(text));
    std::string word;
    int x=b.x, y=b.y;
    while (input>>word) {
        const int width=type.width(font,word);
        if (x>b.x && x+width>b.right()) { x=b.x; y+=height; }
        int definition=0;
        if (card) {
            const auto stop=word.find_last_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ");
            auto link=glossary_link(word.substr(0,stop+1));
            if (link && std::ranges::any_of(card->links,[&](const ArticleLink& l) {
                return l.definition && l.command.value==link->value;
            })) definition=link->value.raw();
        }
        const Box slot{x,y,std::min(b.w,width),height};
        if (definition && view.definition==definition) box(slot,blue,clear,2);
        auto& item=label(slot,word,definition ? view.definition==definition ? night : blue : bone,size,Face::regular);
        if (definition) {
            item.action=Select{Select::definition,definition};
            box({x,y+height-px(3),slot.w,px(1)},blue);
        }
        x+=width+space;
    }
    return y+height;
}

int Builder::glossary_popup(Box area) {
    const auto& text=session.glossary().at(view.definition);
    const auto first=out.items.size();
    box(area,night,blue,6);
    button({area.right()-px(78),area.y+px(8),px(68),px(26)},"Dismiss",Select{Select::definition,0});
    const int end=paragraph({area.x+px(12),area.y+px(10),area.w-px(102),0},text,15);
    const int h=std::max(px(46),end-area.y+px(12));
    out.items[first].box.h=h;
    for (auto i=first;i<out.items.size();++i) out.items[i].box.y+=area.h-h-px(8);
    return h+px(16);
}

int Builder::guide_page(Box page) {
    const auto& cards=session.cards();
    const int x=page.x, w=page.w;
    int y=page.y;
    auto heading=[&](std::string_view text) {
        label({x,y,w,px(40)},text,bone,29,Face::bold,true);
        y+=px(52);
    };
    auto links=[&](const std::vector<std::pair<std::string,Select>>& entries,int columns) {
        const int span=(w+px(8))/columns;
        int column=0;
        for (const auto& [title,action]:entries) {
            const bool missing=action.kind==Select::article && !cards.contains(i16::wrap(action.value));
            button({x+column*span,y,span-px(8),px(34)},title,action,{},false,!missing);
            if (++column==columns) { column=0; y+=px(42); }
        }
        if (column) y+=px(42);
    };
    std::vector<std::pair<std::string,Select>> entries;
    if (!view.article) {
        heading("Glossary");
        for (const auto& [id,text]:session.glossary()) entries.push_back({term(text),{Select::definition,id}});
        std::ranges::sort(entries,{},[](const auto& e){return e.first;});
        links(entries,2);
        return y;
    }
    const auto& card=cards.at(i16::wrap(view.article));
    if (view.article==128) {
        heading("Contents");
        for (const auto& link:card.links) if (link.command.kind==K::info_follow_link)
            entries.push_back({link.label,{Select::article,link.command.value.raw()}});
        links(entries,2);
        y+=px(12);
        label({x,y,w,px(22)},"ALL ARTICLES",muted,14,Face::bold,true);
        y+=px(30);
        entries.clear();
        for (const auto& [id,article]:cards) if (!article.paragraphs.empty() || article.illustrations.size()>1)
            if (id!=128) entries.push_back({article.title.text,{Select::article,id.raw()}});
        std::ranges::sort(entries,{},[](const auto& e){return e.first;});
        links(entries,2);
        return y;
    }
    heading(card.title.text);
    // The top/back bar and the caste navigation chart are replaced by native links.
    const auto& renderer=session.renderer();
    int largest=0;
    resources::SignedWord picture{};
    for (const auto& ref:card.illustrations) {
        if (ref.key==21004 || ref.key==400) continue;
        const auto id=static_cast<resources::SignedWord>(ref.key.raw());
        const resources::Picture* art=nullptr;
        try {
            art=&std::get<resources::Picture>(renderer.ui(2,id));
        } catch (const resources::Error& error) {
            label({x,y,w,px(24)},std::string("Missing illustration  /  ")+error.what(),muted,13,Face::regular,true);
            y+=px(28);
            continue;
        }
        const auto& im=art->image;
        if (im.width*im.height>largest) {
            largest=im.width*im.height;
            picture=id;
        }
    }
    if (largest) {
        const auto& source=std::get<resources::Picture>(renderer.ui(2,picture)).image;
        const int k=std::max(1,std::min((w-px(24))/source.width,px(tight ? 190 : 254)/source.height));
        const int h=source.height*k+px(20);
        box({x,y,w,h},rgb(0xf4eddf),clear,5);
        auto& plate=box({page.cx()-source.width*k/2,y+px(10),source.width*k,source.height*k});
        plate.magnification=k;
        renderer.picture(plate.picture.emplace(source.width,source.height).canvas(),0,0,picture);
        y+=h+px(13);
    }
    if (view.article==174) {
        y=paragraph({x,y,w,0},"Home finds your ant. F1, F2 and F3 switch planes. F4 opens the Yard in a Full Game. "
            "Use the arrow keys to scroll and the wheel to zoom. Right-click to keep the pointer menu open. "
            "Press 1 or 2 to recruit five or ten ants, Shift 2 for all. Press 3 or 4 to release half or all. "
            "A toggles alarm scent. X exchanges lives. Tab opens Colony, R Records, L Messages and G the Guide. P pauses.",16)+px(12);
    } else for (const auto& p:card.paragraphs)
        y=paragraph({x,y,w,0},p.text,16,&card)+px(12);
    if (!out.title && (view.article==139 || view.article==146)) {
        const bool jobs=view.article==146;
        const auto status=colony_status(g,Side::black);
        const auto counts=allocation_details(g,AllocationKind::behavior).counts;
        const char* names[]={"Workers","Soldiers","Males","New queens","Queens","Forage","Dig","Nurse"};
        const int values[]={status.workers.raw(),status.soldiers.raw(),status.males.raw(),status.young_queens.raw(),
                            status.queens.raw(),counts[0].raw(),counts[1].raw(),counts[2].raw()};
        box({x,y,w,px(88)},night,rule,5);
        label({x+px(12),y+px(6),w-px(24),px(20)},"IN YOUR COLONY NOW",muted,14,Face::bold,true);
        const int span=w/(jobs ? 3 : 5);
        for (int i=0;i<(jobs ? 3 : 5);++i) {
            const int j=i+(jobs ? 5 : 0);
            label({x+i*span,y+px(28),span,px(29)},std::to_string(values[j]),bone,24,Face::bold);
            label({x+i*span,y+px(58),span,px(21)},names[j],muted);
        }
        y+=px(100);
    }
    for (const auto& link:card.links) {
        const int id=link.command.value.raw();
        if (link.command.kind==K::info_follow_link && id!=128)
            entries.push_back({link.label,{Select::article,id}});
        if (link.definition && !std::ranges::any_of(entries,[&](const auto& e){
                return e.second.kind==Select::definition && e.second.value==id;
            })) entries.push_back({term(link.definition->text),{Select::definition,id}});
    }
    if (!entries.empty()) {
        label({x,y,w,px(24)},"READ NEXT  /  DEFINITIONS",muted,14,Face::bold,true);
        y+=px(30);
        links(entries,2);
    }
    return y;
}
} // namespace play
