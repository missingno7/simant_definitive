#pragma once

#include "simant/render.hpp"
#include "simant/session.hpp"
#include "window.hpp"

namespace simant::app {

using Kind = Command::Kind;

struct Modifiers { bool shift{}, alt{}, control{}; };

struct Screen {
    std::vector<render::Pixel> frame, logical, panel;
    int logical_width{}, logical_height{};
    int width{}, height{}, zoom{}, left{}, top{}, map_x{}, map_y{}, map_cell{}, bar_y{};
    scene::Rect cells{};
    i16 plane{};
    bool yard{}, relocate{}, queen{}, show_menu{}, spider{}, exchange{}, target{}, large_map{};
    Box triangle{}, colony_panel{}, map_strip{};
    int popup{}, edit_left{};
    bool has_queens{};
    std::optional<Kind> tool;
    std::optional<Point> hover;
    std::optional<Point> patch(int x, int y) const;
    Window controls{Window::other};
    struct Menu { int x, y; Command tile; bool shortcuts; };
    std::optional<Menu> menu;
    struct Button { int left, right, y, bottom; Command cmd; int popup{}; };
    std::vector<Button> buttons;

    void draw(const Game&, const render::Renderer&, int w, int h, Window help = Window::other);
    void bind(Box, Command, int popup_id = 0);
    void draw_popup(render::Canvas, const render::Renderer&, const Game&, int focus = -1);
    void click(std::vector<Command>&, int x, int y, bool action, bool context = false, Modifiers = {});
    void draw_menu(render::Canvas, const render::Renderer&, const Game&);
};

int view_zoom(int width, int height, int world, bool fixed);

void dispatch(Game&, std::span<const Command>);

}  // namespace simant::app
