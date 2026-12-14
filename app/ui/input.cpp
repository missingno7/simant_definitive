#include "ui.hpp"
#include <limits>

namespace ui {
const Widget* Ui::find(const String& id) const {
    for (auto& w : controls)
        if (w.id == id) return &w;
    return nullptr;
}

const Widget* Ui::hit(Point point) const {
    for (auto i = controls.rbegin(); i != controls.rend(); ++i)
        if (i->interactive && contains(i->rect, point) &&
            (i->owner < 0 || !childAt || childAt(point) == i->owner)) return &*i;
    return nullptr;
}

bool Ui::animate(int ms) {
    int before = hoverMs;
    hoverMs = std::min(1000, hoverMs + ms);
    return (!hot.empty() || keyboard) && (before < 120 || (before < 400 && hoverMs >= 400));
}

void Ui::navigate(Action action) {
    std::vector<const Widget*> order;
    for (auto& w : controls)
        if (w.interactive) order.push_back(&w);
    if (order.empty()) return;
    auto current = std::ranges::find(order, find(focus));
    bool back = action == Action::previous || action == Action::up || action == Action::left;
    if (current == order.end())
        focus = (back ? order.back() : order.front())->id;
    else if (action == Action::next || action == Action::previous) {
        if (back)
            focus = (current == order.begin() ? order.back() : *std::prev(current))->id;
        else
            focus = (std::next(current) == order.end() ? order.front() : *std::next(current))->id;
    } else {
        auto here = middle((*current)->rect);
        int best = std::numeric_limits<int>::max();
        for (auto w : order) {
            auto p = middle(w->rect);
            int dx = p.x - here.x, dy = p.y - here.y;
            if (action == Action::up || action == Action::down) std::swap(dx, dy);
            if (back) dx = -dx;
            int score = dx + 3 * std::abs(dy);
            if (dx > 0 && score < best) {
                best = score;
                focus = w->id;
            }
        }
    }
}

String Ui::input(Input in, int& value) {
    auto action = in.action;
    if (action == Action::press || action == Action::release || action == Action::hover ||
        action == Action::scroll) {
        auto w = hit(in.at);
        String id = w ? w->id : "";
        if (id != hot || keyboard) hoverMs = 0;
        hot = id;
        keyboard = false;
        if (action == Action::press) down = focus = id;
        String capture = down;
        if (action == Action::release) down.clear();
        if (action == Action::scroll) capture = id;
        w = find(capture);
        if (!w || w->disabled || !w->interactive) return {};
        if (w->role == Role::slider) {
            if (action == Action::scroll)
                value = std::clamp(w->value + in.delta, w->minimum, w->maximum);
            else {
                // Rescaling the dock under the pointer must not move the captured endpoints.
                if (action == Action::press) {
                    sliderLeft = w->rect.x + px(20);
                    sliderWidth = std::max(1, w->rect.w - px(40));
                }
                int offset = std::clamp(in.at.x - sliderLeft, 0, sliderWidth);
                value = w->minimum + (offset * (w->maximum - w->minimum) + sliderWidth / 2) / sliderWidth;
            }
            return capture;
        }
        if (action == Action::release && capture == id) return id;
    } else {
        keyboard = true;
        hoverMs = 0;
        auto w = find(focus);
        if (w && w->interactive && !w->disabled) {
            if (w->role == Role::slider && (action == Action::left || action == Action::right)) {
                value = std::clamp(w->value + (action == Action::left ? -1 : 1), w->minimum, w->maximum);
                return w->id;
            }
            if (action == Action::activate && w->role != Role::slider) return w->id;
        }
        if (action != Action::activate) navigate(action);
    }
    return {};
}
} // namespace ui
