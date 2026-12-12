#pragma once

#include "simant/presentation.hpp"

namespace simant {

void init_spider(Game& g);
void move_spider(Game& g, ActionInput& input);
i16 scan_for_ants(const Game& g);
void kill_spider(Game& g);
i16 spider_found_ant(const Game& g);
i16 spider_scan(Game& g, const ActionInput& input);
i16 spider_distance(i16 x1, i16 y1, i16 x2, i16 y2);

}  // namespace simant
