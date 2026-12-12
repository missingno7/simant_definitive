#include "panels.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace simant::app {
using namespace render;
namespace {

std::string bytes(const resources::Bytes& data) {
    std::string s(data.begin(), data.end());
    while (!s.empty() && s.back() == '\0') s.pop_back();
    return s;
}

const auto& strings(const Renderer& r, int id) {
    return std::get<resources::Strings>(r.ui(4, static_cast<short>(id))).strings;
}

std::string str(const Renderer& r, int id, int index) {
    return bytes(strings(r, id).at(static_cast<std::size_t>(index)));
}

std::string body(const Renderer& r, short id) {
    return bytes(std::get<resources::Text>(r.ui(10, id)).text);
}

constexpr int width = 536, height = 348, mid = width/2;
struct Layout {
    Panel& page;
    Canvas c;
    const Renderer& r;

    void label(int cx, int top, std::string_view text, int colour = 0) const {
        r.text(c, cx-r.width(text)/2, top, text, r.colour(colour));
    }
    void button(int x, int y, int w, std::string_view title, Choice choice) {
        const int h = 18;
        const bool focused = static_cast<int>(page.buttons.size()) == page.focus;
        page.buttons.push_back({x, y, w, h, choice});
        c.fill(x, y, w, h, r.colour(focused ? 1 : 13));
        c.fill(x+1, y+1, w-2, h-2, r.colour(focused ? 1 : 12));
        label(x+w/2, y+(h-r.height())/2, title,15);
    }
    void item(int x, int y, int w, std::string_view title, Command cmd) {
        button(x, y, w, title, {Page::play, cmd});
    }
    void picture(short id, int y, int cx = mid) const {
        const auto& img = std::get<resources::Picture>(r.ui(2, id)).image;
        r.picture(c, cx-img.width/2, y, id);
    }
    void proceed(Kind k = Kind::dialog_continue) {
        item(mid-88, 315, 176, str(r, 1010, 14), {k});
    }
    void content(const Game&, const Screen&);
};

Canvas panel_canvas(Panel& page, int w, int h) {
    page.pixels.resize(static_cast<std::size_t>(w)*static_cast<unsigned>(h));
    return {w,h,page.pixels};
}

// recon: PictureDialog, SpiderDialog (src/ui/scenario_dialogs.c)
// recon: YellowDialog, YellowHelp, LionDialog (src/ui/yellow_commands.c)
// recon: DrawSimPayoff (src/ui/intro_credits.c)
Canvas notice(Panel& page, const Game& g, const Renderer& r, int ticks) {
    const auto& p = page.wait;
    short id = p.bitmap.raw();
    if (page.page == Page::help) id = player_help_picture(g).raw();
    const resources::Image* img = nullptr;
    if (id) {
        try {
            img = &std::get<resources::Picture>(r.ui(2,id == 9111 ? 9110 : id)).image;
        } catch (const resources::Error&) {
            // GiveLesson(11) names a missing bitmap in the shipped databases.
            // gr_BitMapSize returns 1x1 and win_DrawBitMap draws nothing.
            if (id != 17014) throw;
        }
    }
    const bool animation = page.page == Page::help || p.prompt >= 0 || !p.strings;
    if (animation) {
        if (!img) throw Fault("WIN_ANIMATION_DIALOG requires a picture");
        const WindowArt art(r,26);
        const auto origin = art.box(1);
        const int left = origin.x, top = origin.y;
        auto c = panel_canvas(page,img->width+2*left,img->height+2*top);
        c.fill(0,0,c.width,c.height,art.colour(0));
        r.picture(c,left,top,id == 9111 ? 9110 : id);
        if (page.page == Page::picture && p.prompt >= 0) {
            const auto line = str(r,p.strings.raw(),p.prompt.raw());
            const auto prompt = art.box(2);
            const int y = prompt.y+(prompt.h-r.height(4))/2;
            c.fill(prompt.x,y,img->width,r.height(4),art.colour(2,true));
            r.text(c,(c.width-r.width(line,4))/2,y,line,art.colour(2),4);
        }
        if (id == 9111) r.picture(c,left+72,top+62,id);
        if (id == 9200 && ticks >= 10) {
            r.picture(c,left+38,top+39,9201);
            if (ticks >= 20) r.picture(c,left+38,top+52,static_cast<short>(9202+(ticks/10)%2));
        }
        if (id == 12000 && ticks >= 3) {
            constexpr short frames[] = {12001,12002,12003,12002};
            r.picture(c,left+46,top+77,frames[ticks/3%4]);
        }
        if (id == 16200 && ticks >= 10) {
            for (auto [dx,dy] : {std::pair{72,74}, {87,66}, {175,64}, {191,66}, {159,122}, {179,124}})
                r.picture(c,left+dx,top+dy,static_cast<short>(16210+(1+(ticks-10)/3)%3));
        }
        page.buttons.push_back({0,0,c.width,c.height,page.escape()});
        return c;
    }

    const WindowArt art(r,30);
    const auto& lines = strings(r,p.strings.raw());
    const int slot = art.win.objects.at(2).payload.at(0);
    const auto proceed = art.text(2);
    int maxw = 50;
    for (const auto& line : lines) maxw = std::max(maxw,r.width(bytes(line),4));
    maxw += 8;
    const int picture_h = id ? (img ? img->height : 1)+2 : 0;
    const int text_h = static_cast<int>(lines.size())*r.height(4);
    const int edge = art.win.objects.at(0).payload.at(0);
    // win_Recalc (src/window/object_geometry.c). Object 0 is relative to
    // PictureDialog's four arguments. The continue text is bottom anchored.
    const auto& frame = art.win.objects.at(0).layout;
    const auto& button = art.win.objects.at(2).layout;
    const int w = maxw+frame[2]-frame[0];
    const int h = picture_h+text_h+8+frame[3]-frame[1];
    auto c = panel_canvas(page,w,h);
    c.fill(0,0,w,h,art.colour(1,true));
    Box{0,0,w,h}.outline(c,art.colour(0),edge);
    const Box control{button[0],h+button[1],w+button[2]-button[0],button[3]-button[1]};
    const int bx = control.x+std::max(0,(control.w-r.width(proceed,slot))/2);
    const int by = control.y+(control.h-r.height(slot))/2;
    r.text(c,bx,by,proceed,art.colour(2),slot);
    page.buttons.push_back({control.x,control.y,control.w,control.h,page.escape()});
    if (img) r.picture(c,(maxw-img->width)/2-frame[0],-frame[1],id);
    int top = picture_h-frame[1];
    for (const auto& line : lines) {
        const auto s = bytes(line);
        r.text(c,(maxw-r.width(s,4))/2-frame[0],top,s,art.colour(1),4);
        top += r.height(4);
    }
    return c;
}

// recon: win_PrintTextInRect (src/window/pictures.c), win_PrintStyleTextInRect
// and win_GetStyleTextHeight (src/ui/info_cards.c). Punctuation breaks after
// a character, spaces and open brackets break before it.
struct Paragraph {
    std::string text;
    std::vector<resources::Run> runs;
    int plain, line_height;

