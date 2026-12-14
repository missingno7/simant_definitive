#include "ui.hpp"

namespace ui {
Box Ui::identify(Widget w, Box box, bool interactive) {
    if (find(w.id)) throw std::logic_error("Duplicate widget " + w.id);
    box.id = CLAY_IDI("widget", uint32_t(controls.size()));
    w.interactive = interactive;
    w.owner = owner;
    w.focused = keyboard && w.id == focus;
    w.hovered = !keyboard && w.id == hot;
    w.pressed = w.id == down && w.hovered;
    controls.push_back(std::move(w));
    return box;
}

Box Ui::control(Widget widget, Box box, Color bg) {
    box = identify(std::move(widget), box, true);
    auto& w = controls.back();
    Color border = line;
    if (w.disabled)
        bg = night;
    else if (w.pressed) {
        bg = w.selected ? blue : Color{53, 69, 77, 255};
        border = blue;
    }
    else {
        if (w.selected) bg = w.role == Role::item ? amber : bone;
        if (w.hovered) {
            float t = std::min(1.f, float(hoverMs) / 115.f);
            auto mix = [t](float a, float b) { return a + (b - a) * t; };
            Color target = w.selected ? Color{255, 252, 239, 255} : Color{82, 71, 55, 255};
            bg = {mix(bg.r, target.r), mix(bg.g, target.g), mix(bg.b, target.b), 255};
            border = muted;
        }
    }
    box.backgroundColor = bg;
    box.cornerRadius = CLAY_CORNER_RADIUS(float(px(6)));
    box.border = {w.focused ? blue : border, CLAY_BORDER_OUTSIDE(px(w.focused ? 3 : 1))};
    return box;
}

void Ui::button(Widget w, Axis widthPx, int h, int pad, String key) {
    auto b = row(widthPx, fixed(h), 8, pad);
    b.layout.childAlignment = center;
    bool active = w.selected;
    Color ink = w.disabled ? dim : active ? night : bone;
    Color bg = w.role == Role::segment || w.role == Role::tab ? night : raised;
    CLAY (control(w, b, bg)) {
        text(w.label, compact() ? 14 : 15, ink, true);
        if (!key.empty()) {
            auto cap = row(fit, fixed(21), 0, 5);
            cap.backgroundColor = night;
            cap.cornerRadius = CLAY_CORNER_RADIUS(float(px(4)));
            CLAY (cap) {
                text(key, 13, muted, true);
            }
        }
    }
}

void Ui::icon(Widget w, String symbol) {
    w.role = Role::icon;
    if (w.tip.empty()) w.tip = w.label;
    auto b = row(fixed(36), fixed(34));
    b.layout.childAlignment = center;
    CLAY (control(w, b)) {
        text(symbol, 19, w.disabled ? dim : bone, true);
    }
}

void Ui::choices(Role role, const std::vector<String>& keys, const String& selected) {
    CLAY (row(fit, fit, 2)) {
        for (auto& key : keys)
            button({key, tr(key), role, key == selected}, fit, 34, compact() ? 7 : 14);
    }
}

void Ui::slider(String id, String label, int value, int minimum, int maximum) {
    auto b = row(grow, fixed(46), 12, 12);
    CLAY (control({id, label, Role::slider, false, minimum == maximum, {}, value, minimum, maximum}, b)) {
        canvas(grow, fixed(16), [=, this](Rect r) {
            int x = r.x + (r.w - px(16)) * (value - minimum) / std::max(1, maximum - minimum);
            fill(renderer, {r.x, r.y + px(6), r.w, px(4)}, line, px(2));
            fill(renderer, {r.x, r.y + px(6), x - r.x + px(8), px(4)}, blue, px(2));
            fill(renderer, {x, r.y, px(16), px(16)}, bone, px(8));
        });
    }
}
} // namespace ui
