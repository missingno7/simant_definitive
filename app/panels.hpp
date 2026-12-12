#pragma once

#include "view.hpp"
#include "simant/observe.hpp"

namespace simant::app {

enum class Page { play, chooser, menu, scents, tools, cheats, help, about,
                  decision, overwrite, quit, save, load, message, picture, end, score,
                  population, minimap, history, info, popup, inspect };

std::string caption(const Game&, const render::Renderer&);
void draw_panel_sample(std::string_view name, Screen&, Game& sample, const render::Renderer&);

struct Choice {
    Page page{Page::play};
    Command command{Kind::cancel_popup};
};

struct Panel {
    struct Button {
        int x, y, w, h;
        Choice choice;
    };
    Page page{Page::play};
    std::vector<Button> buttons;
    std::vector<render::Pixel> pixels;
    int x{}, y{}, scale{}, focus{}, offset{};
    bool inspecting{};
    std::optional<InspectionText> sample_inspection{};
    Request wait{};
    Window help{Window::other};
    std::string message;
    std::array<bool, 8> occupied{};
    i16 popup{};
    int slot{}, column{}, submenu{};
    std::vector<Box> titles;
    void draw_menu(Screen&, const Game&, const render::Renderer&);
    bool menu_title(int px,int py);
    void next_title(int step);
    bool expand_tool();
    std::optional<Box> anchor;
    void bind(Box b, Choice choice) { buttons.push_back({b.x,b.y,b.w,b.h,choice}); }
    bool saved{};
    void draw(Screen&, const Game&, const render::Renderer&, int ticks = 0);
    std::optional<int> hit(int px, int py) const;
    Command move(int direction);
    bool select_slot(int index);
    Choice selected() const;
    Choice escape() const;
};

}  // namespace simant::app
