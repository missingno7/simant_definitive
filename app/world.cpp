#include "world.hpp"
#include <cmath>

namespace frontend {
void World::clamp() {
    auto axis = [](int origin, int extent) {
        return extent < 0 ? extent / 2 : std::clamp(origin, 0, extent);
    };
    left = axis(left, (plane == Plane::surface ? 128 : 64) * 16 * zoom - area.w);
    top = axis(top, 64 * 16 * zoom - area.h);
    dirty = true;
}

void World::resize(Rect r) {
    if (SDL_RectsEqual(&r, &area)) return;
    if (!zoom) zoom = std::clamp((r.w + 220) / 440, 2, 8);
    left += (area.w - r.w) / 2;
    top += (area.h - r.h) / 2;
    area = r;
    clamp();
}

void World::show(Location at, bool follow) {
    if (plane != at.plane) invalidate();
    plane = at.plane;
    following = follow;
    left = (at.x * 16 + 8) * zoom - area.w / 2;
    top = (at.y * 16 + 8) * zoom - area.h / 2;
    clamp();
}

void World::pan(int dx, int dy) {
    following = false;
    left += dx;
    top += dy;
    clamp();
}

void World::magnify(int delta, Point anchor) {
    int k = std::clamp(zoom + delta, 1, 10);
    auto adjust = [&](int origin, int p) { return (origin + p) * k / zoom - p; };
    left = adjust(left, anchor.x - area.x);
    top = adjust(top, anchor.y - area.y);
    zoom = k;
    clamp();
}

Point World::project(Location at) const {
    return {area.x + (at.x * 16 + 8) * zoom - left, area.y + (at.y * 16 + 8) * zoom - top};
}

std::optional<Location> World::pick(Point p) const {
    int x = p.x - area.x + left, y = p.y - area.y + top;
    if (!contains(area, p) || x < 0 || y < 0 || x >= (plane == Plane::surface ? 128 : 64) * 16 * zoom ||
        y >= 1024 * zoom)
        return {};
    return Location{plane, x / (16 * zoom), y / (16 * zoom)};
}

void World::portrait(Ui& ui, Rect r, const Engine& game, Location at) {
    auto renderer = ui.renderer;
    if (changedPortrait) {
        std::array<render::Pixel, 256> tile{};
        auto drawTile = [&](const render::WorldView& view) {
            art.draw({16, 16, tile}, view, at.x * 16, at.y * 16, game.state().step);
        };
        if (snapshot && plane == at.plane)
            drawTile(*snapshot);
        else
            drawTile(render::WorldView(game, at.plane));
        if (!portraitTexture || tile != lastPortrait) {
            if (!portraitTexture) {
                portraitTexture.reset(
                    SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, 16, 16));
                check(bool(portraitTexture));
                check(SDL_SetTextureScaleMode(portraitTexture.get(), SDL_SCALEMODE_NEAREST));
            }
            check(SDL_UpdateTexture(portraitTexture.get(), nullptr, tile.data(), 64));
            lastPortrait = tile;
        }
        changedPortrait = false;
    }
    int size = 16 * ((r.w - 2 * ui.px(2)) / 16);
    SDL_FRect dst{float(r.x + (r.w - size) / 2), float(r.y + (r.h - size) / 2), float(size), float(size)};
    fill(renderer, r, night, ui.px(9));
    check(SDL_RenderTexture(renderer, portraitTexture.get(), nullptr, &dst));
    fill(renderer, r, amber, ui.px(9), ui.px(2));
}

static void brackets(Ui& ui, Point p, int radius, Color color, int weight) {
    for (int i : {-1, 1})
        for (int j : {-1, 1}) {
            int arm = std::max(4, radius / 2);
            int x = p.x + radius * i, y = p.y + radius * j;
            for (int edge : {1, 0}) {
                auto stroke = [&](int w, int h) {
                    fill(ui.renderer,
                         {x - (i > 0 ? w : 0) - edge, y - (j > 0 ? h : 0) - edge, w + 2 * edge, h + 2 * edge},
                         edge ? night : color);
                };
                stroke(weight, arm);
                stroke(arm, weight);
            }
        }
}

void World::draw(Ui& ui, const Engine& game, const std::optional<Individual>& actor,
                 std::optional<Location> target, bool title) {
    auto r = ui.renderer;
    check(SDL_SetRenderClipRect(r, &area));
    fill(r, area, night);
    int w = area.w / zoom + 2, h = area.h / zoom + 2;
    if (dirty) {
        if (!snapshot) snapshot.emplace(game, plane);
        buffer.assign(size_t(w) * size_t(h), {20, 17, 14, 255});
        art.draw({w, h, buffer}, *snapshot, left / zoom, top / zoom, game.state().step);
        bool resizeTexture = !texture || texture->w != w || texture->h != h;
        if (resizeTexture) {
            texture.reset(SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, w, h));
            check(bool(texture));
            check(SDL_SetTextureScaleMode(texture.get(), SDL_SCALEMODE_NEAREST));
        }
        if (resizeTexture || buffer != previous) {
            check(SDL_UpdateTexture(texture.get(), nullptr, buffer.data(), w * 4));
            buffer.swap(previous);
            ++uploads;
        }
        dirty = false;
    }
    SDL_FRect dst{float(area.x - left % zoom), float(area.y - top % zoom), float(w * zoom), float(h * zoom)};
    check(SDL_RenderTexture(r, texture.get(), nullptr, &dst));
    if (title) {
        fill(r, area, {14, 11, 7, 151});
        for (int i = 0; i < 100; ++i) {
            float a = std::clamp((float(i) - 49.f) / 24.f, 0.f, 1.f);
            fill(r, {area.w * i / 100, 0, area.w * (i + 1) / 100 - area.w * i / 100, area.h},
                 {0, 0, 0, 255 - 195 * a});
        }
    } else {
        for (auto& c : snapshot->plane.cells) {
            if (!c.occupant || c.occupant->activity != Activity::recruited || c.occupant->controlled)
                continue;
            Point p = project(c.at);
            if (contains(area, p)) brackets(ui, p, 7 * zoom, bone, ui.px(2));
        }
        if (target) brackets(ui, project(*target), 8 * zoom, blue, ui.px(3));
        if (actor && actor->cell.plane == plane) {
            Point p = project(actor->cell);
            int radius = 8 * zoom + ui.px(3);
            if (contains(area, p)) {
                brackets(ui, p, radius, amber, ui.px(3));
                auto& s = ui.tr("you");
                Point m = ui.fonts.measure(s, ui.px(13), true);
                int y = p.y - radius - ui.px(8) - m.y;
                if (y < area.y + 2) y = p.y + radius + ui.px(4);
                int x = std::clamp(p.x - m.x / 2, area.x + ui.px(8), area.x + area.w - m.x - ui.px(8));
                fill(r, {x - ui.px(7), y - 1, m.x + ui.px(14), m.y + ui.px(4)}, night, ui.px(5));
                fill(r, {x - ui.px(6), y, m.x + ui.px(12), m.y + ui.px(2)}, amber, ui.px(4));
                ui.fonts.draw(s, ui.px(13), true, {x, y + ui.px(1)}, {20, 17, 14, 255});
            }
        }
    }
    check(SDL_SetRenderClipRect(r, nullptr));
}
} // namespace frontend