    Paragraph(const Renderer& r, short id, bool styled)
        : text(body(r,id)), plain(styled ? 2 : 4), line_height(r.height(plain)) {
        if (!styled) return;
        line_height = std::max(line_height,r.height(5));
        if (id != 865) runs = std::get<resources::Style>(r.ui(21,id)).runs;
        // DisplayCard removes embedded control runs and relocates style offsets.
        for (auto pos = text.find('\0'); pos != text.npos; pos = text.find('\0')) {
            auto end = pos;
            while (end < text.size() && static_cast<unsigned char>(text[end]) < ' ') ++end;
            for (auto& run : runs)
                if (run.position >= end) run.position -= static_cast<unsigned>(end-pos);
            text.erase(pos,end-pos);
        }
    }

    int layout(const Renderer& r, int extent, int lines, auto emit) const {
        std::size_t pos = 0, style = 0;
        int line = 0;
        auto font = [&] { return !runs.empty() && runs.at(style).face == 256 ? 5 : plain; };
        while (pos < text.size() && line < lines) {
            std::size_t start = pos, brk = 0;
            int x = 0, w = 0;
            while (w < extent) {
                if (style+1 < runs.size() && runs[style+1].position <= pos) {
                    if (pos > start) emit(x,line*line_height,text.substr(start,pos-start),font(),w-x);
                    x = w;
                    ++style;
                    start = pos;
                }
                const char ch = text.at(pos);
                w += r.width(std::string_view(&ch,1),font());
                if (w < extent) {
                    if (ch == '\r' || ch == '\n') { brk = pos; break; }
                    if (std::string_view(" ([{").find(ch) != text.npos) brk = pos;
                    if (std::string_view("!),-.?]}").find(ch) != text.npos) brk = pos+1;
                }
                if (++pos == text.size()) { brk = pos; break; }
            }
            if (brk) pos = brk;
            if (pos > start) emit(x,line*line_height,text.substr(start,pos-start),font(),0);
            while (pos < text.size() && text[pos] == ' ') ++pos;
            if (pos < text.size() && (text[pos] == '\r' || text[pos] == '\n')) ++pos;
            ++line;
        }
        return line*line_height;
    }
};

std::string filename(int slot) {
    return std::string(1,static_cast<char>('A'+slot))+".ANT";
}

// recon: FileSelect, LoadGame, SaveGame (src/ui/save_load.c).
// Our eight fixed slots replace directory traversal, drive selection and
// editable names. Keep the name group's original collapse on load.
Canvas slots(Panel& page, const Renderer& r) {
    WindowArt art(r,22);
    const bool saving = page.page == Page::save;
    const int collapse = saving ? 0 : art.box(2).h;
    auto c = panel_canvas(page,art.box(0).w,art.box(0).h-collapse);
    c.fill(0,0,c.width,c.height,art.colour(0,true));
    Box{0,0,c.width,c.height}.outline(c,art.colour(0),art.win.objects.at(0).payload.at(0));
    art.title_bar(c,saving ? "Save Game" : "Load Game",0);
    if (page.focus >= 0 && page.focus < 16) page.slot = page.focus%8;
    const auto selected = filename(page.slot);
    if (saving) {
        art.frame_box(c,3);
        const auto b = art.box(4);
        r.text(c,b.x,b.y+(b.h-r.height(0))/2,selected,art.colour(4),0);
    }
    art.y -= collapse;
    art.label(c,6,saving ? str(r,1800,6) : selected,0);
    art.frame_box(c,7);
    const auto list = art.box(9);
    // win_draw_vertical_slider (src/window/lists_sliders.c). All eight
    // names fit so win_DrawElevator draws no thumb.
    const auto track = art.box(8);
    const auto& up = std::get<resources::Picture>(r.ui(2,109)).image;
    c.fill(track.x,track.y,track.w,track.h,art.colour(8,true));
    r.picture(c,track.x,track.y,109);
    r.picture(c,track.x,track.y+track.h-up.height,111);
    const int pitch = r.height(0);
    const auto& object = art.win.objects.at(9);
    const auto& colours = std::get<resources::WindowColors>(r.ui(0,129)).rows;
    for (int i = 0; i < 8; ++i) {
        const auto index = static_cast<std::size_t>(i);
        const Box row{list.x,list.y+i*pitch,list.w,pitch};
        const auto name = filename(i)+(page.occupied.at(index) ? "" : "    Empty");
        const auto& inks = colours.at(i == page.slot ? object.selected : object.normal);
        c.fill(row.x,row.y,row.w,row.h,r.colour(inks[2]));
        r.text(c,row.x+1,row.y,name,r.colour(inks[0]),0);
        page.bind(row,{Page::play,{saving ? Kind::save : Kind::load,i16::wrap(i)}});
    }
    const auto prompt = art.box(10);
    r.text(c,prompt.x+4,prompt.y,"Select Slot",art.colour(10),0);
    for (std::size_t i = 0; i < 8; ++i) {
        art.button(c,11+i,art.text(11+i).substr(0,1),static_cast<int>(i) == page.slot);
        page.bind(art.box(11+i),page.buttons.at(i).choice);
    }
    art.button(c,19,saving ? "SAVE" : "LOAD",page.focus == 16);
    page.bind(art.box(19),page.buttons.at(static_cast<std::size_t>(page.slot)).choice);
    art.button(c,20,art.text(20),page.focus == 17);
    page.bind(art.box(20),page.escape());
    return c;
}

// recon: ui_prompt_save_discard_cancel (src/startup/game_session.c)
Canvas decision(Panel& page, const Renderer& r) {
    const WindowArt art(r,33);
    auto c = panel_canvas(page,art.box(0).w,art.box(0).h);
    art.frame_box(c,0);
    const auto box = art.box(1);
    const Paragraph msg(r,page.quitting ? 128 : 130,false);
    msg.layout(r,box.w,box.h/msg.line_height,[&](int x,int y,const auto& line,int font,int) {
        r.text(c,box.x+x,box.y+y,line,art.colour(1),font);
    });
    for (std::size_t n : {4u,3u,5u}) {
        art.button(c,n,art.text(n),page.focus == static_cast<int>(page.buttons.size()));
        page.bind(art.box(n),{Page::play,{Kind::dialog_save_decision,i16::wrap(static_cast<int>(n)-3)}});
    }
    return c;
}

// recon: ui_show_alert, ui_choice_prompt (src/window/alerts.c),
// ui_draw_horizontal_button (src/window/menu_tracking.c)
Canvas alert(Panel& page, const Renderer& r, int available) {
    const bool overwrite = page.page == Page::overwrite;
    const auto msg = overwrite ? "OVERWRITE\n"+filename(page.slot) : page.message;
    const int cell = r.width(" ",0), row = r.height(0);
    const auto limit = static_cast<std::size_t>(std::max(10,available/cell-2));
    std::vector<std::string> lines;
    int cols = 8;
    for (std::size_t pos = 0; pos < msg.size();) {
        auto n = std::min({msg.find('\n',pos)-pos,limit,msg.size()-pos});
        lines.push_back(msg.substr(pos,n));
        cols = std::max(cols,static_cast<int>(n));
        pos += n;
        if (pos < msg.size() && msg[pos] == '\n') ++pos;
    }
    auto c = panel_canvas(page,(cols+2)*cell,(static_cast<int>(lines.size())+4)*row);
    c.fill(0,0,c.width,c.height,r.colour(15));
    const auto frame = r.colour(page.saved ? 9 : 4);
    Box{0,0,c.width,c.height}.outline(c,frame,4);
    if (overwrite) Box{0,0,c.width,c.height}.outline(c,r.colour(0));
    int y = row;
    for (const auto& line : lines) {
        r.text(c,(c.width-r.width(line,0))/2,y,line,r.colour(4),0);
        y += row;
    }
    auto button = [&](int x,std::string_view label,Command action) {
        const int w = r.width(label,0);
        const Box b{x-3,c.height-row*2-3,w+5,row+5};
        c.fill(b.x,b.y,b.w,b.h,r.colour(page.saved ? 11 : 12));
        b.outline(c,frame);
        r.text(c,x,b.y+3,label,frame,0);
        if (page.focus == static_cast<int>(page.buttons.size()) && overwrite)
            Box{b.x+2,b.y+2,b.w-4,b.h-4}.outline(c,r.colour(4));
        page.bind(b,{Page::play,action});
    };
    if (overwrite) {
        const int x = (cols-7)/2*cell+cell;
        // Keep No first for the application's conservative keyboard default.
        button(x+5*cell,"No",{Kind::dialog_choose,1});
        button(x,"Yes",{Kind::dialog_choose,0});
    } else button((c.width/2-4*cell)/cell*cell,"Continue",{Kind::dialog_continue});
    return c;
}

// recon: DrawCastePopUp (src/ui/scenario_dialogs.c)
Canvas population(Panel& page, const Renderer& r, const Game& g) {
    const WindowArt art(r,23);
    auto c = panel_canvas(page,art.box(0).w,art.box(0).h);
    art.frame_box(c,0);
    art.picture(c,1);
    const auto b = art.box(2);
    int digit = 0;
    for (char ch = '0'; ch <= '9'; ++ch) digit = std::max(digit,r.width(std::string_view(&ch,1)));
    const int left = digit*4+2, h = r.height(), gap = b.h-12*h+3;
    i16 peak = 1;
    for (i16 i = 1; i < 6; ++i)
        peak = std::max({peak,g.black.castes[i],g.red.castes[i]});
    int acc = 0, y = b.y;
    for (i16 i = 0; i < 6; ++i, y += 2*h+gap/5) {
        acc += gap%5;
        if (acc > 5) { ++y; acc -= 5; }
        if (i == 5) --y;
        auto bar = [&](std::size_t n,int top,i16 value) {
            const auto digits = std::to_string(value.raw());
            c.fill(b.x,top,r.width(digits),h,art.colour(n,true));
            r.text(c,b.x,top,digits,art.colour(n));
            const int length = (i32(value)*i16::wrap(b.w-left)/peak).raw();
            if (i) c.fill(b.x+left,top+1,length,h-3,art.colour(n));
        };
        bar(3,y,g.black.castes[i]);
        bar(4,y+h,g.red.castes[i]);
    }
    page.bind(art.box(0),page.escape());
    return c;
}

// recon: ScoreDialog (src/ui/scenario_dialogs.c), MagnifyMenu (src/ui/editor_menus.c)
Canvas details(Panel& page, const Renderer& r, const Game& g) {
    const bool inspect = page.page == Page::inspect;
    const WindowArt art(r,inspect ? 29 : 24);
    auto c = panel_canvas(page,art.box(0).w,art.box(0).h);
    art.frame_box(c,0);
    art.picture(c,1);
    auto field = [&](std::size_t n, const std::string& s, int font) {
        const auto b = art.box(n);
        const int h = r.height(font);
        const int top = b.y+(b.h-h)/2;
        c.fill(b.x,top,b.w,h,art.colour(n,true));
        r.text(c,b.x+std::max(0,(b.w-r.width(s,font))/2),top,s,art.colour(n),font);
    };
    if (inspect) {
        const auto& info = g.schedule.inspection;
        if (!info) throw Fault("WIN_MAGNIFY requires an occupied tile");
        field(2,str(r,info->list.raw(),info->index.raw()),2);
        if (info->mode) field(3,str(r,1102,info->mode->raw()),2);
        field(4,str(r,1103,info->load.raw()),2);
    } else {
        const auto data = score_dialog(g);
        for (std::size_t i = 0; i < 8; ++i) {
            auto s = std::to_string(data.components[i].raw())+"%";
            if (i < 4) {
                const auto b = art.box(2+i);
                const int font = art.win.objects.at(2+i).payload.at(0);
                r.text(c,b.x+b.w-4-r.width(s,font),b.y+(b.h-r.height(font))/2,s,art.colour(2+i),font);
            } else {
                if (g.type != game_type::full) s = str(r,1800,16);
                field(2+i,s,4);
            }
        }
        const bool exp = g.type == game_type::experimental;
        field(10,exp ? str(r,1800,17) : str(r,1800,13)+str(r,1001,g.type.raw())+str(r,1800,14),4);
        field(11,exp ? str(r,1800,18) : std::to_string(g.history.score.raw()),4);
        art.label(c,12,str(r,1010,14),art.win.objects.at(12).payload.at(0));
    }
    page.bind(art.box(0),page.escape());
    return c;
}

// recon: AboutDialog (src/ui/intro_credits.c). Scroll inside object 2
// using presentation ticks only. A click skips the initial logo wait.
Canvas credits(Panel& page, const Renderer& r, int ticks) {
    const WindowArt art(r,31);
    auto c = panel_canvas(page,art.box(0).w,art.box(0).h);
    art.frame_box(c,0);
    art.picture(c,1);
    const auto& list = strings(r,1700);
    const auto b = art.box(2);
    const int h = r.height(4), end = static_cast<int>(list.size())*h;
    int pos = ticks%(90+54+end)-90;
    if (page.offset) pos = ticks%(90+54+end);
    Choice click = page.escape();
    if (pos < 0 || pos >= end+54) {
        art.picture(c,2);
        if (!page.offset) click = {Page::play,{Kind::window_focus_step,1}};
    } else {
        pos = std::max(0,pos-54);
        std::vector<Pixel> pixels(static_cast<std::size_t>(b.w*b.h),art.colour(2,true));
        Canvas rect(b.w,b.h,pixels);
        for (int i = pos/h; i*h-pos < b.h && i*h < end; ++i) {
            const auto s = bytes(list.at(static_cast<std::size_t>(i)));
            r.text(rect,std::max(0,(b.w-r.width(s,4))/2),i*h-pos,s,art.colour(2),4);
        }
        scale(c,rect,1,b.x,b.y);
    }
    page.bind(art.box(0),click);
    return c;
}

// recon: win_PrintStyleTextInRect, ProcInfoEvent (src/ui/info_cards.c)
short glossary(std::string word) {
    struct Term { std::string_view word; short id; };
    constexpr Term terms[] = {
        {"HIGHLIGHTED",901},{"CHITIN",910},{"MAXILLAE",911},{"OCELLI",912},
        {"INFRABUCCAL",913},{"CROP",914},{"MIDGUT",915},{"TROPHALLAXIS",916},
        {"CASTE",917},{"LARVAE",918},{"PUPATE",919},{"CASTES",920},{"PUPAE",921},
        {"ECLOSE",922},{"CALLOWS",923},{"PHEROMONES",924},{"BROOD",925},
        {"HONEYDEW",926},{"APHIDS",927},{"BREEDERS",928},{"RECRUIT",929},
        {"FORAGE",963},{"FORAGING",964},{"QUEENCHAMBER",965},{"NURSERIES",966},{"EGGS",967}
    };
    word.erase(0,word.find_first_not_of(' '));
    for (auto& ch : word) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    for (const auto& [term,id] : terms) if (word == term) return id;
    return 0;
}

// recon: DisplayCard, ProcInfoEvent and PopUpInfoWindow (src/ui/info_cards.c)
Canvas card(Panel& page, const Renderer& r, const Game& g) {
    const WindowArt art(r,5);
    auto c = panel_canvas(page,art.box(0).w,art.box(0).h);
    const short id = page.page == Page::help ? 128 : g.view.info_card.raw();
    const auto& data = std::get<resources::Card>(r.ui(17,id));
    auto title = bytes(std::get<resources::CardTitle>(r.ui(19,id)).text);
    std::replace(title.begin(),title.end(),'_',' ');
    const auto close = art.frame(c,title,0);
    const auto area = art.box(2);
    // Clip even pictures with negative origins to OBJ_INFO_CONTENT.
    std::vector<Pixel> pixels(static_cast<std::size_t>(area.w*area.h),art.colour(2,true));
    Canvas view(area.w,area.h,pixels);
    auto draw_text = [&](const Paragraph& para,Box b,bool links) {
        para.layout(r,b.w,b.h/para.line_height,[&](int dx,int dy,const std::string& s,int font,int w) {
            const int x = b.x+1+dx, y = b.y+4+dy;
            view.fill(x,y,r.width(s,font),r.height(font),art.colour(2,true));
            r.text(view,x,y,s,art.colour(2),font);
            if (links && font == 5 && w > 1) {
                if (auto term = glossary(s))
                    page.bind({area.x+x,area.y+y,w-1,para.line_height},
                              {Page::play,{Kind::info_popup,i16::wrap(term)}});
            }
        });
    };
    for (const auto& chunk : data.chunks) {
        if (const auto* pic = std::get_if<resources::CardPicture>(&chunk.body)) {
            try {
                r.picture(view,pic->rect[1],pic->rect[0],pic->bitmap);
            } catch (const resources::Error&) {
                // win_DrawBitMap returns 0 for absent art. Only these references
                // are missing from the shipped HCEGANT and SHARED databases.
                const int n = pic->bitmap;
                if (n != 151 && (n < 161 || n > 169) && n != 171 && n != 211 && n != 212 &&
                    n != 430 && n != 570 && n != 860 && n != 875 && n != 877) throw;
            }
            for (const auto& link : pic->links) {
                const auto& a = link.rect;
                Command cmd{Kind::info_follow_link,i16::wrap(link.target)};
                if (link.target == 1) cmd.kind = Kind::info_back;
                if (link.target < 0) cmd = {Kind::info_popup,-i16::wrap(link.target)};
                page.bind({area.x+a[1],area.y+a[0],a[3]-a[1],a[2]-a[0]},{Page::play,cmd});
            }
        } else {
            const auto& t = std::get<resources::CardText>(chunk.body);
            const auto& a = t.rect;
            for (auto frame : t.frames)
                draw_text(Paragraph(r,static_cast<short>(frame),true),
                          {a[1],a[0],a[3]-a[1],a[2]-a[0]},true);
        }
    }
    page.bind(close,{Page::play,{Kind::window_close}});
    if (page.page == Page::popup) {
        auto source = page.anchor;
        if (!source) {
            for (const auto& b : page.buttons)
                if (b.choice.command.kind == Kind::info_popup && b.choice.command.value == page.popup) {
                    source = Box{b.x,b.y,b.w,b.h};
                    break;
                }
        }
        if (!source) throw Fault("missing info link for definition "+std::to_string(page.popup.raw()));
        const auto& a = *source;
        const Paragraph para(r,page.popup.raw(),true);
        const int w = area.w/2;
        const int h = para.layout(r,w,static_cast<int>(para.text.size()),[](auto&&...){})+5;
        const int x = std::clamp(a.x-area.x+a.w/2-w/2,4,area.w-w-4);
        const int below = a.y-area.y+a.h+4;
        const int top = h+below > area.h-10 ? a.y-area.y-4-h : below;
        const Box frame{x-4,std::max(0,std::min(top-4,area.h-h-8)),w+8,h+8};
        view.fill(frame.x,frame.y,frame.w,frame.h,art.colour(2,true));
        frame.outline(view,art.colour(2));
        draw_text(para,{x,top,w,h},false);
        page.buttons.clear();
        page.bind(art.box(0),page.escape());
    }
    scale(c,view,1,area.x,area.y);
    return c;
}

// recon: win_DrawHistoryWindow, ProcHistoryEvent, drawHistGraph (src/ui/history_window.c)
Canvas graph(Panel& page, const Game& g, const Renderer& r) {
    const WindowArt art(r,21);
    auto c = panel_canvas(page,art.box(0).w,art.box(0).h);
    const auto close = art.frame(c,art.text(1));
    art.picture(c,2);
    auto bind = [&](Box b, Command cmd) {
        page.buttons.push_back({b.x,b.y,b.w,b.h,{Page::play,cmd}});
    };
    for (i16 i = 0; i < 10; ++i) {
        const auto n = static_cast<std::size_t>(3+i.raw());
        bind(art.box(n),{Kind::history_toggle_series,i});
        if (g.history.shown[i]) art.invert(c,n);
    }
    bind(art.box(13),{Kind::help,0,0,Window::history});
    bind(close,{Kind::window_close});
    const auto plot = art.box(14);
    bind(plot,{Kind::history_inspect,63});
    c.fill(plot.x,plot.y,plot.w,plot.h,r.colour(0));
    constexpr std::array inks = {0x43,0x46,0x49,0x45};
    for (i16 slot = 0; slot < 4; ++slot) {
        const auto series = g.history.graphs[slot];
        if (series == -32768) continue;
        const auto data = history_plot(g,series,i16::wrap(plot.h-16));
        const int ink = inks.at(static_cast<std::size_t>(g.history.colors[series].raw()))&15;
        const int bottom = plot.y+plot.h-8;
        int x = plot.x, y = bottom-data.heights[0].raw();
        for (i16 j = 1; j < 64; ++j) {
            const int nx = plot.x+j.raw()*(plot.w-64)/64+slot.raw();
            const int ny = bottom-data.heights[j].raw();
            c.line(x,y,nx,ny,r.colour(ink));
            x = nx;
            y = ny;
        }
        const auto label = page.inspecting ? std::to_string(data.values[63].raw()) : str(r,1050,data.label.raw());
        const int top = y-r.height(3)/2;
        // font_PrintStr blits an opaque image with the selected background (0).
        c.fill(x,top,r.width(label,3),r.height(3),r.colour(0));
        r.text(c,x,top,label,r.colour(ink),3);
        Box{x-1,top-1,r.width(label,3)+2,r.height(3)+2}.outline(c,r.colour(ink));
    }
    if (page.page == Page::help) art.picture(c,15);
    return c;
}

void Layout::content(const Game& g, const Screen& screen) {
    auto title = [&](std::string_view s) { label(mid,13,s,15); };
    switch (page.page) {
    case Page::chooser: {
        title("SimAnt   /   Choose a game");
        const auto& objects = std::get<resources::Window>(r.ui(0,2)).objects;
        const auto& base = objects.at(1).bounds;
        picture(2500,46,182);
        constexpr std::size_t ids[] = {6,2,3,4,7,5};
        for (int i = 0; i < 6; ++i) {
            Choice choice;
            std::string name;
            if (i < 4) {
                name = str(r,1001,i);
                choice.command = {Kind::new_game,i16::wrap(static_cast<int>(i))};
            } else if (i == 4) {
                name = "Load game";
                choice.page = Page::load;
            } else {
                name = g.schedule.started && !g.schedule.end_chooser ? "Cancel" : "Quit";
                choice.command = {Kind::cancel_new_game};
            }
            button(362,75+34*i,148,name,choice);
        }
        for (std::size_t i = 0; i < 6; ++i) {
            const auto& a = objects.at(ids[i]).bounds;
            page.buttons.push_back({22+a[0]-base[0],46+a[1]-base[1],a[2]-a[0]+1,a[3]-a[1]+1,
                                    page.buttons.at(i).choice});
        }
        label(mid,316,"Click a picture or use the arrow keys and Enter.");
        break;
    }
    case Page::end: {
        const auto score = score_dialog(g);
        title(g.black_won ? "Victory" : "Defeat");
        picture(16100,66);
        label(mid,158,str(r,1001,g.type.raw()),15);
        label(mid,170,std::to_string(score.total.raw()),15);
        label(mid,220,str(r,1900,score.rating.raw()),15);
        proceed(Kind::end_game_continue);
        break;
    }
    case Page::minimap: {
        title("Select a location");
        const int w = g.view.plane == 1 ? 512 : 256;
        r.draw(c,scene::map(g,g.view.mode,screen.cells),{Space::map,mid-w/2,46,4});
        item(mid-130,315,120,"Map",{Kind::open_view,0,0,Window::map});
        item(mid+10,315,120,"Close",{Kind::dialog_continue});
        break;
    }
    default: throw Fault("missing panel layout");
    }
}
}  // namespace

