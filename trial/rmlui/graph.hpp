#pragma once
#include "platform.hpp"
#include "script.hpp"
#include <algorithm>

namespace ui {
using namespace trial;

struct Line {
    std::string name, colour;
    bool selected;
};
struct Graph {
    static constexpr int palette[]{0x69dfc3, 0xff807b, 0xffcb65, 0xca9bff, 0x84b9ff,
                                   0xff97c6, 0xb7e980, 0xf19e61, 0xb9c9de, 0x59d0f0};
    std::vector<Line> lines;
    int range = 0;
    int maximum = 4, minimum = 0;
    std::vector<std::string> ticks = std::vector<std::string>(5);
    std::string first, last;
    std::vector<std::vector<int>> samples;
    Texture texture;
    std::vector<uint8_t> pixels;
    bool dirty = true;

    explicit Graph(Strings strings) {
        for (auto key : series) {
            char hex[8];
            std::snprintf(hex, sizeof hex, "#%06x", palette[int(key)]);
            lines.push_back({std::string(strings(key)), hex, int(key) < 2});
        }
    }

    // HistoryPoint has no timestamp. Number the samples within available history.
    void update(std::span<const simant::HistoryPoint> history) {
        int count = int(history.size());
        int n = range ? std::min(count, range == 1 ? 32 : 16) : count;
        first = n ? std::to_string(count-n+1) : "";
        last = n > 1 ? std::to_string(count) : "";
        std::vector<std::vector<int>> next(lines.size());
        int low = 0, high = 1;
        for (auto key : series) {
            if (!lines[int(key)].selected) continue;
            for (auto& point : history.last(n)) {
                int v = value(point, key);
                low = std::min(low, v);
                high = std::max(high, v);
                next[int(key)].push_back(v);
            }
        }
        if (next != samples) dirty = true;
        samples = std::move(next);
        int unit = 1;
        while (unit*40 < high-low) unit *= 10;
        int interval = ((high-low + 4*unit-1)/(4*unit))*unit;
        minimum = low;
        maximum = low + 4*interval;
        for (int i = 0; i < 5; ++i) ticks[i] = std::to_string(maximum - i*interval);
    }

    // Round-capped segments with one physical pixel of edge coverage.
    void segment(int w, int h, float x, float y, float u, float v, float radius, int rgb) {
        float dx = u-x, dy = v-y, length2 = dx*dx + dy*dy;
        int x0 = std::max(0, int(x-radius-1)), x1 = std::min(w-1, int(u+radius+1));
        int y0 = std::max(0, int(std::min(y,v)-radius-1)), y1 = std::min(h-1, int(std::max(y,v)+radius+1));
        for (int j = y0; j <= y1; ++j) for (int i = x0; i <= x1; ++i) {
            float t = length2 ? std::clamp(((i-x)*dx + (j-y)*dy)/length2, 0.f, 1.f) : 0;
            float a = std::clamp(radius + .5f - std::hypot(i-x-t*dx, j-y-t*dy), 0.f, 1.f);
            if (a == 0) continue;
            auto* p = &pixels[4*(j*w+i)];
            for (int c = 0; c < 3; ++c) p[c] += a * (((rgb >> (16-8*c)) & 255) - p[c]);
        }
    }

    void paint(Renderer& renderer, SDL_Rect area, float density) {
        int w = area.w, h = area.h;
        dirty |= !texture.object || texture.object->w != w || texture.object->h != h;
        if (dirty) {
            pixels.resize(w*h*4);
            for (int y = 0; y < h; ++y) {
                bool grid = false;
                for (int tick = 0; tick <= 4; ++tick)
                    grid |= y == std::round(4*density + (h-8*density-1)*tick/4);
                for (int x = 0; x < w; ++x) {
                    auto* p = &pixels[4*(y*w+x)];
                    p[0] = grid ? 53 : 20;
                    p[1] = grid ? 70 : 29;
                    p[2] = grid ? 80 : 36;
                    p[3] = 255;
                }
            }
            for (size_t i = 0; i < samples.size(); ++i) {
                auto& row = samples[i];
                float x = 0, y = 0;
                for (size_t j = 0; j < row.size(); ++j) {
                    float u = 4*density + (w-8*density-1)*j/std::max<size_t>(1, row.size()-1);
                    float v = 4*density + (h-8*density-1)*(maximum-row[j])/(maximum-minimum);
                    if (j) segment(w, h, x, y, u, v, 1.15f*density, palette[i]);
                    if (j+1 == row.size()) segment(w, h, u, v, u, v, 3*density, palette[i]);
                    x = u;
                    y = v;
                }
            }
        }
        renderer.draw(texture, area, pixels, dirty);
        dirty = false;
    }
};
} // namespace ui
