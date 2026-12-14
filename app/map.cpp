#include "game.hpp"
#include <cmath>

namespace frontend {
void Game::mapMotion(int ms) {
  mapTime = std::min(1000, mapTime + ms);
  while (mapScale != mapGoal && mapTime >= 45) {
    mapTime -= 45;
    double next = mapScale + (mapGoal > mapScale ? 1 : -1);
    mapX = (mapAX + mapX) * next / mapScale - mapAX;
    mapY = (mapAY + mapY) * next / mapScale - mapAY;
    mapScale = next;
  }
}

// GenOverMap indexes LTab with Life >> 3. win_DrawExamineWindow uses
// the same rows, masking off the colony. FE and FF are both player marks.
int Game::lifeRow(const Occupant &a) const {
  if (a.controlled)
    return 15;
  return int(resources::life_row(a));
}

static Uint8 antInk(const Occupant &a, bool nest) {
  constexpr int life[32] = {11, 15, 15, 8, 15, 15, 15, 8, 15, 15, 15,
                            0,  15, 15, 5, 0,  11, 3,  3, 2,  3,  3,
                            3,  2,  3,  3, 3,  0,  3,  3, 5,  1};
  if (a.controlled)
    return 1;
  bool red = a.colony == Side::red;
  if (nest)
    return red ? 3 : 15;
  return Uint8(life[resources::life_row(a) + (red ? 16 : 0)]);
}

// GenOverMap and GenNestMap retain occupied pixels in lastMapMapBuf.
// Include intermediate movement if several steps precede a single repaint.
void Game::recordTrails(std::span<const Transition> changes) {
  if (trailPlane != world.plane || trailMap.empty())
    return;
  int width = trailPlane == Plane::surface ? 128 : 64;
  for (auto &t : changes) {
    if (t.kind != Species::ant || t.change != Change::moved || t.to.plane != trailPlane ||
        !t.colony || t.form == Form::carried)
      continue;
    Occupant mark{t.subject, *t.colony, t.caste, t.load, Segment::whole,
                  t.activity, t.direction, t.brood_phase, t.subject == state.player.body};
    trailMap.at(size_t(t.to.y * width + t.to.x)) = antInk(mark, width == 64);
  }
}

void Game::miniMap() {
  int k = std::max(1, std::min({u, W / 128, (H - bar) / 64}));
  int x = ribbonCentre(6);
  little = {std::clamp(x - 64 * k, 0, W - 128 * k), bar, 128 * k, 64 * k};
  box(inset(little, -2 * dpi), white);
  mapRaster(little, true);
}

void Game::overview() {
  int cols = snapshot->width;
  int room = std::min(client.w / cols, client.h / 64);
  dot = room >= 4 ? (room / 4) * 4 : std::max(1, room);
  map = {middle(client).x - cols * dot / 2, middle(client).y - 32 * dot, cols * dot,
         64 * dot};
  mapX = std::clamp(std::round(mapX), 0., map.w * (mapScale - 1));
  mapY = std::clamp(std::round(mapY), 0., map.h * (mapScale - 1));
  Rect clip{};
  if (!SDL_GetRectIntersection(&client, &map, &clip))
    return;
  check(SDL_SetRenderClipRect(r, &clip));
  mapRaster({map.x - int(mapX), map.y - int(mapY), map.w * int(mapScale),
             map.h * int(mapScale)},
            false);
  check(SDL_SetRenderClipRect(r, nullptr));
}

void Game::mapRaster(Rect dst, bool small) {
  int k = small ? 1 : 4;
  int cols = snapshot->width, margin = small ? (128 - cols) / 2 : 0;
  int w = (cols + 2 * margin) * k, h = 64 * k;
  int cell = world.zoom * 16;
  int width = std::min(cols, std::max(1, world.area.w / cell));
  int height = std::min(64, std::max(1, world.area.h / cell));
  int left = int(std::round(world.left / cell));
  int top = int(std::round(world.top / cell));
  if (mapFocus) {
    left = mapFocus->x - width / 2;
    top = mapFocus->y - height / 2;
  }
  Rect lens{(margin + std::clamp(left, 0, cols - width)) * k,
            std::clamp(top, 0, 64 - height) * k, width * k, height * k};
  auto dest = fr(dst);
  if (!small && mapImage && !trailMap.empty() &&
      lastPlane == world.plane && lastScent == scent &&
      SDL_RectsEqual(&lens, &lastLens)) {
    check(SDL_RenderTexture(r, mapImage.get(), nullptr, &dest));
    return;
  }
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

  // asmmod_ColorMap: MapPattern0..3, little-endian words in a bottom-up
  // DIB. D29 uses the corresponding VGA inks for dark green/yellow/red/pink.
  constexpr unsigned pattern[4][16] = {
      {0x3333, 0x3333, 0x33b3, 0xb3b3, 0xbbb3, 0xbbbb, 0xbb9b, 0x9b9b, 0x999b,
       0x9999, 0x9999, 0x9999, 0x9999, 0x9999, 0x9999, 0xdddd},
      {0x333b, 0xb333, 0xb333, 0x3b3b, 0xb3bb, 0xbb3b, 0x9bbb, 0xb9b9, 0x9b99,
       0x999b, 0x9999, 0x9999, 0x9999, 0x9999, 0x9999, 0xdddd},
      {0x3333, 0x3333, 0x33b3, 0xb3b3, 0xbbb3, 0xbbbb, 0xbb9b, 0x9b9b, 0x999b,
       0x9999, 0x9999, 0x9999, 0x9999, 0x9999, 0x9999, 0xdddd},
      {0xb333, 0x33b3, 0xb333, 0x3b3b, 0xb3bb, 0x3bbb, 0x9bbb, 0xb9b9, 0x9b99,
       0x9b99, 0x9999, 0x9999, 0x9999, 0x9999, 0x9999, 0xdddd}};
  std::vector<render::Pixel> data(size_t(w * h), art.colour(15));
  render::Canvas canvas{w, h, data};
  bool fresh =
      trailPlane != world.plane || trailMap.size() != snapshot->cells.size();
  if (fresh) {
    trailMap.resize(snapshot->cells.size());
    trailPlane = world.plane;
  }
  for (auto &c : snapshot->cells) {
    auto &index = trailMap[size_t(c.at.y * cols + c.at.x)];
    if (c.occupant) {
      index = antInk(*c.occupant, cols == 64);
    } else if (fresh || !trails || scent)
      index = Uint8(terrain(c.terrain_art, cols == 64, snapshot->house));

    int level = -1, ink = index;
    if (!small && c.scent && scent > 0 && scent < 6) {
      auto &s = *c.scent;
      int v[] = {0,          s.alarm,    s.black_home, s.black_trail,
                 s.red_home, s.red_trail};
      if (v[scent])
        level = v[scent] >> 4;
      ink = 11;
    }
    for (int j = 0; j < k; ++j) {
      auto pos = size_t((c.at.y * k + j) * w + (margin + c.at.x) * k);
      for (int i = 0; i < k; ++i) {
        if (level >= 0) {
          int nibble = int((pattern[3 - j][level] >> ((i ^ 1) * 4)) & 15);
          ink = nibble == 3 ? 11 : nibble == 11 ? 1 : nibble == 9 ? 3 : 4;
        }
        data[pos + size_t(i)] = art.colour(ink);
      }
    }
  }
  // ArtFrame carries the offset from each map anchor.
  if (!small && cols == 128 && !trails) {
    if (state.spider) {
      auto &s = *state.spider;
      auto direction = game.individual(s.id).value().direction.value();
      art.picture(canvas, (s.x_sixteenths >> 4) * 4, (s.y_sixteenths >> 4) * 4,
                  image("actor.map.spider", int(direction)));
    }
    if (auto foot = state.environment.foot) {
      auto all = game.individuals();
      auto man = std::ranges::find(all, Species::human, &Individual::kind);
      if (man == all.end() || !man->direction)
        throw std::logic_error("Missing human heading during footfall");
      int direction = int(*man->direction) / 2;
      art.picture(canvas, foot->left * 4, foot->top * 4,
                  image("actor.map.foot", direction & 3));
      if (auto m = state.environment.mower)
        art.picture(canvas, m->x * 4, m->y * 4, image("actor.map.mower", ~direction & 1));
    }
  }
  int thickness = small ? 1 : 2;
  for (int j = 0; j < lens.h; ++j)
    for (int i = 0; i < lens.w; ++i)
      if (std::min({i, j, lens.w - i - 1, lens.h - j - 1}) < thickness)
        art.invert(canvas, lens.x + i, lens.y + j);
  if (!small && world.laser && cols == 128)
    world.laser->draw(canvas, true);
  auto t = texture(w, h, data);
  check(SDL_RenderTexture(r, t.get(), nullptr, &dest));
  if (!small) {
    mapImage = std::move(t);
    lastLens = lens;
    lastPlane = world.plane;
    lastScent = scent;
  }
}
std::optional<Location> Game::pick(Point p) const {
  if (over(p) == 1 && !yard && contains(map, p)) {
    int x = int((p.x - map.x + mapX) / (mapScale * dot));
    int y = int((p.y - map.y + mapY) / (mapScale * dot));
    if (x >= 0 && x < (world.plane == Plane::surface ? 128 : 64) && y >= 0 &&
        y < 64)
      return Location{world.plane, x, y};
  }
  if (over(p) == 0)
    return world.pick(p);
  return {};
}

// OpenMiniMapWin. Releasing the initial press over the locator opens
// Map. A subsequent drag instead moves the lens until an outside press.
bool Game::mapInput(Input in) {
  using A = Action;
  if (layer != Layer::none || drop >= 0 || yard)
    return false;
  auto p = in.at;
  if (!mini) {
    auto w = ui.hit(p);
    if (in.action != A::press || !w || w->id != "mini")
      return false;
    mini = miniPress = true;
    little = {};
    edgePan = false;
    return true;
  }
  if (miniPress && in.action == A::release) {
    miniPress = false;
    if (contains(little, p)) {
      mini = false;
      raise(1);
    }
    return true;
  }
  if (in.action == A::press) {
    if (!contains(little, p)) {
      mini = false;
      return true;
    }
    miniDrag = true;
  }
  if (miniDrag) {
    if (contains(little, p)) {
      int x = (p.x - little.x) * 128 / little.w;
      if (world.plane != Plane::surface)
        x -= 32;
      if (x >= 0 && x < snapshot->width)
        mapFocus = Location{world.plane, x, (p.y - little.y) * 64 / little.h};
    }
    if (mapFocus && (autoTrack || in.action == A::release))
      world.show(*mapFocus);
    if (in.action == A::release) {
      miniDrag = false;
      mapFocus.reset();
    }
  }
  return true;
}
} // namespace frontend