std::string caption(const Game& g, const Renderer& r) {
    std::string text = "SimAnt Definitive";
    if (!g.schedule.started || g.schedule.end_chooser) return text;
    text += "   |   "+str(r,1001,g.type.raw());
    if (g.clocks.paused) text += "   |   Paused";
    if (g.type == game_type::experimental) {
        constexpr std::array names = {"Inspect","Wall","Dig","Ant","Food","Scent","Kill","Return to ant"};
        text += "   |   Tool - ";
        text += names.at(static_cast<std::size_t>(g.controls.experimental_tool.raw()));
    } else {
        text += "   |   Player health "+std::to_string(g.player.health.raw());
    }
    text += "   |   Black health "+std::to_string(g.black.health.raw());
    text += "   |   Red health "+std::to_string(g.red.health.raw());
    return text;
}

void Panel::draw(Screen& screen, const Game& g, const Renderer& r, int ticks) {
    buttons.clear();
    titles.clear();
    const int w = screen.width, h = screen.height;
    // The Population shortcut raises Map before requesting the popup.
    if (page == Page::population && g.schedule.windows.front() == Window::map)
        screen.draw(g,r,w,h);
    Canvas dest(w,h,screen.frame);
    const bool hint = page == Page::help;
    const bool history = page == Page::history || (hint && help == Window::history);
    const bool picture = page == Page::picture || (hint && help == Window::player_help);
    if (hint && !history && !picture && help != Window::info) {
        // DoWinHelp draws only on the target window. Use a separate presentation
        // so the active view's hit regions and camera survive dismissal.
        Screen annotated;
        annotated.draw(g,r,w,h,help);
        screen.frame.swap(annotated.frame);
        scale = 1;
        x = y = 0;
        buttons.push_back({0,0,w,h,escape()});
        return;
    }
    dest.fill(0,0,w,h,r.colour(14));
    if (page == Page::menu || page == Page::tools || page == Page::scents || page == Page::cheats)
        return draw_menu(screen,g,r);
    if (page != Page::chooser && page != Page::end && page != Page::minimap) {
        // A timed dialog may interrupt a pass before its next admitted redraw.
        // Reuse the last game image without asking for another set of actors.
        if (!screen.logical.empty()) {
            Canvas under(screen.logical_width,screen.logical_height,screen.logical);
            render::scale(dest,under,screen.zoom,(w-under.width*screen.zoom)/2,(h-under.height*screen.zoom)/2);
        }
        auto compose = [&]() -> Canvas {
            if (history) return graph(*this,g,r);
            if (picture) return notice(*this,g,r,ticks);
            switch (page) {
            case Page::info: case Page::popup: case Page::help: return card(*this,r,g);
            case Page::about: return credits(*this,r,ticks);
            case Page::score: case Page::inspect: return details(*this,r,g);
            case Page::population: return population(*this,r,g);
            case Page::decision: return decision(*this,r);
            case Page::save: case Page::load: return slots(*this,r);
            case Page::overwrite: case Page::message: return alert(*this,r,w/std::max(1,screen.zoom));
            default: throw Fault("missing dialog layout");
            }
        };
        auto canvas = compose();
        scale = view_zoom(w,h,g.view.plane <= 1 ? 128 : 64,g.schedule.open(Window::yard) || screen.large_map);
        scale = std::max(1,std::min({scale,w/canvas.width,h/canvas.height}));
        x = (w-canvas.width*scale)/2;
        y = (h-canvas.height*scale)/2;
        if (page == Page::population && screen.large_map) {
            // win_Recalc: WIN 23 object 0 is relative to WIN 1 object 4.
            const auto& d = WindowArt(r,23).win.objects.at(0).layout;
            const auto b = screen.map_strip;
            x = (b.x+b.w+d[2]+d[0])*scale;
            y = (b.y+d[3]+d[1])*scale;
        }
        if (page == Page::inspect && anchor) {
            x = (anchor->x+anchor->w)*scale;
            if (x+canvas.width*scale > w) x = (anchor->x-canvas.width)*scale;
            x = std::max(0,x);
            y = std::clamp((anchor->y-anchor->h)*scale,0,std::max(0,h-canvas.height*scale));
        }
        render::scale(dest,canvas,scale,x,y);
        if (hint) {
            buttons.clear();
            buttons.push_back({0,0,canvas.width,canvas.height,escape()});
        }
        return;
    }
    auto canvas = panel_canvas(*this,width,height);
    canvas.fill(0,0,width,height,r.colour(0));
    canvas.fill(1,1,width-2,height-2,r.colour(15));
    canvas.fill(3,3,width-6,30,r.colour(1));
    Layout{*this,canvas,r}.content(g,screen);
    scale = std::max(1,std::min(w/width,h/height));
    x = (w-width*scale)/2;
    y = (h-height*scale)/2;
    render::scale(dest,canvas,scale,x,y);
}

