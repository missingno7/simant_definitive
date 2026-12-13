#pragma once

#include "simant/scene.hpp"

namespace simant::scene {

Ground ground_at(const Game&, i16 plane, i16 x, i16 y);
std::optional<Actor> creature_at(const Game&, i16 plane, i16 x, i16 y);
void draw_spider(DrawList&, const Game&, Rect, bool reference);
Resource text(const View&, u32 token);

}  // namespace simant::scene
