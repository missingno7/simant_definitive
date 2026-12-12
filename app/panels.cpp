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

std::string menu(const Renderer& r, std::size_t column, std::size_t row) {
    const auto& m = std::get<resources::Menu>(r.ui(6, 0));
    return bytes(m.items.at(column).strings.at(row));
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
    void paragraph(std::string text, int top) const {
        std::string line;
        for (auto& ch : text) if (ch == '\r' || ch == '\0' || ch == '\n') ch = ' ';
        for (std::size_t pos = 0; pos < text.size();) {
            const auto end = text.find(' ',pos);
            const auto word = text.substr(pos,end-pos);
            if (!line.empty() && r.width(line)+r.width(word)+r.width(" ") > width-64) {
                label(mid,top,line);
                line.clear();
                top += r.height()+5;
            }
            if (!line.empty()) line += ' ';
            line += word;
            if (end == text.npos) break;
            pos = end+1;
        }
        label(mid,top,line);
    }
    void button(int x, int y, int w, std::string_view title, Choice choice, bool active = false) {
        const int h = 18;
        const bool focused = static_cast<int>(page.buttons.size()) == page.focus;
        page.buttons.push_back({x, y, w, h, choice});
        c.fill(x, y, w, h, r.colour(focused ? 1 : 13));
        c.fill(x+1, y+1, w-2, h-2, r.colour(focused ? 1 : active ? 7 : 12));
        label(x+w/2, y+(h-r.height())/2, title,15);
    }
    void item(int x, int y, int w, std::string_view title, Command cmd, bool active = false) {
        button(x, y, w, title, {Page::play, cmd}, active);
    }
    void picture(short id, int y, int cx = mid) const {
        const auto& img = std::get<resources::Picture>(r.ui(2, id)).image;
        r.picture(c, cx-img.width/2, y, id);
    }
    void proceed(Kind k = Kind::dialog_continue) {
        item(mid-88, 315, 176, str(r, 1010, 14), {k});
    }
    void back() {
        button(mid-55, 315, 110, "Back", page.escape());
    }
    void card(const Game&);
    void commands(const Game&);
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

void Layout::commands(const Game& g) {
    const auto& o = g.controls;
    int n = 0;
    auto option = [&](std::string name, Choice choice, bool active = false) {
        const int rows = page.page == Page::cheats ? 10 : 9;
        int columns = 2;
        if (page.page == Page::menu || page.page == Page::cheats) columns = 3;
        if (page.page == Page::options) columns = 1;
        const int pitch = 510/columns;
        button(16+(n/rows)*pitch,53+(n%rows)*24,pitch-6,name,choice,active);
        ++n;
    };
    auto cmd = [&](std::string name, Command action, bool active = false) {
        option(std::move(name), {Page::play, action}, active);
    };
    switch (page.page) {
    case Page::menu:
        cmd(menu(r,0,2), {Kind::new_game});
        option(menu(r,0,3), {Page::load});
        option(menu(r,0,4)+" / Save as", {Page::save});
        option("Options", {Page::options});
        option("Cheats", {Page::cheats});
        cmd(menu(r,0,0), {Kind::about});
        option(menu(r,0,7), {Page::quit});
        n = 9;
        for (auto w : {Window::edit, Window::map, Window::behavior, Window::caste, Window::history, Window::info})
            cmd(menu(r,1,static_cast<std::size_t>(n-9)), {Kind::open_view, 0, 0, w}, g.schedule.windows.front()==w);
        cmd("Score", {Kind::score});
        cmd("Population", {Kind::population});
        cmd("Mini map", {Kind::minimap});
        option("View & focus", {Page::views});
        option("Scents & traces", {Page::scents});
        if (g.type == game_type::experimental) option("Experimental tools", {Page::tools});
        if (g.type == game_type::quick) cmd("Enter Experimental", {Kind::experiment_enter});
        cmd("Help for this view", {Kind::help, 0, 0, g.schedule.windows.front()});
        cmd("Player help", {Kind::help, 0, 0, Window::player_help});
        cmd("Swap Edit / Map", {Kind::switch_primary});
        cmd("Lower panel", {Kind::window_lower});
        cmd("Focus Edit", {Kind::window_focus_or_dismiss, 0, 0, Window::edit});
        cmd("Close panel", {Kind::window_close});
        break;
    case Page::views:
        for (i16 i = 0; i < 4; ++i) cmd(str(r,1000,9+i.raw()), {Kind::yard_mode,i});
        cmd("Return to patch", {Kind::return_patch});
        cmd("Mating flight", {Kind::yard_mating_flight});
        n = 9;
        for (i16 i = 1; i < 4; ++i) cmd(str(r,1000,i.raw()), {Kind::plane,i});
        cmd("Find player", {Kind::focus_player});
        cmd("Find spider", {Kind::focus_spider});
        cmd("Find black queen", {Kind::focus_black_queen});
        cmd("Find red queen", {Kind::focus_red_queen});
        break;
    case Page::scents:
        cmd("Edit  /  No scent", {Kind::edit_scent,-1}, g.view.scent_layer == -1);
        for (i16 i = 0; i < 5; ++i) {
            const i16 layer = (i+1)%5;
            cmd("Edit  /  "+str(r,1000,4+i.raw()), {Kind::edit_scent,layer}, g.view.scent_layer==layer);
        }
        n = 9;
        for (i16 i = 4; i <= 8; ++i)
            cmd("Map  /  "+str(r,1000,i.raw()), {Kind::map_mode,i}, g.view.mode==i);
        cmd("Map  /  Show actors", {Kind::map_traces_toggle}, !g.view.hide_map_actors);
        break;
    case Page::options: {
        const std::array values{o.autotrack, o.music, o.effects, o.picture_dialogs, o.messages, o.silly};
        for (std::size_t i = 0; i < values.size(); ++i)
            cmd((values[i] ? "[x]" : "[ ]")+menu(r,3,i), {Kind::option_toggle, i16::wrap(static_cast<int>(i))}, values[i]!=0);
        break;
    }
    case Page::tools: {
        auto tool = [&](i16 id, i16 sub, std::string text) {
            Command select{Kind::experiment_select_tool,id};
            if (id) select.subtype = sub;
            cmd(std::move(text),select,o.experimental_tool == id && (!id || o.experiment_subtypes[id] == sub));
        };
        tool(0,0,"Inspect");
        tool(1,0,"Wall"); tool(1,1,"Rock");
        tool(2,0,"Dig"); tool(2,1,"Fill");
        tool(3,0,"Black ant"); tool(3,1,"Red ant");
        tool(4,0,"Food"); tool(4,1,"Scatter food");
        for (i16 i = 0; i < 5; ++i) tool(5,i,str(r,1000,4+i.raw()));
        tool(6,0,"Kill in area"); tool(6,1,"Kill here");
        cmd("Return to ant", {Kind::experiment_leave});
        label(mid, 285, "Apply with left click. Right click reverses supported tools.");
        break;
    }
    case Page::cheats: {
        auto cheat = [&](std::string title, Cheat which, i16 colour = 0) {
            Command a{Kind::cheat,colour};
            a.cheat = which;
            cmd(std::move(title),a);
        };
        cheat("Add black ants",Cheat::add_ants,1);
        cheat("Remove black ants",Cheat::remove_ants,1);
        cheat("Add red ants",Cheat::add_ants);
        cheat("Remove red ants",Cheat::remove_ants);
        cheat("Add food",Cheat::add_food);
        cheat("Remove food",Cheat::remove_food);
        cheat("Mystery",Cheat::mystery);
        cheat("Money",Cheat::money_message);
        cheat("Riddles",Cheat::riddle_messages);
        cheat("Payoff",Cheat::payoff_animation);
        cheat("Black queen stock",Cheat::black_queen_stock);
        cheat("Red queen stock",Cheat::red_queen_stock);
        cheat("Open black nest",Cheat::open_black_nest);
        cheat("Open red nest",Cheat::open_red_nest);
        cheat("Create black queen",Cheat::create_black_queen);
        cheat("Create red queen",Cheat::create_red_queen);
        cheat("Black eggs",Cheat::black_eggs);
        cheat("Red eggs",Cheat::red_eggs);
        cheat("Black yard population",Cheat::black_yard_population);
        cheat("Mixed yard population",Cheat::mixed_yard_population);
        cheat("Restore player health",Cheat::restore_player_health);
        cheat("Reduce player health",Cheat::reduce_player_health);
        cheat("Restore black health",Cheat::restore_black_health);
        cheat("Restore red health",Cheat::restore_red_health);
        cheat("Kill black colony",Cheat::kill_black_colony);
        cheat("Kill red colony",Cheat::kill_red_colony);
        cheat("Invincibility",Cheat::invincible_toggle);
        cheat("Reverse spider",Cheat::reverse_spider_toggle);
        cheat("Hunger",Cheat::hunger_toggle);
        cheat("Colony health",Cheat::colony_health_toggle);
        break;
    }
    default: throw Fault("missing command panel");
    }
    back();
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
    std::erase(word, ' ');
    for (auto& ch : word) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    for (const auto& [term,id] : terms) if (word == term) return id;
    return 0;
}

// Keep picture hotspots at their card coordinates. Text flows in a separate
// column so the original glyphs fit without covering the links.
void Layout::card(const Game& g) {
    const short id = page.page == Page::help ? 128 : g.view.info_card.raw();
    const auto& data = std::get<resources::Card>(r.ui(17,id));
    auto title = bytes(std::get<resources::CardTitle>(r.ui(19,id)).text);
    std::replace(title.begin(), title.end(), '_', ' ');
    label(mid, 13, title, 15);
    int line = 0;
    const int row = r.height()+1;
    auto flow = [&](short text_id, bool popup) {
        const auto text = body(r,text_id);
        std::vector<short> targets(text.size());
        // The keyboard reference is shipped as plain text, without a style record.
        if (!popup && text_id != 865) {
            const auto& runs = std::get<resources::Style>(r.ui(21,text_id)).runs;
            for (std::size_t i = 1; i < runs.size(); ++i) {
                if (runs[i-1].face != 256) continue;
                auto start = runs[i-1].position, end = runs[i].position;
                if (start >= text.size()) continue;
                const auto link = glossary(text.substr(start,end-start));
                for (auto j = start; j < end && j < text.size(); ++j) targets[j] = link;
            }
        }
        const int left = popup ? 40 : 344;
        int x = left;
        for (std::size_t pos = 0; pos < text.size();) {
            if (text[pos] <= ' ' && text[pos] >= 0) {
                if (text[pos] == '\r' || text[pos] == '\n') { ++line; x = left; }
                else x += r.width(" ");
                ++pos;
                continue;
            }
            const auto begin = pos;
            const auto link = targets[pos];
            while (pos < text.size() && (text[pos] > ' ' || text[pos] < 0) && targets[pos] == link) ++pos;
            const auto word = text.substr(begin,pos-begin);
            const int w = r.width(word);
            if (x+w > width-12) { ++line; x = left; }
            const int y = 55+(line-page.offset)*row;
            if (y >= 55 && y+row <= 294) {
                r.text(c,x,y,word,r.colour(link ? 1 : 0));
                if (link) {
                    c.fill(x,y+row-1,w,1,r.colour(1));
                    page.buttons.push_back({x,y,w,row,{Page::play,{Kind::info_popup,i16::wrap(link)}}});
                }
            }
            x += w;
        }
        ++line;
    };
    if (page.page == Page::popup) {
        flow(page.popup.raw(),true);
        return proceed();
    }
    constexpr int ox = 12, oy = 55;
    c.fill(ox-1,oy-1,322,202,r.colour(13));
    c.fill(ox,oy,320,200,r.colour(0));
    for (const auto& chunk : data.chunks) {
        if (const auto* pic = std::get_if<resources::CardPicture>(&chunk.body)) {
            try {
                r.picture(c,ox+pic->rect[1],oy+pic->rect[0],pic->bitmap);
            } catch (const resources::Error&) {
                // recon: win_DrawBitMap (src/window/pictures.c) draws nothing for a
                // picture the databases lack; several cards name one.
            }
            for (const auto& link : pic->links) {
                const auto& a = link.rect;
                Command cmd{Kind::info_follow_link,i16::wrap(link.target)};
                if (link.target == 1) cmd.kind = Kind::info_back;
                if (link.target < 0) cmd = {Kind::info_popup,-i16::wrap(link.target)};
                page.buttons.push_back({ox+a[1],oy+a[0],a[3]-a[1]+1,a[2]-a[0]+1,{Page::play,cmd}});
            }
        } else {
            for (auto frame : std::get<resources::CardText>(chunk.body).frames)
                flow(static_cast<short>(frame),false);
        }
    }
    if (page.focus >= 0 && static_cast<std::size_t>(page.focus) < page.buttons.size()) {
        const auto& b = page.buttons.at(static_cast<std::size_t>(page.focus));
        c.fill(b.x,b.y+b.h-1,b.w,1,r.colour(3));
    }
    if ((line-page.offset)*row > 239)
        item(432,294,85,"More", {Kind::window_focus_step, 8});
    if (page.offset) item(344,294,85,"Previous", {Kind::window_focus_step, -8});
    item(12,310,95,"Back",{Kind::info_back});
    item(110,310,95,"Contents",{Kind::info_follow_link,128});
    item(208,310,95,"Close",{Kind::window_close});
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
    case Page::menu:
        label(98,13,"Game",15);
        label(mid,13,"Windows",15);
        label(438,13,"Controls",15);
        commands(g);
        break;
    case Page::views: title("Views"); commands(g); break;
    case Page::scents: title("Scents and traces"); commands(g); break;
    case Page::tools: title("Experimental tools"); commands(g); break;
    case Page::options: title("Options"); commands(g); break;
    case Page::cheats: title("Cheats"); commands(g); break;
    case Page::end: case Page::score: {
        const auto score = score_dialog(g);
        auto name = str(r,1001,g.type.raw());
        if (page.page == Page::end) {
            title(g.black_won ? "Victory" : "Defeat");
            picture(16100,66);
            label(mid,158,name,15);
            label(mid,170,std::to_string(score.total.raw()),15);
            label(mid,220,str(r,1900,score.rating.raw()),15);
            proceed(Kind::end_game_continue);
        } else {
            title("Score");
            picture(13000,72);
            for (std::size_t i = 0; i < 8; ++i) {
                auto s = std::to_string(score.components[i].raw())+"%";
                if (i >= 4 && g.type != game_type::full) s = str(r,1800,16);
                label(i<4 ? 247 : 403,122+17*static_cast<int>(i%4),s,15);
            }
            const bool exp = g.type == game_type::experimental;
            label(mid,198,exp ? str(r,1800,17) : str(r,1800,13)+name+str(r,1800,14),15);
            label(mid,220,exp ? str(r,1800,18) : std::to_string(g.history.score.raw()),15);
            proceed();
        }
        break;
    }
    case Page::population:
        title("Caste population    /    Black and red");
        picture(14002,88);
        for (std::size_t i = 0; i < 6; ++i) {
            label(290,95+static_cast<int>(i)*23,std::to_string(g.black.castes[i].raw()),15);
            label(332,95+static_cast<int>(i)*23,std::to_string(g.red.castes[i].raw()),3);
        }
        proceed();
        break;
    case Page::decision:
        title("Save game");
        paragraph(body(r,page.quitting ? 128 : 130),105);
        item(66,193,130,"Save",{Kind::dialog_save_decision,1});
        item(203,193,130,"Don't save",{Kind::dialog_save_decision,0});
        item(340,193,130,"Cancel",{Kind::dialog_save_decision,2});
        break;
    case Page::overwrite:
        title("Save game");
        label(mid,136,"Replace the existing save in this slot?");
        item(mid-125,191,120,"Cancel",{Kind::dialog_choose,1});
        item(mid+5,191,120,"Replace",{Kind::dialog_choose,0});
        break;
    case Page::save: case Page::load:
        title(page.page == Page::save ? "Save game" : "Load game");
        label(mid,40,"Choose a slot with A to H, then press Enter. Click to select and accept.");
        for (std::size_t i = 0; i < page.occupied.size(); ++i) {
            const auto slot = std::string(1,static_cast<char>('A'+i))+".ANT";
            item(mid-123,62+29*static_cast<int>(i),246,slot+(page.occupied[i] ? "     Saved game" : "     Empty"),
                 {page.page == Page::save ? Kind::save : Kind::load,i16::wrap(static_cast<int>(i))});
        }
        back();
        break;
    case Page::message:
        title("SimAnt");
        for (std::size_t pos = 0; pos < page.message.size(); pos += 78)
            label(mid,125+static_cast<int>(pos/78)*16,page.message.substr(pos,78));
        proceed();
        break;
    case Page::minimap: {
        title("Select a location");
        const int w = g.view.plane == 1 ? 512 : 256;
        r.draw(c,scene::map(g,g.view.mode,screen.cells),{Space::map,mid-w/2,46,4});
        item(mid-130,315,120,"Map",{Kind::open_view,0,0,Window::map});
        item(mid+10,315,120,"Close",{Kind::dialog_continue});
        break;
    }
    case Page::info: case Page::popup: card(g); break;
    case Page::inspect: {
        title("Inspection");
        if (auto info = g.schedule.inspection) {
            label(mid,135,str(r,info->list.raw(),info->index.raw()));
            if (info->mode) label(mid,157,"Activity   /   "+str(r,1102,info->mode->raw()));
            label(mid,179,"Carrying   /   "+str(r,1103,info->load.raw()));
        } else label(mid,145,"No ant at this location.");
        proceed();
        break;
    }
    case Page::about: {
        // recon: AboutDialog (src/ui/intro_credits.c)
        title("About SimAnt");
        const auto& credits = strings(r,1700);
        constexpr int rows = 18;
        if (!page.offset) {
            picture(3000,70);
            picture(3001,131);
        } else {
            for (int i = 0; i < rows; ++i) {
                const auto n = static_cast<std::size_t>(page.offset-1+i);
                if (n >= credits.size()) break;
                label(mid,49+14*i,bytes(credits.at(n)));
            }
            item(69,315,128,"Previous",{Kind::window_focus_step,-rows});
        }
        item(204,315,128,"Close",{Kind::dialog_continue});
        if (!page.offset || static_cast<std::size_t>(page.offset-1+rows) < credits.size()) {
            i16 step = 1;
            if (page.offset) step = rows;
            item(339,315,128,page.offset ? "More" : "Credits",{Kind::window_focus_step,step});
        }
        break;
    }
    case Page::help:
        // WIN_INFO has no DoWinHelp object. Its introductory card explains browsing.
        card(g);
        page.buttons.clear();
        page.buttons.push_back({0,0,width,height,page.escape()});
        break;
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
    const int w = screen.width, h = screen.height;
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
    if (picture || history) {
        // A timed dialog may interrupt a pass before its next admitted redraw.
        // Reuse the last game image without asking for another set of actors.
        if (!screen.logical.empty()) {
            Canvas under(screen.logical_width,screen.logical_height,screen.logical);
            render::scale(dest,under,screen.zoom,(w-under.width*screen.zoom)/2,(h-under.height*screen.zoom)/2);
        }
        auto canvas = history ? graph(*this,g,r) : notice(*this,g,r,ticks);
        scale = view_zoom(w,h,g.view.plane <= 1 ? 128 : 64,g.schedule.open(Window::yard) || screen.large_map);
        scale = std::max(1,std::min({scale,w/canvas.width,h/canvas.height}));
        x = (w-canvas.width*scale)/2;
        y = (h-canvas.height*scale)/2;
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
        {"menu",Page::menu}, {"options",Page::options}, {"views",Page::views},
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
    if (name == "credits") panel.offset = 1;
    if (name == "message") panel.message = "Edit is the main view. Use Quit to leave the game.";
    if (name == "history-late") {
        apply_command(sample,{Kind::open_view,0,0,Window::history});
        for (int series : {0,1,2,4})
            apply_command(sample,{Kind::history_toggle_series,i16::wrap(series)});
    }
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
            if (sample.schedule.inspection) break;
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
    if (count) focus = (focus+count+direction)%count;
    return {Kind::window_focus_step,i16::wrap(direction)};
}

bool Panel::select_slot(int index) {
    if ((page != Page::save && page != Page::load) || index < 0 ||
        static_cast<std::size_t>(index) >= occupied.size()) return false;
    focus = index;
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
    case Page::options: case Page::tools: case Page::views:
    case Page::scents: case Page::cheats: return {Page::menu};
    case Page::menu: case Page::save: case Page::load: return {};
    case Page::end: return {Page::play,{Kind::end_game_continue}};
    default: return {Page::play,{Kind::dialog_continue}};
    }
}

}  // namespace simant::app