// tools/screens.py uses the last display copy. Opening a panel here must
// never send commands or additional audio to the running session.
void draw_panel_sample(std::string_view name, Screen& screen, Game& sample, const Renderer& r) {
    sample.input = nullptr;
    if (name == "context") {
        std::vector<Command> queue;
        screen.click(queue, screen.width/3, screen.height/3, true, true);
        if (!screen.menu) throw Fault("context menu needs an Edit tile");
        return screen.draw(sample, r, screen.width, screen.height);
    }
    Panel panel;
    constexpr std::pair<std::string_view, Page> pages[] = {
        {"menu",Page::menu}, {"options",Page::menu}, {"views",Page::menu},
        {"speed",Page::menu}, {"windows",Page::menu}, {"more",Page::menu},
        {"scents",Page::scents}, {"tools",Page::tools}, {"cheats",Page::cheats},
        {"about",Page::about}, {"credits",Page::about}, {"decision",Page::decision},
        {"overwrite",Page::overwrite}, {"save",Page::save}, {"load",Page::load},
        {"message",Page::message}, {"score",Page::score}, {"population",Page::population},
        {"minimap",Page::minimap}, {"history",Page::history}, {"history-late",Page::history}, {"info",Page::info},
        {"popup",Page::popup}, {"inspect",Page::inspect}
    };
    constexpr std::pair<std::string_view, Window> help[] = {
        {"help-player",Window::player_help}, {"help-edit",Window::edit}, {"help-map",Window::map},
        {"help-behavior",Window::behavior}, {"help-caste",Window::caste}, {"help-yard",Window::yard},
        {"help-history",Window::history}, {"help-info",Window::info}
    };
    for (auto [key, page] : pages) if (key == name) panel.page = page;
    for (auto [key, window] : help) if (key == name) {
        panel.page = Page::help;
        panel.help = window;
    }
    if (panel.page == Page::play) throw Fault("panel not found in run: " + std::string(name));
    if (name == "windows") panel.column = 1;
    if (name == "views") panel.column = 2;
    if (name == "options") panel.column = 3;
    if (name == "speed") panel.column = 4;
    if (name == "more") panel.column = 5;
    if (name == "credits") panel.offset = 1;
    if (name == "scents") panel.focus = sample.view.scent_layer.raw()+1;
    if (name == "tools") panel.focus = sample.controls.experimental_tool.raw();
    if (name == "message") panel.message = "Edit is the main view. Use Quit to leave the game.";
    if (name == "history-late") {
        apply_command(sample,{Kind::open_view,0,0,Window::history});
        for (int series : {0,1,2,4})
            apply_command(sample,{Kind::history_toggle_series,i16::wrap(series)});
    }
    if (name == "population") apply_command(sample,{Kind::open_view,0,0,Window::map});
    if (name == "score") apply_command(sample, {Kind::score});
    if (name == "info" || name == "popup") {
        apply_command(sample, {Kind::open_view, 0, 0, Window::info});
        if (name == "popup") {
            apply_command(sample, {Kind::info_follow_link, 130});
            panel.popup = 910; // glossary link on card 130
        }
    }
    if (name == "inspect") {
        const auto& ants = sample.surface.ants;
        for (i16 i = 0; i < ants.end; ++i) {
            if (!ants.type[i]) continue;
            apply_command(sample, {Kind::experiment_inspect, ants.x[i], ants.y[i]});
            if (sample.schedule.inspection) {
                // Centre the display copy on the inspected ant. The first
                // occupied tile can be outside the opening camera.
                apply_command(sample,{Kind::scroll,ants.x[i]-sample.view.origin[0]-sample.view.columns/2,
                                                   ants.y[i]-sample.view.origin[1]-sample.view.rows/2});
                screen.draw(sample,r,screen.width,screen.height);
                panel.anchor = Box{screen.left+(ants.x[i]-screen.cells.x).raw()*16,
                                   screen.top+(ants.y[i]-screen.cells.y).raw()*16,16,16};
                break;
            }
        }
    }
    panel.draw(screen, sample, r);
}

