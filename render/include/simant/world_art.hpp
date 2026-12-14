#pragma once

#include "simant/engine.hpp"
#include "simant/render.hpp"

namespace simant::render {

// A single observation boundary. Keep across presentation frames until the next command or step.
struct WorldView {
    PlaneSnapshot plane;
    std::optional<SpiderState> spider;
    std::optional<Individual> spider_body;

    WorldView(const Engine& game, Plane which) {
        auto snapshot = game.plane(which);
        if (!snapshot) throw std::invalid_argument("World art requires a surface or nest");
        plane = std::move(*snapshot);
        if (which == Plane::surface) {
            spider = game.state().spider;
            if (spider) spider_body = game.individual(spider->id);
        }
    }
};

// Presentation only. Translate an occupied body from its current anchor in native pixels.
struct Offset { IndividualId id; int dx, dy; };

class WorldArt {
public:
    explicit WorldArt(const resources::Database& graphics);
    // Native 16-pixel cells. The canvas starts at (left, top) in plane pixels.
    // Outside the plane the destination is unchanged. Tick drives only palp jitter.
    void draw(Canvas, const WorldView&, int left, int top, std::uint32_t tick,
              std::span<const Offset> movement = {}) const;

private:
    using Tile = std::array<Pixel, 256>;
    std::array<std::vector<Tile>, 2> terrain;
    std::array<std::vector<Tile>, 6> life;
    std::array<resources::Image, 12> bodies;
    std::array<Pixel, 16> palette;
    void draw_spider(Canvas, const SpiderState&, const Individual&, int x, int y, std::uint32_t tick) const;
};

} // namespace simant::render
