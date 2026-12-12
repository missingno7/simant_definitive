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
// Our control is 120 by 72 logical pixels. The command carries the three
// unsigned fractions, in apex, left, right order.
Array<u16, 3> weights(i16 dx, i16 dy) {
    Array<u16, 3> result;
    auto& apex = result[0];
    auto& right = result[2];
    if (u16(dy) <= 70) apex = i32(70-dy) * 65535 / 70;
    const u16 inset = u32(apex) * 60 / 65535;
    const i16 row = 120 - inset*2;
    if (row <= 2) return result;
    dx -= i16(inset);
    if (dx >= row-2) right = u16{65535} - apex;
    else if (dx > 2) right = (i32{65535}-apex) * dx / (row-2);
    result[1] = u16{65535}-right-apex;
    return result;
}

constexpr int triangle_x = 33, triangle_y = 63;

}  // namespace

void Screen::draw(const Game& g, const Renderer& r, int w, int h) {
    width = w;
    height = h;
    const auto& v = g.view;
    plane = v.plane;
    yard = g.schedule.open(Window::yard);
    relocate = g.schedule.relocating;
    queen = g.controls.lay_down_queen != 0;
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
    zoom = w >= 800 && h >= 580 ? 2 : 1;
    zoom = std::max({zoom, (w+world*16-1)/(world*16), (h+1023)/1024});
    if (yard) zoom = std::max(1, std::min(w/550, h/(226+r.height()+8)));

    auto dest = buffer(frame, w, h);
    const int lw = (w+zoom-1)/zoom, lh = (h+zoom-1)/zoom;
    auto canvas = buffer(logical, lw, lh);
    const int bh = r.height()+8;
    bar_y = std::max(1, lh-bh);
    if (yard) {
        left = (lw-514)/2+2;
        top = (bar_y-226)/2;
        canvas.fill(0, 0, lw, lh, r.colour(15));
        r.draw(canvas, scene::yard(g, v.yard_mode, queen ? hover : std::nullopt), {Space::yard, left, top});
        if (auto prompt = scene::edit_ribbon(g,{0,0,32,1}))
            r.draw(canvas, {*prompt}, {Space::edit, left, std::max(0,top-18)});
    } else {
        const int cols = (lw+15)/16, rows = (bar_y+15)/16;
        const int x = origin(v.origin[0].raw(), v.columns.raw(), cols, world);
        const int y = origin(v.origin[1].raw(), v.rows.raw(), rows, 64);
        cells = {i16::wrap(x), i16::wrap(y), i16::wrap(cols), i16::wrap(rows)};
        left = (lw-cols*16) / 2;
        if (!x) left = 0;
        else if (x + cols == world) left = lw-cols*16;
        top = 0;
        if (y + rows == 64) top = std::max(-4, bar_y-rows*16);
        r.draw(canvas, edit_scene(g, cells), {Space::edit, left-x*16, top-y*16});
    }

    buttons.clear();
    canvas.fill(0, bar_y, lw, bh, r.colour(15));
    int bx = 4;
    int by = bar_y;
    auto button = [&](std::string_view label, Command cmd, bool active) {
        if (by == bar_y && lw < 526) {
            if (label == "1 Surface") label = "1";
            if (label == "2 Black") label = "2";
            if (label == "3 Red") label = "3";
            if (label == "B Tasks") label = "B";
            if (label == "C Caste") label = "C";
            if (label == "Normal") label = "Norm";
        }
        const int size = r.width(label)+10;
        if (active) canvas.fill(bx, by+2, size, bh-4, r.colour(1));
        r.text(canvas, bx+5, by+4, label, r.colour(active ? 15 : 0));
        buttons.push_back({bx, bx+size, by, by+bh, cmd});
        bx += size+2;
    };
    if (yard) {
        button("Y Edit", {Kind::return_patch}, false);
        button("Yard", {Kind::yard_mode, 0, 0, Window::yard}, v.yard_mode == 0);
        button("House", {Kind::yard_mode, 1, 0, Window::yard}, v.yard_mode == 1);
        button("Colonies", {Kind::yard_mode, 2, 0, Window::yard}, v.yard_mode == 2);
    } else {
        button("1 Surface", {Kind::plane, 1}, plane == 1);
        button("2 Black", {Kind::plane, 2}, plane == 2);
        button("3 Red", {Kind::plane, 3}, plane == 3);
        button("Y Yard", {Kind::yard_mode, 0}, false);
    }
    bx += 6;
    button(g.clocks.paused ? "Resume" : "Pause", {Kind::pause}, g.clocks.paused != 0);
    button("Slow", {Kind::speed, 0}, g.clocks.speed == 0);
    button("Normal", {Kind::speed, 1}, g.clocks.speed == 1);
    button("Fast", {Kind::speed, 2}, g.clocks.speed == 2);
    button("Ultra", {Kind::speed, 3}, g.clocks.speed == 3);
    controls = Window::other;
    if (yard) {
        button("Graph", {Kind::yard_mode, 3, 0, Window::yard}, v.yard_mode == 3);
        button("Flight", {Kind::yard_mating_flight}, false);
        button("Queen " + std::to_string(g.black.stored_queens.raw()),
               {Kind::yard_queen_placement_mode, queen ? i16{0} : i16{1}}, queen);
    }
    if (!yard) {
        Window front = Window::other;
        if (!g.schedule.windows.empty()) front = g.schedule.windows.front();
        if (front == Window::behavior || front == Window::caste) controls = front;
        button("Home", {Kind::focus_player}, false);
        button("B Tasks", {Kind::open_view, 0, 0, Window::behavior}, controls == Window::behavior);
        button("C Caste", {Kind::open_view, 0, 0, Window::caste}, controls == Window::caste);
    }
    if (relocate) {
        buttons.clear();
        r.text(canvas, 8, bar_y+4, "Select a black colony to continue", r.colour(1));
    } else {
        const int size = r.width("Menu")+14;
        canvas.fill(lw-size, bar_y, size, bh, r.colour(1));
        r.text(canvas, lw-size+6, bar_y+4, "Menu", r.colour(15));
        buttons.push_back({lw-size, lw, bar_y, lh, {Kind::cancel_popup}});
    }
    if (controls != Window::other) {
        const bool caste = controls == Window::caste;
        const auto& a = caste ? g.controls.caste : g.controls.activity;
        canvas.fill(7, 7, 172, 150, r.colour(12));
        canvas.fill(8, 8, 170, 148, r.colour(15));
        r.text(canvas, 14, 14, caste ? "Caste" : "Behaviour", r.colour(1));
        bx = 155;
        by = 10;
        button("X", {Kind::open_view, 0, 0, Window::edit}, false);
        bx = 10;
        by = 27;
        button("Auto", {caste ? Kind::caste_automatic : Kind::behavior_automatic,
                        a.automatic ? i16{0} : i16{1}}, a.automatic != 0);
        for (i16 i = 0; i < 3; ++i)
            button("Set " + std::to_string(i.raw()+1),
                   {caste ? Kind::caste_preset : Kind::behavior_preset, i}, a.preset == i && !a.automatic);
        bx = 88;
        by = 10;
        button(a.display_percent ? "Percent" : "Count",
               {caste ? Kind::caste_display_toggle : Kind::behavior_display_toggle}, false);
        const auto values = control_labels(g, controls);
        auto label = [&](std::string name, std::size_t i, int cx, int cy) {
            name += " " + std::to_string(values[i].raw()) + (a.display_percent ? "%" : "");
            r.text(canvas, cx-r.width(name)/2, cy, name, r.colour(0));
        };
        label(caste ? "Reproductive" : "Forage", 0, 93, 49);
        label(caste ? "Worker" : "Dig", 1, 49, 141);
        label(caste ? "Soldier" : "Nest", 2, 136, 141);
        for (int j = 0; j <= 70; ++j) {
            const int half = j*60/70;
            canvas.fill(triangle_x+60-half, triangle_y+j, half*2+1, 1, r.colour(7));
        }
        const int px = triangle_x + (60*a.levels[0].raw()+120*a.levels[2].raw())/65535;
        const int py = triangle_y + 70 - 70*a.levels[0].raw()/65535;
        canvas.fill(px-3, py-3, 7, 7, r.colour(15));
        canvas.fill(px-2, py-2, 5, 5, r.colour(1));
    }
    if (yard || (menu && menu->tile.plane != plane)) menu.reset();
    if (menu) draw_menu(canvas, r);
    scale(dest, canvas, zoom);

    map_cell = 0;
    if (!yard && !menu && g.schedule.open(Window::map) && v.mode) {
        const bool large = !g.schedule.windows.empty() && g.schedule.windows.front() == Window::map;
        map_cell = w >= 800 ? 2 : 1;
        if (large) map_cell = 4;
        const int mw = world * map_cell, mh = 64 * map_cell;
        map_x = w-mw-8;
        map_y = bar_y*zoom-mh-8;
        if (large) {
            map_x = (w-mw)/2;
            map_y = (bar_y*zoom-mh)/2;
        }
        auto map = buffer(panel, mw, mh);
        r.draw(map, scene::map(g, v.mode, cells), {Space::map, 0, 0, map_cell});
        dest.fill(map_x-3, map_y-3, mw+6, mh+6, r.colour(15));
        dest.fill(map_x-1, map_y-1, mw+2, mh+2, r.colour(0));
        scale(dest, map, 1, map_x, map_y);
    }
}

