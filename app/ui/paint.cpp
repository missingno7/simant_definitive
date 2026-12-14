#include "ui.hpp"
#include <cmath>

namespace ui {
void fill(SDL_Renderer* r, Rect b, Color c, int radius, int stroke) {
    if (b.w <= 0 || b.h <= 0) return;
    check(SDL_SetRenderDrawColor(r, Uint8(c.r), Uint8(c.g), Uint8(c.b), Uint8(c.a)));
    auto rect = [&](int x, int y, int w, int h) {
        SDL_FRect f{float(b.x + x), float(b.y + y), float(w), float(h)};
        if (w > 0 && h > 0) check(SDL_RenderFillRect(r, &f));
    };
    int cap = std::min({std::max(radius, stroke), b.w / 2, b.h / 2});
    if (stroke && radius == 0) {
        rect(0, 0, b.w, stroke);
        rect(0, b.h - stroke, b.w, stroke);
        rect(0, stroke, stroke, b.h - 2 * stroke);
        rect(b.w - stroke, stroke, stroke, b.h - 2 * stroke);
        return;
    }
    if (stroke) {
        rect(0, cap, stroke, b.h - 2 * cap);
        rect(b.w - stroke, cap, stroke, b.h - 2 * cap);
    } else
        rect(0, cap, b.w, b.h - 2 * cap);
    for (int i = 0; i < cap; ++i) {
        double dy = cap - i - .5;
        auto inset = [&](int rad) { return cap - int(std::round(std::sqrt(rad * rad - dy * dy))); };
        int left = inset(cap);
        for (int y : {i, b.h - 1 - i}) {
            if (!stroke || i < stroke)
                rect(left, y, b.w - 2 * left, 1);
            else {
                int edge = inset(cap - stroke);
                rect(left, y, edge - left, 1);
                rect(b.w - edge, y, edge - left, 1);
            }
        }
    }
}

void Ui::paint() {
    lines.clear();
    for (int i = 0; i < commands.length; ++i) {
        auto& cmd = commands.internalArray[i];
        auto b = cmd.boundingBox;
        Rect r{int(std::round(b.x)), int(std::round(b.y)), int(std::round(b.width)),
               int(std::round(b.height))};
        auto& data = cmd.renderData;
        switch (cmd.commandType) {
        case CLAY_RENDER_COMMAND_TYPE_RECTANGLE:
            fill(renderer, r, data.rectangle.backgroundColor, int(data.rectangle.cornerRadius.topLeft));
            break;
        case CLAY_RENDER_COMMAND_TYPE_BORDER:
            fill(renderer, r, data.border.color, int(data.border.cornerRadius.topLeft),
                 data.border.width.left);
            break;
        case CLAY_RENDER_COMMAND_TYPE_CUSTOM:
            (*static_cast<Draw*>(data.custom.customData))(r);
            break;
        default:
            throw std::logic_error("Unsupported Clay paint command");
        }
    }
    check(SDL_RenderPresent(renderer));
}
} // namespace ui
