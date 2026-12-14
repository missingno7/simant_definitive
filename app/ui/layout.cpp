#include "ui.hpp"
#include <sstream>
#include <cmath>

namespace ui {
Ui::Ui(SDL_Renderer* r) : renderer(r), fonts(r), memory(Clay_MinMemorySize()) {
    context = Clay_Initialize(
        Clay_CreateArenaWithCapacityAndMemory(memory.size(), memory.data()), {1, 1}, {[](Clay_ErrorData e) {
            throw std::runtime_error(String(e.errorText.chars, size_t(e.errorText.length)));
        }});
    check(SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND));
}

Ui::~Ui() {
    Clay_SetCurrentContext(nullptr);
}

void Ui::begin() {
    Clay_SetCurrentContext(context);
    Clay_SetLayoutDimensions({float(width), float(height)});
    auto previous = find(keyboard ? focus : hot);
    tipAnchor = previous ? previous->rect : Rect{};
    controls.clear();
    drawings.clear();
    layer = 0;
    Clay_BeginLayout();
}

void Ui::end() {
    commands = Clay_EndLayout();
    unsigned index = 0;
    for (auto& w : controls) {
        auto data = Clay_GetElementData(CLAY_IDI("widget", index++));
        if (!data.found) throw std::logic_error("Missing layout for " + w.id);
        auto b = data.boundingBox;
        w.rect = {int(std::round(b.x)), int(std::round(b.y)), int(std::round(b.width)),
                  int(std::round(b.height))};
    }
}

Box Ui::row(Axis w, Axis h, int gap, int pad) const {
    Box b{};
    b.layout.sizing = {w, h};
    b.layout.childGap = px(gap);
    b.layout.padding = {px(pad), px(pad), 0, 0};
    b.layout.childAlignment.y = CLAY_ALIGN_Y_CENTER;
    return b;
}

Box Ui::column(Axis w, Axis h, int gap, int pad) const {
    auto b = row(w, h, gap, pad);
    b.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
    b.layout.childAlignment.y = CLAY_ALIGN_Y_TOP;
    b.layout.padding.top = b.layout.padding.bottom = px(pad);
    return b;
}

Box Ui::floating(Box b, Point p, int z) const {
    b.floating.offset = {float(p.x), float(p.y)};
    b.floating.zIndex = int16_t(z);
    b.floating.attachTo = CLAY_ATTACH_TO_ROOT;
    return b;
}

void space() {
    CLAY ({.layout = {.sizing = {grow, grow}}}) {
    }
}

void Ui::canvas(Axis w, Axis h, Draw draw) {
    auto b = row(w, h);
    b.custom.customData = &drawings.emplace_back(std::move(draw));
    CLAY (b) {
    }
}

// Keep the shaped run intact. Clay sizes the box using exactly the run SDL_ttf paints.
void Ui::text(const String& s, int size, Color ink, bool bold) {
    if (s.empty()) return;
    int heightPx = px(size);
    Point m = fonts.measure(s, heightPx, bold);
    canvas(pixels(m.x), pixels(m.y), [=, this, depth = layer](Rect r) {
        lines.push_back({s, {r.x, r.y, m.x, m.y}, depth});
        fonts.draw(s, heightPx, bold, {r.x, r.y}, {Uint8(ink.r), Uint8(ink.g), Uint8(ink.b), 255});
    });
}

void Ui::paragraph(const String& s, int maxWidth, int size, Color ink) {
    std::istringstream words(s);
    String run;
    CLAY (column()) {
        for (String word; words >> word;) {
            String next = run.empty() ? word : run + " " + word;
            if (!run.empty() && fonts.measure(next, px(size), false).x > maxWidth) {
                text(run, size, ink);
                run = word;
            } else
                run = next;
        }
        text(run, size, ink);
    }
}
} // namespace ui
