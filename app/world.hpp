#pragma once
#include "ui/ui.hpp"
#include <simant/world_art.hpp>

namespace frontend {
using namespace simant;
using namespace ui;

class World {
    render::WorldArt art;
    Texture texture{nullptr, SDL_DestroyTexture};
    std::vector<render::Pixel> previous, buffer;
    std::optional<render::WorldView> snapshot;
    bool dirty{true};
    Texture portraitTexture{nullptr, SDL_DestroyTexture};
    std::array<render::Pixel, 256> lastPortrait{};
    bool changedPortrait{true};
    int left{}, top{};
    void clamp();

public:
    explicit World(const resources::Database& db) : art(db) {}
    Plane plane{Plane::surface};
    int zoom{};
    Rect area{};
    bool following{};
    unsigned uploads{};
    void invalidate() {
        snapshot.reset();
        dirty = changedPortrait = true;
    }
    void show(Location, bool follow = false);
    void resize(Rect);
    void pan(int dx, int dy);
    void magnify(int delta, Point anchor);
    Point project(Location) const;
    std::optional<Location> pick(Point) const;
    void portrait(Ui&, Rect, const Engine&, Location);
    void draw(Ui&, const Engine&, const std::optional<Individual>& actor, std::optional<Location> target,
              bool title);
};
} // namespace frontend
