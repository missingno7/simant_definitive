#include "panels.hpp"

#include <algorithm>

namespace simant::app {
using namespace render;
namespace {

struct Row {
    std::string label;
    Choice choice;
};

std::string label(const resources::Bytes& data) {
    return {data.begin(),data.end()};
}

bool disabled(const std::string& s) {
    return (static_cast<unsigned char>(s.at(0)) & 0x80) != 0;
}

// recon: menu_set_state_colours (src/startup/dos_config.c),
// menu_printf_label, menu_set_draw_colours (src/window/menu_helpers.c)
void print(Canvas c,const Renderer& r,int x,int y,std::string s,bool selected) {
    const int ink = disabled(s) ? 12 : selected ? 14 : 7;
    s.front() &= 0x7f;
    c.fill(x,y,r.width(s,0),r.height(0),r.colour(selected ? 7 : 14));
    r.text(c,x,y,s,r.colour(ink),0);
}

// recon: ProcMenu and SetMenuEntries (src/ui/game_menu.c). Item numbers
// are one based within the title's high nibble, including separators.
Row command(const Game& g,int column,int row,std::string s) {
    const auto id = i16::wrap(row);
    Command cmd{Kind::cancel_popup};
    switch (column) {
    case 0:
        switch (row) {
        case 0: cmd.kind = Kind::about; break;
        case 2: cmd.kind = Kind::new_game; break;
        case 3: return {s,{Page::load}};
        case 4: case 5: return {s,{Page::save}};
        case 7: return {s,{Page::quit}};
        default: throw Fault("unknown File menu item "+s);
        }
        break;
    case 1: {
        constexpr std::array windows = {Window::edit,Window::map,Window::behavior,Window::caste,
                                        Window::history,Window::info};
        if (row == 6) cmd.kind = Kind::score;
        else cmd = {Kind::open_view,0,0,windows.at(static_cast<std::size_t>(row))};
        break;
    }
    case 2:
        if (row < 4) cmd = {Kind::yard_mode,id};
        else cmd = {Kind::plane,id-4};
        break;
    case 3: {
        const auto& o = g.controls;
        const std::array options{o.autotrack,o.music,o.effects,o.picture_dialogs,o.messages,o.silly};
        if (options.at(static_cast<std::size_t>(row))) s.front() = '\x10';
        cmd = {Kind::option_toggle,id};
        break;
    }
    case 4:
        if (!row) {
            s = g.clocks.paused ? " Unpause" : " Pause";
            cmd.kind = Kind::pause;
        } else {
            if (g.clocks.speed == id-2) s.front() = '\x10';
            cmd = {Kind::speed,id-2};
        }
        break;
    default: throw Fault("unbound menu title");
    }
    return {s,{Page::play,cmd}};
}

// Application-only shortcuts. No rows are added to the shipped MENU tables.
std::vector<Row> extras(const Game& g,const Renderer& r,bool cheats) {
    std::vector<Row> rows;
    auto cmd = [&](std::string s,Command action,bool checked = false) {
        rows.push_back({(checked ? "\x10" : " ")+s,{Page::play,action}});
    };
    if (cheats) {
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
        return rows;
    }
    rows.push_back({" Cheats",{Page::cheats}});
    rows.push_back({" Edit scents",{Page::scents}});
    if (g.type == game_type::experimental) rows.push_back({" Experimental tools",{Page::tools}});
    if (g.type == game_type::quick) cmd("Enter Experimental",{Kind::experiment_enter});
    cmd("Population",{Kind::population});
    cmd("Mini map",{Kind::minimap});
    cmd("Help for this view",{Kind::help,0,0,g.schedule.windows.front()});
    cmd("Player help",{Kind::help,0,0,Window::player_help});
    cmd("Swap Edit / Map",{Kind::switch_primary});
    cmd("Lower panel",{Kind::window_lower});
    cmd("Focus Edit",{Kind::window_focus_or_dismiss,0,0,Window::edit});
    cmd("Close panel",{Kind::window_close});
    cmd("Return to patch",{Kind::return_patch});
    cmd("Mating flight",{Kind::yard_mating_flight});
    cmd("Find player",{Kind::focus_player});
    cmd("Find spider",{Kind::focus_spider});
    cmd("Find black queen",{Kind::focus_black_queen});
    cmd("Find red queen",{Kind::focus_red_queen});
    for (i16 i = 4; i <= 8; ++i)
        cmd("Map / "+ui_string(r,1000,static_cast<std::size_t>(i.raw())),{Kind::map_mode,i},g.view.mode == i);
    cmd("Map / Show actors",{Kind::map_traces_toggle},!g.view.hide_map_actors);
    return rows;
}

// recon: menu_track_popup (src/window/menu_tracking.c)
void pull_down(Panel& page,Canvas c,const Renderer& r,Box title,std::span<const Row> rows) {
    int len = 0;
    for (const auto& item : rows) len = std::max(len,static_cast<int>(item.label.size()));
    const int cell = r.width(" ",0), h = r.height(0);
    const int w = cell*len, height = h*static_cast<int>(rows.size());
    const int left = title.x+((title.w/cell-len)>>1)*cell;
    const int x = cell+std::clamp(left,0,std::max(0,c.width-w-16));
    int y = h+8;
    Box{x-3,y-3,w+6,height+6}.outline(c,r.colour(7),3);
    Box{x-1,y-1,w+2,height+2}.outline(c,r.colour(14));
    for (const auto& item : rows) {
        auto s = item.label;
        const bool separator = s.at(1) == '-';
        const bool enabled = !separator && !disabled(s);
        if (separator) s = " "+std::string(static_cast<std::size_t>(len-2),'-')+" ";
        s.resize(static_cast<std::size_t>(len),' ');
        print(c,r,x,y,s,enabled && static_cast<int>(page.buttons.size()) == page.focus);
        if (enabled) page.bind({x,y,w,h},item.choice);
        y += h;
    }
}

// Use the very same bitmap and hot regions as the Edit / Map icon.
// The shortcut can also be opened from Yard, where there is no ribbon.
void tools(Panel& p,Canvas c,const Screen& under,const Game& g,const Renderer& r) {
    Screen overlay;
    const int root = p.page == Page::tools ? 9 : 6;
    overlay.popup = p.submenu && p.focus >= 8 ? p.submenu : root;
    for (const auto& b : under.buttons) {
        if (b.popup != root) continue;
        overlay.buttons.push_back(b);
        overlay.large_map = under.large_map;
    }
    if (overlay.buttons.empty()) {
        WindowArt edit(r,0);
        edit.x = -edit.box(3).x;
        edit.y = -edit.box(2).y;
        overlay.bind(edit.box(root == 9 ? 7 : 16),{Kind::cancel_popup},root);
    }
    overlay.draw_popup(c,r,g,p.focus);
    for (const auto& b : overlay.buttons) {
        Choice choice{Page::play,b.cmd};
        if (b.popup) choice = {Page::tools,{Kind::cancel_popup,i16::wrap(b.popup)}};
        p.bind({b.left,b.y,b.right-b.left,b.bottom-b.y},choice);
    }
}

}  // namespace

// recon: menu_layout_bar (src/window/menu_helpers.c)
void Panel::draw_menu(Screen& screen,const Game& g,const Renderer& r) {
    const auto& table = std::get<resources::Menu>(r.ui(6,0));
    const int count = static_cast<int>(table.titles.strings.size());
    if (page == Page::cheats) column = count;
    const bool icons = page == Page::tools || page == Page::scents;
    const int cell = r.width(" ",0), h = r.height(0);
    scale = std::max(1,screen.zoom);
    if (!icons) scale = std::min(scale,std::max(1,std::min(screen.width/400,screen.height/(24*h+12))));
    x = y = 0;
    const int w = screen.width/scale, height = screen.height/scale;
    pixels.resize(static_cast<std::size_t>(w*height));
    Canvas c(w,height,pixels);
    c.fill(0,0,w,height,r.colour(14));
    if (!screen.logical.empty()) {
        Canvas under(screen.logical_width,screen.logical_height,screen.logical);
        render::scale(c,under,screen.zoom/scale);
    }
    if (icons) tools(*this,c,screen,g,r);
    else {
        c.fill(0,0,w,h+3,r.colour(14));
        std::vector<std::string> names;
        int total = 0;
        for (const auto& data : table.titles.strings) {
            names.push_back(label(data));
            total += static_cast<int>(data.size());
        }
        const int gap = std::clamp((w/cell-total)/(count-1),1,3);
        names.push_back(" More");
        int left = 0;
        for (int i = 0; i <= count; ++i) {
            const auto& s = names.at(static_cast<std::size_t>(i));
            const int size = r.width(s,0);
            if (i == count) left = w-size-cell;
            titles.push_back({left,1,disabled(s) ? 0 : size,h});
            print(c,r,left,1,s,column == i);
            left += size+cell*gap;
        }
        if (!titles.at(static_cast<std::size_t>(column)).w) {
            next_title(1);
            return draw_menu(screen,g,r);
        }
        const auto title = titles.at(static_cast<std::size_t>(column));
        std::vector<Row> rows;
        if (column == count) rows = extras(g,r,page == Page::cheats);
        else {
            const auto& items = table.items.at(static_cast<std::size_t>(column)).strings;
            for (const auto& data : items) {
                auto s = label(data);
                if (disabled(s) || s.at(1) == '-') rows.push_back({s,{}});
                else rows.push_back(command(g,column,static_cast<int>(rows.size()),s));
            }
        }
        if (page == Page::cheats) {
            const auto half = rows.size()/2;
            pull_down(*this,c,r,{0,0,0,0},std::span(rows).first(half));
            pull_down(*this,c,r,title,std::span(rows).subspan(half));
        } else pull_down(*this,c,r,title,rows);
    }
    render::scale({screen.width,screen.height,screen.frame},c,scale);
}

bool Panel::menu_title(int px,int py) {
    for (std::size_t i = 0; i < titles.size(); ++i) {
        if (!titles[i].contains(px/scale,py/scale)) continue;
        if (column != static_cast<int>(i) || page != Page::menu) {
            column = static_cast<int>(i);
            page = Page::menu;
            focus = 0;
        }
        return true;
    }
    return false;
}

void Panel::next_title(int step) {
    const int n = static_cast<int>(titles.size());
    for (int i = 0; i < n; ++i) {
        column = (column+n+step)%n;
        if (titles.at(static_cast<std::size_t>(column)).w) break;
    }
    page = Page::menu;
    focus = 0;
}

bool Panel::expand_tool() {
    if (page != Page::tools || selected().page != Page::tools) return false;
    submenu = selected().command.value.raw();
    focus = 8; // first child after the eight tool rows
    return true;
}

}  // namespace simant::app
