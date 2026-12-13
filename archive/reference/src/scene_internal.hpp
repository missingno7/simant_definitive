#pragma once

#include "simant/scene.hpp"

namespace simant::scene {

void draw_spider(DrawList&, const Game&, Rect, bool reference);
Resource text(const View&, u32 token);

}  // namespace simant::scene
