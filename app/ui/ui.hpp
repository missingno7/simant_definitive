#pragma once
#include "text.hpp"
#include <clay.h>
#include <algorithm>
#include <deque>
#include <functional>
#include <optional>

namespace ui {
using Color = Clay_Color;
using Box = Clay_ElementDeclaration;
using Axis = Clay_SizingAxis;
inline constexpr Color night{20, 17, 14, 255}, panel{31, 27, 22, 255}, raised{43, 38, 31, 255},
    line{77, 69, 56, 255}, bone{239, 231, 214, 255}, muted{196, 186, 168, 255}, dim{151, 141, 125, 255},
    amber{255, 194, 26, 255}, red{255, 113, 89, 255}, green{121, 217, 96, 255}, blue{98, 184, 234, 255};
inline constexpr Axis grow = CLAY_SIZING_GROW(), fit = CLAY_SIZING_FIT();
inline constexpr Clay_ChildAlignment center{CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER};
inline Axis pixels(int n) {
    return CLAY_SIZING_FIXED(float(n));
}
inline bool contains(Rect r, Point p) {
    return SDL_PointInRect(&p, &r);
}
inline Point middle(Rect r) {
    return {r.x + r.w / 2, r.y + r.h / 2};
}
void fill(SDL_Renderer*, Rect, Color, int radius = 0, int border = 0);
void space();

enum class Role { button, icon, toggle, segment, tab, item, slider, menu, list, card, dock, tooltip };
enum class Action {
    next,
    previous,
    left,
    right,
    up,
    down,
    activate,
    cancel,
    hover,
    press,
    release,
    scroll,
    shortcut,
    context
};
struct Input {
    Action action;
    Point at{};
    int delta{};
    String key;
};
struct Widget {
    String id, label;
    Role role{Role::button};
    bool selected{}, disabled{};
    String tip;
    int value{}, minimum{}, maximum{};
    Rect rect{};
    bool hovered{}, pressed{}, focused{}, interactive{};
};
struct Label {
    String text;
    Rect rect;
    int layer;
};

class Ui {
public:
    explicit Ui(SDL_Renderer*);
    ~Ui();
    SDL_Renderer* renderer;
    Text fonts;
    Strings tr;
    int width{}, height{}, scale{100};
    uint16_t px(int n) const { return uint16_t((n * scale + 50) / 100); }
    Axis fixed(int n) const { return pixels(px(n)); }
    bool compact() const { return width < px(1550); }

    void begin();
    void end();
    void paint();
    Box row(Axis width = fit, Axis height = fit, int gap = 0, int padding = 0) const;
    Box column(Axis width = fit, Axis height = fit, int gap = 0, int padding = 0) const;
    Box floating(Box, Point, int layer = 1) const;
    void text(const String&, int size = 15, Color = bone, bool bold = false);
    void paragraph(const String&, int maxWidth, int size = 16, Color = muted);
    using Draw = std::function<void(Rect)>;
    void canvas(Axis width, Axis height, Draw);
    Box control(Widget, Box, Color background = raised);
    void button(Widget, Axis width = fit, int height = 36, int pad = 12, String key = {});
    void icon(Widget, String symbol);
    void choices(Role, const std::vector<String>& keys, const String& selected);
    void list(String id, String label, const std::vector<String>& items, int page, int pageSize);
    void slider(String id, String label, int value, int minimum, int maximum);
    Box card(String id, String label, int width, Role = Role::card);
    Box dock(String label, int width, float progress);
    Box menu(String label, Point anchor, int width, int rows, int offset);
    void tooltip();
    void modal();
    const Widget* find(const String& id) const;
    const Widget* hit(Point) const;
    const std::deque<Widget>& widgets() const { return controls; }
    const std::vector<Label>& labels() const { return lines; }
    String focus, hot, down;
    bool keyboard{};
    int hoverMs{};
    bool animate(int milliseconds);
    // A nonempty result is the activated widget ID. Sliders return their new value too.
    String input(Input, int& value);

private:
    std::vector<char> memory;
    Clay_Context* context;
    Clay_RenderCommandArray commands{};
    std::deque<Draw> drawings;
    std::deque<Widget> controls;
    std::vector<Label> lines;
    int layer{};
    Rect tipAnchor{};
    int sliderLeft{}, sliderWidth{};
    Box identify(Widget, Box, bool interactive);
    void navigate(Action);
};
} // namespace ui
