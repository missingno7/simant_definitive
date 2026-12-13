#pragma once

#include "simant/step.hpp"

namespace simant {
void finish_spider(Simulation&, const Pending&);

void init_spider(Simulation& g);
void move_spider(Simulation& g);
i16 scan_for_ants(const Simulation& g);
void kill_spider(Simulation& g);
i16 spider_found_ant(const Simulation& g);
i16 spider_scan(Simulation& g);
i16 spider_distance(i16 x1, i16 y1, i16 x2, i16 y2);

}  // namespace simant
