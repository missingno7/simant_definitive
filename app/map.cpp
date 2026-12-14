#include "game.hpp"
#include <cmath>

namespace frontend {
void Game::miniMap() {
  auto save = client;
  auto keep = map;
  auto before = dot;
  double oldScale = mapScale, oldX = mapX, oldY = mapY;
  mapScale = 1;
  mapX = mapY = 0;
  int k = std::max(
      1, std::min({u, world.area.w / snapshot->width, world.area.h / 64}));
  client = {middle(world.area).x - snapshot->width * k / 2,
            middle(world.area).y - 32 * k, snapshot->width * k, 64 * k};
  box(inset(client, -2 * dpi), white);
  overview();
  little = map;
  mapScale = oldScale;
  mapX = oldX;
  mapY = oldY;
  map = keep;
  client = save;
  dot = before;
  control(little, "closeMini", tr("mini"), [this, k] {
    mini = false;
    tracking = false;
    if (contains(little, pointer))
      world.show({world.plane, (pointer.x - little.x) / k,
                  (pointer.y - little.y) / k});
  });
}
void Game::overview() {
  int cols = snapshot->width;
  dot = std::max(1, std::min(client.w / cols, client.h / 64));
  map = {middle(client).x - cols * dot / 2, middle(client).y - 32 * dot,
         cols * dot, 64 * dot};
  mapX = std::clamp(mapX, 0., map.w * (mapScale - 1));
  mapY = std::clamp(mapY, 0., map.h * (mapScale - 1));
  double cell = dot * mapScale;
  auto point = [&](Location a) {
    return Point{map.x + int(std::round(a.x * cell - mapX)),
                 map.y + int(std::round(a.y * cell - mapY))};
  };
  check(SDL_SetRenderClipRect(r, &map));
  auto color = [&](int index) {
    auto p = art.colour(index);
    return Ink(p.r) * 65536 + Ink(p.g) * 256 + p.b;
  };
  // DOS map_generate_surface_colours and map_generate_nest_colours
  // (src/ui/map_window.c). Compress runs from CTab, HTab and CTabR
  // (src/simulation/tables.c) by their exclusive upper bound.
  auto terrain = [](int t, bool nest, bool house) {
    using Run = std::pair<int, int>;
    constexpr Run below[] = {{2, 12},  {4, 11},  {6, 9},   {7, 7},  {8, 8},
                             {12, 10}, {13, 13}, {16, 10}, {19, 1}, {24, 6},
                             {28, 1},  {32, 2},  {36, 4},  {40, 3}};
    constexpr Run yardTiles[] = {{16, 11},  {32, 10}, {41, 11},  {48, 2},
                                 {56, 11},  {57, 12}, {64, 10},  {72, 1},
                                 {76, 9},   {80, 1},  {81, 15},  {104, 13},
                                 {105, 10}, {107, 9}, {109, 10}, {111, 9},
                                 {112, 10}, {120, 6}, {144, 1}};
    constexpr Run houseTiles[] = {
        {1, 7},    {2, 12},   {3, 6},    {4, 7},    {8, 5},    {12, 6},
        {16, 13},  {24, 6},   {40, 9},   {49, 10},  {56, 6},   {64, 7},
        {74, 13},  {75, 12},  {76, 13},  {77, 3},   {78, 7},   {92, 12},
        {99, 7},   {100, 12}, {101, 13}, {107, 12}, {115, 13}, {116, 15},
        {117, 13}, {122, 15}, {125, 10}, {128, 5},  {144, 4},  {192, 5},
        {193, 15}, {195, 14}, {208, 5}};
    auto lookup = [&](auto &runs) {
      for (auto [end, index] : runs)
        if (t < end)
          return index;
      throw std::runtime_error("Missing Map ink for terrain " + to_string(t));
    };
    if (nest) {
      // CellInfo exposes the Edit art number (engine/src/state.cpp read_cell).
      t = ((t + 0x70) & 255) >> 2;
      return lookup(below);
    }
    return house ? lookup(houseTiles) : lookup(yardTiles);
  };
  int background = world.plane == Plane::surface ? 11 : 10;
  fillBox(map, color(background));
  for (auto &c : snapshot->cells) {
    Point p = point(c.at);
    int index =
        terrain(c.terrain_art, world.plane != Plane::surface, snapshot->house);
    if (c.scent && scent) {
      auto &f = *c.scent;
      int val[] = {0,
                   f.alarm,
                   f.black_home,
                   f.black_trail,
                   f.red_home,
                   f.red_trail,
                   tracks.contains({c.at.x, c.at.y}) ? 1 : 0};
      if (val[scent])
        index = scent == 1 ? 1 : scent < 4 ? 7 : 4;
    }
    if (c.occupant)
      index = c.occupant->controlled            ? 1
              : c.occupant->colony == Side::red ? 3
                                                : 15;
    int side = int(std::ceil(cell));
    if (index != background)
      fillBox({p.x, p.y, side, side}, color(index));
  }
  if (world.plane == Plane::surface && state.spider) {
    auto s = game.individual(state.spider->id);
    if (s) {
      auto p = point(s->cell);
      pic(1100, {p.x - 6 * dpi, p.y - 6 * dpi, 12 * dpi, 12 * dpi}, dpi);
    }
  }
  double ratio = cell / (16 * world.scale);
  Rect lens{map.x + int(world.left * ratio - mapX),
            map.y + int(world.top * ratio - mapY), int(world.area.w * ratio),
            int(world.area.h * ratio)};
  fillBox(inset(lens, -dpi), pen, dpi);
  fillBox(lens, white, dpi);
  check(SDL_SetRenderClipRect(r, nullptr));
}
} // namespace frontend
