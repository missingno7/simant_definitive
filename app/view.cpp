#include "view.hpp"

#include <algorithm>
#include <cstdlib>

namespace simant::app {
using namespace render;

namespace {

Canvas buffer(std::vector<Pixel>& pixels, int w, int h) {
    pixels.resize(static_cast<std::size_t>(w) * static_cast<unsigned>(h));
    return {w, h, pixels};
}

// Expand around the logical camera without resizing the game's visibility predicates.
int origin(int start, int count, int visible, int total) {
    if (visible < count) return start * (total - visible) / (total - count);
    return std::clamp(start - (visible-count)/2, 0, total-visible);
}

scene::DrawList edit_scene(const Game& g, scene::Rect cells) {
    const auto& v = g.view;
    if (v.plane != 1) return scene::edit(g, v.plane, cells);

    // Surface plane 0 supplies terrain and Life across the whole physical view.
    // Only the logical Edit redraw admits DrawPalps and speech. Expanding that
    // request would require a random variant the session never selected.
    auto list = scene::edit(g, 0, cells);
    auto overlay = scene::edit(g, 1, {v.origin[0], v.origin[1], v.columns, v.rows});
    std::erase_if(overlay, [](const scene::Entry& e) {
        return e.layer == scene::Layer::terrain || e.layer == scene::Layer::life ||
               e.layer == scene::Layer::ribbon;
    });
    auto pos = list.end();
    if (!list.empty() && list.back().layer == scene::Layer::ribbon) --pos;
    list.insert(pos, overlay.begin(), overlay.end());
    return list;
}

// recon: GetTriLatDist (src/ui/colony_controls.c)
Array<u16, 3> weights(i16 dx, i16 dy, i16 width, i16 height) {
    Array<u16, 3> result;
    auto& apex = result[0];
    auto& right = result[2];
    if (u16(dy) <= u16(height-2)) apex = i32(height-dy-2) * 65535 / (height-2);
    const u16 inset = u32(apex) * (width/2) / 65535;
    const i16 row = width - inset*2;
    if (row <= 2) return result;
    dx -= i16(inset);
    if (dx >= row-2) right = u16{65535} - apex;
    else if (dx > 2) right = (i32{65535}-apex) * dx / (row-2);
    result[1] = u16{65535}-right-apex;
    return result;
}

// recon: DrawControlLevels, SetTriLatPoint, ProcModeEvent, ProcCasteEvent (src/ui/colony_controls.c)
void colony(Screen& s, Canvas c, const Renderer& r, const Game& g, bool help) {
    const bool caste = s.controls == Window::caste;
    const auto& a = caste ? g.controls.caste : g.controls.activity;
    const WindowArt art(r,caste ? 19 : 18,56,6);
    s.colony_panel = art.box(0);
    s.bind(art.frame(c,art.text(1)),{Kind::window_close});
    art.picture(c,2);
    s.bind(art.box(3),{Kind::help,0,0,s.controls});
    const auto automatic = caste ? Kind::caste_automatic : Kind::behavior_automatic;
    s.bind(art.box(4),{automatic,1});
    s.bind(art.box(5),{automatic,0});
    art.invert(c,a.automatic ? 4 : 5);
    const auto values = control_labels(g,s.controls);
    const auto bars = art.box(12);
    const int w = bars.w/5;
    constexpr int colours[2][3] = {{40,43,39},{36,38,34}};
    for (i16 i = 0; i < 3; ++i) {
        const auto n = static_cast<std::size_t>(i.raw());
        s.bind(art.box(6+n),{caste ? Kind::caste_preset : Kind::behavior_preset,i});
        if (!a.automatic && i == a.preset) art.invert(c,6+n);
        s.bind(art.box(15+n),{caste ? Kind::caste_display_toggle : Kind::behavior_display_toggle});
        art.label(c,9+n,std::to_string(values[i].raw())+(a.display_percent ? "%" : ""),4);
        const int h = (i32(a.levels[i])*i16::wrap(bars.h)/65535).raw();
        if (h > 1) {
            Box bar{bars.x+2*w*i.raw(),bars.y+bars.h-h,w,h};
            c.fill(bar.x,bar.y,w,h,r.colour(colours[caste][n]&15));
            bar.outline(c,r.colour(15));
        }
    }
    const auto t = s.triangle = art.box(13);
    const auto apex = a.levels[0];
    const int inset = static_cast<int>((u32::wrap(t.w/2)*apex/65535).raw());
    const int row = t.w-2*inset;
    int x = t.x+t.w/2+2;
    if (apex != 65535 && row >= 3)
        x = t.x+inset+2+(i32::wrap(row-3)*a.levels[2]/(u16{65535}-apex)).raw();
    const int y = t.y+static_cast<int>((u32::wrap(t.h-2)*(u16{65535}-apex)/65535).raw());
    r.picture(c,x-g.view.knob_size[0].raw()/2,y-g.view.knob_size[1].raw()/2,1400);
    if (help) art.picture(c,14);
}

// recon: win_DrawEditWindow, win_DrawMapWindow (src/ui/edit_view.c, src/ui/map_window.c)
void tool_icon(Screen& s, Canvas c, const WindowArt& art, const Game& g, std::size_t object) {
    const auto b = art.box(object);
    short id = 5107;
    int popup = 0;
    if (g.type == game_type::experimental) {
        id = (5100+g.controls.experimental_tool).raw();
        popup = 9;
    } else if (g.type == game_type::quick) popup = 10;
    else if (g.type == game_type::full) popup = 11;
    art.r.picture(c,b.x,b.y,id);
    if (popup) s.bind(b,{Kind::cancel_popup},popup);
}

// recon: ProcEditEvent, DrawEditGraphs (src/ui/edit_view.c)
void ribbon(Screen& s, Canvas c, const WindowArt& art, const Game& g, bool help) {
    art.picture(c,3);
    s.bind(art.box(5),{Kind::minimap});
    s.bind(art.box(6),{Kind::help,0,0,Window::edit});
    tool_icon(s,c,art,g,7);
    for (int i = 1; i <= 3; ++i) {
        const auto n = static_cast<std::size_t>(7+i);
        s.bind(art.box(n),{Kind::plane,i16::wrap(i)});
        if (s.plane.raw() == i) art.invert(c,n);
    }
    s.bind(art.box(11),{Kind::focus_player});
    s.bind(art.box(12),{Kind::focus_spider});
    s.bind(art.box(13),{Kind::focus_black_queen});
    s.bind(art.box(14),{Kind::focus_red_queen});
    s.bind(art.box(15),{Kind::pause});
    s.bind(art.box(16),{Kind::cancel_popup},6);
    if (g.clocks.paused) art.invert(c,15);
    if (g.view.scent_layer != -1) art.invert(c,16);
    const std::array health{g.player.health,g.black.health,g.red.health};
    const std::array warnings{g.player.warn_health,g.warn_black_health};
    for (std::size_t i = 0; i < 3; ++i) {
        const auto b = art.box(17+i);
        const auto frac = (i32(health[i])<<16)/100;
        const int h = (frac*i16::wrap(b.h)/65536).raw();
        c.fill(b.x,b.y,b.w,b.h-h,art.colour(17+i,true));
        c.fill(b.x,b.y+b.h-h,b.w,h,art.colour(17+i));
        if (i == 2) continue;
        const int y = b.y+((100-warnings[i])*i16::wrap(b.h)/100).raw();
        if (i) {
            for (int j = 0; j < b.w; ++j) art.r.invert(c,b.x+j,y);
        } else c.fill(b.x,y,b.w,1,art.r.colour(15));
        s.bind(b,{i ? Kind::colony_health_warning : Kind::health_warning});
    }
    if (help) art.picture(c,2);
}

// recon: ProcMapEvent, DrawMapData (src/ui/map_window.c)
void map_controls(Screen& s, Canvas c, const WindowArt& art, const Game& g) {
    art.picture(c,4);
    s.map_strip = art.box(4);
    s.bind(art.box(5),{Kind::yard_mode});
    for (int i = 1; i <= 3; ++i) {
        const auto n = static_cast<std::size_t>(5+i);
        s.bind(art.box(n),{Kind::plane,i16::wrap(i),0,Window::map});
        if (s.plane.raw() == i) art.invert(c,n);
    }
    constexpr int modes[] = {4,5,8,6,7};
    for (std::size_t i = 0; i < 5; ++i) {
        s.bind(art.box(9+i),{Kind::map_mode,i16::wrap(modes[i])});
        if (g.view.mode.raw() == modes[i]) art.invert(c,9+i);
    }
    s.bind(art.box(14),{Kind::map_traces_toggle});
    s.bind(art.box(15),{Kind::open_view,0,0,Window::behavior});
    s.bind(art.box(16),{Kind::focus_player});
    s.bind(art.box(17),{Kind::open_view,0,0,Window::caste});
    s.bind(art.box(18),{Kind::cheat,0,0,Window::map});
    s.bind(art.box(19),{Kind::open_view,0,0,Window::history});
    s.bind(art.box(20),{Kind::score});
    s.bind(art.box(21),{Kind::open_view,0,0,Window::info});
    s.bind(art.box(22),{Kind::help,0,0,Window::map});
    tool_icon(s,c,art,g,23);
    s.bind(art.box(24),{Kind::population});
    const auto peak = std::max(i16{1},std::max(g.black.adults,g.red.adults));
    auto bar = [&](std::size_t id, i16 amount, i16 total) {
        const auto b = art.box(id);
        const int w = (i16::wrap(b.w)*((i32(amount)<<16)/total)/65536).raw();
        c.fill(b.x,b.y,w,b.h,art.colour(id));
        c.fill(b.x+w,b.y,b.w-w,b.h,art.colour(id,true));
    };
    art.label(c,25,std::to_string(g.black.adults.raw()),3);
    art.label(c,26,std::to_string(g.red.adults.raw()),3);
    bar(27,g.black.health,100);
    constexpr i16 empty = 0;
    bar(28,g.red.adults ? g.red.health : empty,100);
    bar(29,g.black.adults,peak);
    bar(30,g.red.adults,peak);
}

// recon: ProcYardEvent, yard_draw_content_totals (src/ui/yard_window.c)
void yard_controls(Screen& s, Canvas c, const WindowArt& art, const Game& g) {
    const auto mode = g.view.yard_mode;
    art.picture(c,4);
    s.bind(art.box(7),{Kind::return_patch});
    // Yard and House toggle.
    i16 other{0};
    if (mode == 0) other = i16{1};
    s.bind(art.box(8),{Kind::yard_mode,other,0,Window::yard});
    s.bind(art.box(9),{Kind::yard_mode,2,0,Window::yard});
    s.bind(art.box(10),{Kind::yard_mode,3,0,Window::yard});
    art.invert(c,mode < 2 ? 8 : static_cast<std::size_t>(7+mode.raw()));
    s.bind(art.box(11),{Kind::yard_mating_flight});
    art.label(c,12,std::to_string(g.black.stored_queens.raw()),3);
    s.bind(art.box(13),{Kind::yard_queen_placement_mode,1});
    s.bind(art.box(14),{Kind::yard_queen_placement_mode,0});
    art.invert(c,g.controls.lay_down_queen && !s.queen ? 13 : 14);
    s.bind(art.box(16),{Kind::yard_place_queen});
    if (s.queen) art.invert(c,16);
    s.bind(art.box(17),{Kind::help,0,0,Window::yard});
    art.label(c,18,std::to_string(g.yard.black_colonies.raw()),3);
    art.label(c,19,std::to_string(g.yard.red_colonies.raw()),3);
}

}  // namespace

int view_zoom(int width, int height, int world, bool fixed) {
    if (fixed) return std::max(1,std::min(width/516,height/342));
    const int base = width >= 800 && height >= 580 ? 2 : 1;
    return std::max({base,(width+world*16-1)/(world*16),(height+1023)/1024});
}

void Screen::bind(Box b, Command cmd, int popup_id) {
    buttons.push_back({b.x,b.x+b.w,b.y,b.y+b.h,cmd,popup_id});
}

void Screen::draw(const Game& g, const Renderer& r, int w, int h, Window help) {
    width = w;
    height = h;
    const auto& v = g.view;
    plane = v.plane;
    Window front = help;
    if (front == Window::other && !g.schedule.windows.empty()) front = g.schedule.windows.front();
    yard = help == Window::yard || g.schedule.open(Window::yard);
    large_map = !yard && front == Window::map;
    relocate = g.schedule.relocating;
    has_queens = g.black.stored_queens > 0;
    if (!yard || relocate) queen = false;
    spider = g.player.mode == 1;
    exchange = g.controls.tool == game_tool::life_transfer;
    target = g.controls.tool == game_tool::spider_target;
    tool.reset();
    if (g.type == game_type::experimental) {
        constexpr std::array tools = {Kind::experiment_inspect, Kind::experiment_wall,
            Kind::experiment_dig, Kind::experiment_add_ant, Kind::experiment_add_food,
            Kind::experiment_scent, Kind::experiment_kill};
        if (g.controls.experimental_tool >= 0 && g.controls.experimental_tool < 7)
            tool = tools.at(static_cast<std::size_t>(g.controls.experimental_tool.raw()));
    }
    const int world = plane <= 1 ? 128 : 64;
    zoom = view_zoom(w,h,world,yard || large_map);
    auto dest = buffer(frame,w,h);
    const int lw = (w+zoom-1)/zoom, lh = (h+zoom-1)/zoom;
    auto c = buffer(logical,lw,lh);
    logical_width = lw;
    logical_height = lh;
    const int bh = r.height()+8;
    bar_y = std::max(1,lh-bh);
    buttons.clear();
    controls = Window::other;
    map_cell = 0;
    c.fill(0,0,lw,lh,r.colour(14));
    if (yard || large_map) {
        WindowArt art(r,yard ? 25 : 1);
        art.x = (lw-art.box(0).w)/2;
        art.y = (bar_y-art.box(0).h)/2;
        const int title = yard ? 9+v.yard_mode.raw() : v.mode.raw();
        bind(art.frame(c,ui_string(r,1000,static_cast<std::size_t>(title))),{Kind::window_close});
        const auto view = art.box(2);
        if (yard) {
            left = view.x+1;
            top = view.y;
            const auto background = art.box(v.yard_mode < 2 ? 5 : 20);
            c.fill(view.x,view.y,view.w,view.h,art.colour(20,true));
            if (v.yard_mode < 2)
                c.fill(background.x,background.y,background.w,background.h,art.colour(5,true));
            // scene::yard already includes yard_update_message / DrawAnimYardMessage.
            r.draw(c,scene::yard(g,v.yard_mode,queen ? hover : std::nullopt),{Space::yard,left,top});
            yard_controls(*this,c,art,g);
            if (help == Window::yard) art.picture(c,6);
        } else {
            // map_render_immediate (src/ui/map_window.c) fills both
            // map_side_margin_pixels strips with ConvColor(15) in nests.
            const int mx = view.x+(view.w-world*4)/2;
            if (mx > view.x) c.fill(view.x,view.y,view.w,view.h,r.colour(15));
            map_x = mx*zoom;
            map_y = view.y*zoom;
            map_cell = 4*zoom;
            cells = {v.origin[0],v.origin[1],v.columns,v.rows};
            auto map = buffer(panel,world*4,256);
            r.draw(map,scene::map(g,v.mode,cells),{Space::map,0,0,4});
            scale(c,map,1,mx,view.y);
            map_controls(*this,c,art,g);
            if (help == Window::map) art.picture(c,3);
        }
    } else {
        WindowArt art(r,0);
        art.x = -art.box(3).x;
        art.y = -art.box(2).y;
        const int inset = edit_left = art.box(4).x;
        const int cols = (lw-inset+15)/16, rows = (bar_y+15)/16;
        const int x = origin(v.origin[0].raw(),v.columns.raw(),cols,world);
        const int y = origin(v.origin[1].raw(),v.rows.raw(),rows,64);
        cells = {i16::wrap(x),i16::wrap(y),i16::wrap(cols),i16::wrap(rows)};
        left = inset+(lw-inset-cols*16)/2;
        if (!x) left = inset;
        else if (x+cols == world) left = lw-cols*16;
        top = 0;
        if (y+rows == 64) top = std::max(-4,bar_y-rows*16);
        r.draw(c,edit_scene(g,cells),{Space::edit,left-x*16,top-y*16});
        c.fill(0,0,inset,bar_y,art.colour(20,true));
        ribbon(*this,c,art,g,help == Window::edit);
        if (front == Window::behavior || front == Window::caste) {
            controls = front;
            colony(*this,c,r,g,help == front);
        }
    }

    c.fill(0,bar_y,lw,bh,r.colour(15));
    if (relocate) {
        buttons.clear();
        r.text(c,8,bar_y+4,ui_string(r,1010,20),r.colour(1));
    } else {
        const auto& items = std::get<resources::Menu>(r.ui(6,0)).items;
        int x = 0;
        auto button = [&](std::size_t col, std::size_t row, Command cmd, bool active) {
            const auto& data = items.at(col).strings.at(row);
            const std::string label(data.begin(),data.end());
            const int size = r.width(label)+8;
            if (active) c.fill(x,bar_y,size,bh,r.colour(1));
            r.text(c,x+2,bar_y+4,label,r.colour(active ? 15 : 0));
            bind({x,bar_y,size,bh},cmd);
            x += size;
        };
        if (yard || large_map) button(4,0,{Kind::pause},g.clocks.paused != 0);
        for (int i = 0; i < 4; ++i)
            button(4,static_cast<std::size_t>(i+2),{Kind::speed,i16::wrap(i)},g.clocks.speed.raw() == i);
        x += 8;
        if (!yard && !large_map) {
            button(1,1,{Kind::open_view,0,0,Window::map},false);
            button(1,2,{Kind::open_view,0,0,Window::behavior},controls == Window::behavior);
            button(1,3,{Kind::open_view,0,0,Window::caste},controls == Window::caste);
            button(2,0,{Kind::yard_mode},false);
        }
        const int size = r.width("Menu")+14;
        c.fill(lw-size,bar_y,size,bh,r.colour(1));
        r.text(c,lw-size+6,bar_y+4,"Menu",r.colour(15));
        bind({lw-size,bar_y,size,bh},{Kind::cancel_popup});
    }
    if (yard || large_map || (menu && menu->tile.plane != plane)) menu.reset();
    if (menu && !menu->shortcuts && g.player.mode != 0 && !spider) menu.reset();
    if (menu) draw_menu(c,r,g);
    if (popup) draw_popup(c,r,g);
    scale(dest,c,zoom);

    if (!yard && !large_map && !menu && !popup && g.schedule.open(Window::map) && v.mode) {
        map_cell = w >= 800 ? 2 : 1;
        const int mw = world*map_cell, mh = 64*map_cell;
        map_x = w-mw-8;
        map_y = bar_y*zoom-mh-8;
        auto map = buffer(panel,mw,mh);
        r.draw(map,scene::map(g,v.mode,cells),{Space::map,0,0,map_cell});
        dest.fill(map_x-3,map_y-3,mw+6,mh+6,r.colour(15));
        dest.fill(map_x-1,map_y-1,mw+2,mh+2,r.colour(0));
        scale(dest,map,1,map_x,map_y);
    }
}

// recon: EditScentMenu, EditToolsMenu (src/ui/editor_menus.c)
// recon: MapToolsMenu (src/ui/minimap.c), DoExpMenu (src/ui/experiment_menu.c)
void Screen::draw_popup(Canvas c,const Renderer& r,const Game& g,int focus) {
    constexpr std::array submenus = {12,15,16,17,13,14};
    const auto sub = std::find(submenus.begin(),submenus.end(),popup);
    const int root = sub == submenus.end() ? popup : 9;
    const auto trigger = std::find_if(buttons.begin(),buttons.end(),
        [root](const Button& b) { return b.popup == root; });
    if (trigger == buttons.end()) {
        // The parent window was closed or the game type changed.
        popup = 0;
        return;
    }
    WindowArt art(r,static_cast<short>(root));
    if (large_map) {
        art.x = (trigger->right-art.box(0).w+trigger->left)/2;
        art.y = trigger->y-art.box(0).h-4;
    } else {
        art.x = trigger->right+(root == 6 ? art.win.objects.at(0).layout[0] : 2);
        art.y = trigger->y;
    }
    buttons.clear();
    art.picture(c,1);
    for (std::size_t n = 2; n < art.win.objects.size(); ++n) {
        const auto i = static_cast<int>(n-2);
        const auto b = art.box(n);
        if (root == 6) bind(b,{Kind::edit_scent,i16::wrap(i-1)});
        else if (root == 10) bind(b,{Kind::experiment_enter});
        else if (root == 9) {
            if (!i) bind(b,{Kind::experiment_select_tool,0});
            else if (i == 7) bind(b,{Kind::experiment_leave});
            else bind(b,{Kind::cancel_popup},submenus.at(n-3));
        }
    }
    if (sub == submenus.end()) {
        if (focus < 0 && root == 6) focus = g.view.scent_layer.raw()+1;
        if (focus < 0 && root == 9) focus = g.controls.experimental_tool.raw();
        if (focus >= 0) art.invert(c,static_cast<std::size_t>(focus+2));
        return;
    }
    const auto index = static_cast<std::size_t>(sub-submenus.begin());
    const auto item = art.box(index+3);
    art.invert(c,index+3);
    WindowArt choices(r,static_cast<short>(popup),item.x+item.w,item.y);
    if (choices.x+choices.box(0).w+1 >= c.width) choices.x = item.x-choices.box(0).w;
    choices.picture(c,1);
    for (std::size_t n = 2; n < choices.win.objects.size(); ++n) {
        Command cmd{Kind::experiment_select_tool,i16::wrap(sub-submenus.begin()+1)};
        cmd.subtype = i16::wrap(static_cast<int>(n-2));
        bind(choices.box(n),cmd);
        if (focus == static_cast<int>(n)+6 ||
            (focus < 0 && g.controls.experiment_subtypes[cmd.value] == *cmd.subtype))
            choices.invert(c,n);
    }
}

// recon: AntMenu (src/ui/editor_menus.c). The opening coordinates are
// win_Open arguments, not the top left of the menu (win_Recalc, modes 5).
void Screen::draw_menu(Canvas c,const Renderer& r,const Game& g) {
    buttons.clear();
    if (menu->shortcuts) {
        // Application-only tile actions, kept separate from AntMenu.
        const int row = r.height(0), w = r.width(" Ask for food ",0);
        const int x = std::clamp(menu->x,3,c.width-w-3);
        int y = std::clamp(menu->y,3,c.height-row*11-3);
        Box{x-3,y-3,w+6,row*11+6}.outline(c,r.colour(7),2);
        c.fill(x-1,y-1,w+2,row*11+2,r.colour(14));
        auto item = [&](std::string_view s,Command cmd) {
            r.text(c,x+8,y,s,r.colour(7),0);
            bind({x,y,w,row},cmd);
            y += row;
        };
        auto tile = [&](std::string_view s,Kind kind,bool retain = false) {
            auto cmd = menu->tile;
            cmd.kind = kind;
            cmd.retain_load = retain;
            item(s,cmd);
        };
        tile("Walk",Kind::walk);
        tile("Dig",Kind::dig);
        tile("Pick up",Kind::pick_up);
        tile("Drop",Kind::drop);
        tile("Retain load",Kind::drop,true);
        tile("Attack",Kind::attack);
        tile("Ask for food",Kind::request_food);
        item("Stop",{Kind::stop});
        item("Centre",{Kind::center});
        item("Toggle alarm",{Kind::alarm_toggle});
        item("Speech",{Kind::silly});
        return;
    }
    const bool queen_menu = g.player.type == 0x40 && !g.player.nest_started;
    WindowArt art(r,spider ? 32 : queen_menu ? 8 : 7);
    const auto& layout = art.win.objects.at(0).layout;
    const auto& image = std::get<resources::Picture>(r.ui(2,art.bitmap(1))).image;
    art.x = std::clamp(menu->x+layout[0],0,c.width-image.width);
    art.y = std::clamp(menu->y+layout[1],0,c.height-image.height);
    art.picture(c,1);
    std::size_t n = 2;
    auto item = [&](Command cmd) { bind(art.box(n++),cmd); };
    if (spider) {
        item({Kind::spider_target_begin_or_cancel});
        item({Kind::spider_hunt_toggle});
        item({Kind::exchange_begin_or_cancel});
    } else if (queen_menu) {
        item({Kind::queen_drop_or_lift});
        item({Kind::queen_become_worker});
    } else {
        item({Kind::recruit,5});
        item({Kind::recruit,10});
        item({Kind::release});
        item({Kind::release,1});
        item({Kind::exchange_begin_or_cancel});
    }
    item({Kind::help,0,0,Window::player_help});
}

std::optional<Point> Screen::patch(int x, int y) const {
    if (!yard || !zoom) return {};
    const int row = (y/zoom-top-67)/10;
    const int col = (x/zoom-left-169+10*row)/28;
    if (col < 0 || col >= 12 || row < 0 || row >= 16) return {};
    Point p;
    p[0] = i16::wrap(col);
    p[1] = i16::wrap(row);
    return p;
}

void Screen::click(std::vector<Command>& queue, int x, int y, bool action, bool context, Modifiers mods) {
    if (x < 0 || y < 0 || x >= width || y >= height) return;
    const int lx = x/zoom, ly = y/zoom;
    if (!popup && map_cell && x >= map_x && x < map_x+map_cell*(plane == 1 ? 128 : 64) &&
        y >= map_y && y < map_y+64*map_cell) {
        // MapAreaEvent keeps the Map in front until a double click. The
        // small inset on Edit returns directly to Edit after centering.
        if (!large_map) queue.push_back({Kind::open_view, 0, 0, Window::map});
        Command cmd{Kind::center_tile, i16::wrap((x-map_x)/map_cell), i16::wrap((y-map_y)/map_cell)};
        cmd.plane = plane;
        cmd.double_click = !large_map || action;
        queue.push_back(cmd);
        return;
    }
    for (const auto& b : buttons) {
        if (lx >= b.left && lx < b.right && ly >= b.y && ly < b.bottom) {
            popup = b.popup;
            if (popup) return;
            if (b.cmd.kind == Kind::cancel_popup) {
                show_menu = true;
                return;
            }
            if (b.cmd.kind == Kind::yard_place_queen && has_queens) {
                queen = !queen;
                return;
            }
            queen = false;
            auto cmd = b.cmd;
            // recon: DoHealthSetY, DoWarnSetB (src/ui/editor_menus.c)
            if (!menu && (cmd.kind == Kind::health_warning || cmd.kind == Kind::colony_health_warning))
                cmd.value = i16::wrap(b.bottom-ly)*100/i16::wrap(b.bottom-b.y);
            if (menu) {
                if (mods.shift && cmd.kind == Kind::recruit && cmd.value == 10) cmd.value = 1000;
                if (mods.alt && cmd.kind == Kind::spider_hunt_toggle) cmd.kind = Kind::spider_laser_toggle;
                queue.push_back({Kind::open_view, 0, 0, Window::edit});
                menu.reset();
            }
            queue.push_back(cmd);
            return;
        }
    }
    if (menu || popup) {
        popup = 0;
        menu.reset();
        return;
    }
    if (ly >= bar_y || large_map || (!yard && lx < edit_left)) return;
    if (controls != Window::other && colony_panel.contains(lx,ly)) {
        // recon: IsPointInIsoTri, BoundPointToTri (src/ui/colony_controls.c)
        const int dx = lx-triangle.x, dy = ly-triangle.y;
        const int w = triangle.w, h = triangle.h, mid = w/2;
        if (dy >= 0 && dy < h && dx >= mid*(h-dy)/h && dx <= mid+(w-mid)*dy/h) {
            Command cmd{controls == Window::caste ? Kind::caste_weights : Kind::behavior_weights};
            const int bounded = std::clamp(dx,mid*(h-1-dy)/(h-1),mid+(w-mid)*dy/(h-1));
            cmd.weights = weights(i16::wrap(bounded),i16::wrap(dy),i16::wrap(w),i16::wrap(h));
            queue.push_back(cmd);
        }
        return;
    }
    if (yard) {
        if (auto q = patch(x, y)) {
            Kind kind = action ? Kind::yard_transfer_patch : Kind::yard_select_patch;
            if (queen) {
                kind = Kind::yard_place_queen;
                queen = false;
            }
            if (relocate) kind = Kind::yard_relocate_after_death;
            queue.push_back({kind, (*q)[0], (*q)[1]});
        }
        return;
    }
    Command cmd{action ? Kind::dig : Kind::walk, cells.x + i16::wrap((x/zoom-left)/16),
                cells.y + i16::wrap((y/zoom-top)/16)};
    cmd.plane = plane;
    if (context) {
        menu = Menu{lx, ly, cmd, mods.control};
        return;
    }
    if (tool) {
        cmd.kind = *tool;
        cmd.reverse = action;
    } else if (exchange) {
        cmd.kind = Kind::exchange;
        cmd.allow_special_exchange = action;
    } else if (spider) cmd.kind = action || target ? Kind::spider_target : Kind::spider_walk;
    if (controls != Window::other)
        queue.push_back({Kind::open_view, 0, 0, Window::edit});
    queue.push_back(cmd);
}

void dispatch(Game& g, std::span<const Command> queue) {
    for (const auto& cmd : queue) {
        const bool focus = (cmd.kind == Kind::plane && cmd.window != Window::map) ||
            (cmd.kind >= Kind::focus_player && cmd.kind <= Kind::focus_red_queen);
        if (g.schedule.open(Window::yard) && cmd.kind == Kind::switch_primary) {
            apply_command(g,{Kind::return_patch});
            apply_command(g,cmd);
            continue;
        }
        if (cmd.kind == Kind::cheat && cmd.cheat >= Cheat::add_ants) {
            if (g.schedule.open(Window::yard)) apply_command(g, {Kind::return_patch});
            apply_command(g, {Kind::open_view, 0, 0, Window::map});
        }
        if (cmd.kind == Kind::yard_mating_flight || cmd.kind == Kind::yard_queen_placement_mode ||
            cmd.kind == Kind::yard_select_patch || cmd.kind == Kind::yard_transfer_patch ||
            cmd.kind == Kind::yard_place_queen || (cmd.kind == Kind::yard_mode && cmd.window == Window::yard)) {
            if (!g.schedule.open(Window::yard)) apply_command(g, {Kind::yard_mode});
            else if (g.schedule.windows.front() != Window::yard)
                apply_command(g, {Kind::open_view, 0, 0, Window::map});
        }
        const bool edit = focus || cmd.kind == Kind::minimap || cmd.kind == Kind::edit_scent ||
            cmd.kind == Kind::experiment_enter || cmd.kind == Kind::experiment_leave ||
            cmd.kind == Kind::experiment_select_tool;
        if (g.schedule.open(Window::yard) &&
            (edit || (cmd.kind == Kind::open_view && cmd.window != Window::map)))
            apply_command(g, {Kind::return_patch});
        if (cmd.kind == Kind::map_traces_toggle || cmd.kind == Kind::population || cmd.kind == Kind::map_mode) {
            if (g.schedule.open(Window::yard)) apply_command(g, {Kind::return_patch});
            apply_command(g, {Kind::open_view, 0, 0, Window::map});
        }
        if (edit)
            apply_command(g, {Kind::open_view, 0, 0, Window::edit});
        // processEdit admits only visible targets. Reveal extra tiles using
        // normal scroll commands, accounting for earlier input in this batch.
        const auto& v = g.view;
        if (cmd.kind != Kind::center_tile && cmd.plane == v.plane) {
            const i16 dx = cmd.value - v.origin[0], dy = cmd.y - v.origin[1];
            if (dx < 0 || dx >= v.columns) apply_command(g, {Kind::scroll, dx-v.columns/2});
            if (dy < 0 || dy >= v.rows) apply_command(g, {Kind::scroll, 0, dy-v.rows/2});
        }
        apply_command(g, cmd);
        if (cmd.kind == Kind::return_patch) apply_command(g, {Kind::open_view, 0, 0, Window::edit});
    }
}

}  // namespace simant::app
