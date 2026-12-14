#include "ui.hpp"

namespace ui {
Box Ui::card(String id, String label, int w, Role role) {
    auto b = column(fixed(w), fit, 16, 24);
    b.backgroundColor = panel;
    b.border = {line, CLAY_BORDER_OUTSIDE(px(1))};
    b.cornerRadius = CLAY_CORNER_RADIUS(float(px(14)));
    return identify({id, label, role}, b, false);
}

Box Ui::dock(String label, int w, float progress) {
    auto b = card("dock", label, w, Role::dock);
    b.layout.sizing.height = grow;
    b.cornerRadius = {};
    b.layout.childGap = px(11);
    b.layout.padding.top = px(24 + int(14 * (1 - progress) * (1 - progress)));
    b.backgroundColor = {31, 27, 22, 210 + 45 * progress};
    return b;
}

Box Ui::menu(String label, Point p, int w, int rows, int offset) {
    auto b = card("context", label, w, Role::menu);
    b.layout.childGap = px(4);
    b.layout.padding = CLAY_PADDING_ALL(px(8));
    int x = p.x + px(w + 8) + offset < width ? p.x + offset : p.x - px(w) - offset;
    int h = px(60 + rows * 42);
    return floating(b, {std::max(int(px(8)), x), std::clamp(p.y - px(18), int(px(8)), height - h)}, 3);
}

void Ui::list(String id, String label, const std::vector<String>& items, int page, int pageSize) {
    auto b = identify({id, label, Role::list}, column(grow, fit, 4), false);
    CLAY (b) {
        for (int i = page * pageSize; i < std::min((page + 1) * pageSize, int(items.size())); ++i)
            button({id + std::to_string(i), items[size_t(i)], Role::item}, grow);
    }
}

void Ui::tooltip() {
    auto w = find(keyboard ? focus : hot);
    if (!w || w->tip.empty() || !down.empty() || hoverMs < 400 || !w->interactive) return;
    auto p = tipAnchor;
    if (!p.w) return;
    int x = std::clamp(p.x, int(px(8)), width - px(320));
    int y = p.y < height / 2 ? p.y + p.h + px(8) : p.y - px(92);
    auto tip = card("tip", w->label, 310, Role::tooltip);
    tip.layout.padding = CLAY_PADDING_ALL(px(12));
    tip.border.color = muted;
    ++layer;
    CLAY (floating(tip, {x, y}, 5)) {
        paragraph(w->tip, px(284), 15, bone);
    }
}

void Ui::modal() {
    for (auto& w : controls)
        w.interactive = false;
    ++layer;
}
} // namespace ui