void Screen::draw_menu(Canvas c, const Renderer& r) {
    buttons.clear();
    const int row = r.height()+5;
    const int x = std::clamp(menu->x, 0, std::max(0, c.width-266));
    const int y = std::clamp(menu->y, 0, std::max(0, c.height-row*14-6));
    c.fill(x, y, 266, row*14+6, r.colour(12));
    c.fill(x+1, y+1, 264, row*14+4, r.colour(15));
    int bx = x+4, by = y+3;
    auto item = [&](std::string_view label, Command cmd) {
        r.text(c, bx+3, by+2, label, r.colour(0));
        buttons.push_back({bx, bx+128, by, by+row, cmd});
        by += row;
    };
    auto tile = [&](std::string_view label, Kind kind, bool retain = false) {
        Command cmd = menu->tile;
        cmd.kind = kind;
        cmd.retain_load = retain;
        item(label, cmd);
    };
    r.text(c, bx+3, by+2, "Tile " + std::to_string(menu->tile.value.raw()) + ", " +
           std::to_string(menu->tile.y.raw()), r.colour(1));
    by += row;
    tile("Walk", Kind::walk);
    tile("Dig", Kind::dig);
    tile("Pick up", Kind::pick_up);
    tile("Drop", Kind::drop);
    tile("Retain load", Kind::drop, true);
    tile("Attack", Kind::attack);
    tile("Ask for food", Kind::request_food);
    item("Exchange / cancel", {Kind::exchange_begin_or_cancel});
    item("Queen lift / drop", {Kind::queen_drop_or_lift});
    item("Become worker", {Kind::queen_become_worker});
    item("Spider target / cancel", {Kind::spider_target_begin_or_cancel});
    item("Spider hunt", {Kind::spider_hunt_toggle});
    item("Spider laser", {Kind::spider_laser_toggle});
    bx += 130;
    by = y+3;
    r.text(c, bx+3, by+2, "Player", r.colour(1));
    by += row;
    item("Stop", {Kind::stop});
    item("Centre", {Kind::center});
    item("Recruit 5", {Kind::recruit, 5});
    item("Recruit 10", {Kind::recruit, 10});
    item("Recruit all", {Kind::recruit, 1000});
    item("Release half", {Kind::release});
    item("Release all", {Kind::release, 1});
    item("Toggle alarm", {Kind::alarm_toggle});
    item("Toggle speech", {Kind::silly});
    for (bool colony : {false, true}) {
        r.text(c, bx+3, by+2, colony ? "Colony warning %" : "Health warning %", r.colour(1));
        by += row;
        for (i16 percent = 0; percent <= 100; percent += 25) {
            const int pos = bx+percent.raw();
            r.text(c, pos+3, by+2, std::to_string(percent.raw()), r.colour(0));
            buttons.push_back({pos, pos+25, by, by+row,
                               {colony ? Kind::colony_health_warning : Kind::health_warning, percent}});
        }
        by += row;
    }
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

void Screen::click(std::vector<Command>& queue, int x, int y, bool action, bool context) {
    if (x < 0 || y < 0 || x >= width || y >= height) return;
    const int lx = x/zoom, ly = y/zoom;
    if (map_cell && x >= map_x && x < map_x+map_cell*(plane == 1 ? 128 : 64) &&
        y >= map_y && y < map_y+64*map_cell) {
        queue.push_back({Kind::open_view, 0, 0, Window::map});
        Command cmd{Kind::center_tile, i16::wrap((x-map_x)/map_cell), i16::wrap((y-map_y)/map_cell)};
        cmd.plane = plane;
        cmd.double_click = true;
        queue.push_back(cmd);
        return;
    }
    if (!menu && !relocate && ly >= bar_y) {
        for (const auto& b : buttons)
            if (b.cmd.kind == Kind::cancel_popup && lx >= b.left && lx < b.right) {
                show_menu = true;
                return;
            }
    }
    for (const auto& b : buttons) {
        if (lx >= b.left && lx < b.right && ly >= b.y && ly < b.bottom) {
            if (menu) {
                queue.push_back({Kind::open_view, 0, 0, Window::edit});
                menu.reset();
            }
            queue.push_back(b.cmd);
            return;
        }
    }
    if (menu) {
        menu.reset();
        return;
    }
    if (ly >= bar_y) return;
    if (controls != Window::other && lx >= 7 && lx < 179 && ly >= 7 && ly < 157) {
        const int dx = lx-triangle_x, dy = ly-triangle_y;
        if (dy >= 0 && dy <= 70 && std::abs(dx-60) <= dy*60/70) {
            Command cmd{controls == Window::caste ? Kind::caste_weights : Kind::behavior_weights};
            cmd.weights = weights(i16::wrap(dx), i16::wrap(dy));
            queue.push_back(cmd);
        }
        return;
    }
    if (yard) {
        if (auto q = patch(x, y)) {
            Kind kind = action ? Kind::yard_transfer_patch : Kind::yard_select_patch;
            if (queen) kind = Kind::yard_place_queen;
            if (relocate) kind = Kind::yard_relocate_after_death;
            queue.push_back({kind, (*q)[0], (*q)[1]});
        }
        return;
    }
    Command cmd{action ? Kind::dig : Kind::walk, cells.x + i16::wrap((x/zoom-left)/16),
                cells.y + i16::wrap((y/zoom-top)/16)};
    cmd.plane = plane;
    if (context) {
        menu = Menu{lx, ly, cmd};
        return;
    }
    if (tool) {
        cmd.kind = *tool;
        cmd.reverse = action;
    } else if (exchange) {
        cmd.kind = Kind::exchange;
        cmd.allow_special_exchange = action;
    } else if (spider) cmd.kind = action || target ? Kind::spider_target : Kind::spider_walk;
    if (controls != Window::other || map_cell == 4)
        queue.push_back({Kind::open_view, 0, 0, Window::edit});
    queue.push_back(cmd);
}

void dispatch(Game& g, std::span<const Command> queue) {
    for (const auto& cmd : queue) {
        const bool focus = cmd.kind == Kind::plane ||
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