std::optional<int> Panel::hit(int px, int py) const {
    for (std::size_t i = 0; i < buttons.size(); ++i) {
        const auto& b = buttons[i];
        if (px >= x+b.x*scale && py >= y+b.y*scale && px < x+(b.x+b.w)*scale && py < y+(b.y+b.h)*scale)
            return static_cast<int>(i);
    }
    return {};
}

Command Panel::move(int direction) {
    int count = static_cast<int>(buttons.size());
    if (page == Page::chooser) count = 6;
    if (page == Page::save || page == Page::load) {
        // The letter buttons duplicate the list. Tab through each slot once.
        if (focus >= 8 && focus < 16) focus -= 8;
        if (focus >= 16) focus -= 8;
        focus = (focus+10+direction)%10;
        if (focus >= 8) focus += 8;
        return {Kind::window_focus_step,i16::wrap(direction)};
    }
    if (count) focus = (focus+count+direction)%count;
    return {Kind::window_focus_step,i16::wrap(direction)};
}

bool Panel::select_slot(int index) {
    if ((page != Page::save && page != Page::load) || index < 0 ||
        static_cast<std::size_t>(index) >= occupied.size()) return false;
    focus = slot = index;
    return true;
}

Choice Panel::selected() const {
    return buttons.at(static_cast<std::size_t>(focus)).choice;
}

Choice Panel::escape() const {
    switch (page) {
    case Page::chooser: return {Page::play,{Kind::cancel_new_game}};
    case Page::decision: return {Page::play,{Kind::dialog_save_decision,2}};
    case Page::overwrite: return {Page::play,{Kind::dialog_choose,1}};
    case Page::info: case Page::history: return {Page::play,{Kind::window_close}};
    case Page::tools:
    case Page::scents: case Page::cheats: return {Page::menu};
    case Page::menu: case Page::save: case Page::load: return {};
    case Page::end: return {Page::play,{Kind::end_game_continue}};
    default: return {Page::play,{Kind::dialog_continue}};
    }
}

}  // namespace simant::app
