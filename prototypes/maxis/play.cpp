#include "four.hpp"
#include <cmath>
namespace four {
void Game::play() {
  fillBox({0, 0, W, H}, 0xababab);
  if (!snapshot || snapshot->cells.front().at.plane != world.plane)
    snapshot = game.plane(world.plane);
  header();
  auto b = children[0].rect;
  world.resize(
      {b.x + dpi, b.y + cap, b.w - 2 * dpi - px(15), b.h - cap - dpi - px(15)});
  for (int i : stack)
    if (children[i].open)
      child(i);
  if (mini && !yard) {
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
  notices();
  if (state.tutorial)
    coach();
  systemMenu();
}
void Game::child(int i) {
  Rect b = children[i].rect;
  bool active = true;
  for (auto it = stack.rbegin(); it != stack.rend() && *it != i; it++)
    if (children[*it].open)
      active = false;
  box(b, active ? white : 0xeeeeee, active);
  String names[] = {tr("title") + " - " + assets.lineAt(1001, int(state.type)),
                    assets.lineAt(1000, yard ? 9 + mode
                                        : world.plane != Plane::surface ||
                                                !scent || scent == 6
                                            ? int(world.plane)
                                        : scent == 1 ? 8
                                                     : scent + 2),
                    tr("controlBehavior"),
                    tr("controlCaste"),
                    tr("hist"),
                    assets.content->articles.at(card).title};
  text({b.x + px(10), b.y, b.w - 2 * cap - px(12), cap}, names[i], 14,
       active ? pen : 0x555555, -1);
  auto id = to_string(i);
  auto caption = [&](int n, String action, String glyph,
                     std::function<void()> fn) {
    Rect a{b.x + b.w - dpi - (n + 1) * cap, b.y + dpi, cap, cap - dpi};
    control(a, action + id, tr(action), fn);
    auto &w = ui.widgets().back();
    if (w.hovered || w.focused)
      fillBox(a, n ? 0xd4e7fc : 0xc42b1c);
    if (n)
      fillBox({middle(a).x - px(5), middle(a).y - px(5), px(10), px(10)}, pen,
              dpi);
    else
      text(a, glyph, 17, w.hovered || w.focused ? white : pen);
  };
  caption(0, "close", "\xc3\x97", [this, i] { children[i].open = false; });
  if (i < 2 || i == 5)
    caption(1, "max", "", [this, i] {
      auto &c = children[i];
      if (c.saved.w) {
        c.rect = c.saved;
        c.saved = {};
      } else {
        c.saved = c.rect;
        c.rect = {0, bar, W, H - bar};
      }
    });
  client = {b.x + dpi, b.y + cap, b.w - 2 * dpi, b.h - cap - dpi};
  fillBox(client, 0xc3c3c3);
  if (i == 0) {
    local();
    scroll(0, 0);
    scroll(1, 0);
  } else if (i == 1) {
    if (yard)
      property();
    else
      overview();
  } else if (i <= 3)
    triangle(client, i - 2);
  else if (i == 4)
    history(client);
  else
    book(inset(client, px(10)));
}
void Game::scroll(int axis, int pos) {
  auto a = world.area;
  int d = px(15);
  Rect b = axis ? Rect{a.x + a.w, a.y, d, a.h} : Rect{a.x, a.y + a.h, a.w, d};
  int span = axis ? a.h : a.w;
  double length =
      (axis || world.plane != Plane::surface ? 1024 : 2048) * world.scale;
  if (pos) {
    double offset = (pos - (axis ? b.y : b.x)) * length / span - span / 2.;
    tracking = false;
    world.pan(axis ? 0 : offset - world.left, axis ? offset - world.top : 0);
    return;
  }
  scrolls[axis] = b;
  fillBox(b, silver);
  if (length <= span)
    return;
  Rect thumb = inset(b, px(4));
  int start = int((axis ? world.top : world.left) * span / length);
  int len = std::max(px(9), int(span * span / length));
  if (axis) {
    thumb.y = b.y + start;
    thumb.h = len;
  } else {
    thumb.x = b.x + start;
    thumb.w = len;
  }
  fillBox(thumb, contains(b, pointer) ? pen : shade);
}
void Game::triangle(Rect b, int id) {
  int imageId = id ? 4620 : 4600;
  pic(imageId, b, u);
  auto group = AllocationKind(id);
  auto &v = id ? state.settings.caste : state.settings.behavior;
  String key = id ? "caste" : "behavior";
  auto tri = wells[id] = sub(b, 48, 38, 110, 96, u);
  control(
      tri, key, tr(key), [this, id] { change(id, middle(wells[id])); }, false,
      tr("knob"));
  if (ui.widgets().back().focused)
    fillBox(tri, royal, dpi);
  int x = tri.x + int((2LL * v.shares[2] + v.shares[0]) * tri.w / 131070);
  int y = tri.y + int((65535 - v.shares[0]) * tri.h / 65535);
  pic(1400, {x - 7 * u, y - 7 * u, 14 * u, 14 * u}, u);
  for (int j = 0; j < 5; j++) {
    String slotName = j < 2 ? (j ? "manual" : "automatic") : to_string(j - 1);
    String titleText = j < 2 ? tr(slotName) : tr("set") + " " + slotName;
    Rect a = sub(b, 4, 4 + j * 16 + (j > 1 ? 2 : 0), 45, 15, u);
    push(
        a, key + slotName, titleText,
        [this, group, j] {
          if (j < 2)
            apply(SetAutomatic{group, j == 0});
          else
            apply(SetPreset{group, j - 2});
        },
        j < 2 ? v.automatic == (j == 0) : !v.automatic && v.preset == j - 2,
        j < 2 ? tr("knob") : tr("preset"));
  }
  hotPicture(b, 18 + id, 2, 3, key + "Help", tr("help"), [this, id] {
    helpOn(id ? "Caste Control Window" : "Behavior Control Window");
  });
  int total = std::accumulate(v.counts.begin(), v.counts.end(), 0);
  Ink inks[] = {id ? 0xff55ffu : 0x00aa00u, id ? 0x0000aau : 0xaa5500u,
                id ? 0xff5555u : 0x5555ffu};
  for (int j = 0; j < 3; j++) {
    size_t ix = size_t(j);
    auto boxAt = crop(18 + id, 2, 9 + j);
    auto a = sub(b, boxAt.x, boxAt.y, boxAt.w, boxAt.h, u);
    String number =
        counts[id] ? to_string(v.counts[ix])
                   : to_string((int(v.shares[ix]) * 100 + 32767) / 65535) + "%";
    text(a, number, u > dpi ? 14 : 10);
    int ht = v.counts[ix] * 71 / std::max(total, 1);
    fillBox(sub(b, 167 + 10 * j, 80 - ht, 7, ht, u), inks[j]);
    hotPicture(
        b, 18 + id, 2, 15 + j, key + "count" + to_string(j), tr("toggle"),
        [this, id] { counts[id] = !counts[id]; }, false,
        tr("toggle") + " " + to_string(v.counts[ix]));
  }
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
void Game::local() {
  world.draw(ui, game, cursor);
  auto a = world.area;
  check(SDL_SetRenderClipRect(r, &a));
  int z = world.zoom;
  if (world.plane == Plane::surface) {
    for (auto &c : snapshot->cells) {
      Point p = world.project(c.at);
      if (!contains(inset(a, -16 * z), p))
        continue;
      if (scent > 0 && c.scent) {
        auto s = *c.scent;
        int val[] = {0,
                     s.alarm,
                     s.black_home,
                     s.black_trail,
                     s.red_home,
                     s.red_trail,
                     tracks.contains({c.at.x, c.at.y}) ? 180 : 0};
        int v = val[scent];
        if (v) {
          Ink color = scent == 1   ? gold
                      : scent < 4  ? sky
                      : scent == 6 ? white
                                   : scarlet;
          int radius = z * (1 + v / 48);
          fillBox({p.x - 8 * z, p.y - 8 * z, 16 * z, 16 * z}, color, 0,
                  35 + v / 3);
          if (!c.occupant && !c.food)
            fillBox({p.x - radius, p.y - radius, radius * 2, radius * 2}, color,
                    0, 160);
        }
      }
    }
    auto &env = state.environment;
    if (env.foot) {
      auto f = *env.foot;
      auto p = world.project({Plane::surface, f.left, f.top});
      Rect b{p.x - 8 * z, p.y - 8 * z, f.width * 16 * z, f.height * 16 * z};
      pic(f.width > f.height ? 1201 : 1200, b);
      if (env.mower) {
        auto m = world.project(*env.mower);
        pic(1210, {m.x - 98 * z, m.y - 103 * z, 196 * z, 206 * z}, 2 * z);
      }
    }
    if (env.raining)
      for (int i = 0; i < 120; ++i) {
        int x = a.x + i * 1574 % a.w,
            y = a.y + (i * 239 + now % 30000 * 2 * u) % a.h;
        fillBox({x, y, 2 * u, px(14)}, sky, 0, 176);
      }
  }
  for (auto &at : stroke) {
    auto p = world.project(at);
    fillBox({p.x - 8 * z, p.y - 8 * z, z * 16, z * 16}, sky, 0, 103);
  }
  if (feedback && landing.plane == world.plane) {
    Point p = world.project(landing);
    int m = px(6 + feedback / 21);
    fillBox({p.x - m, p.y - m, 2 * m, 2 * m}, white, 2 * u,
            feedback * 255 / 450);
  }

  if (speechTime && voice.plane == world.plane) {
    auto p = world.project(voice);
    if (contains(a, p)) {
      auto split = speech.find("\\n");
      auto one = speech.substr(0, split),
           two = split == String::npos ? "" : speech.substr(split + 2);
      int w = std::max(width(one, 14), width(two, 14)) + px(16);
      int h = two.empty() ? cap : cap * 2;
      Rect t{std::clamp(p.x - w / 2, a.x, std::max(a.x, a.x + a.w - w)),
             p.y - h - 12 * z, w, h};
      if (t.y < a.y)
        t.y = p.y + 12 * z;
      box(t, white);
      text({t.x, t.y, w, cap}, one, 14);
      text({t.x, t.y + cap, w, cap}, two, 14);
    }
  }
  if (human() && contains(a, pointer) && layer == Layer::none)
    pic(5100 + tool, {pointer.x + px(8), pointer.y + px(8), 16 * u, 16 * u}, u);
  check(SDL_SetRenderClipRect(r, nullptr));
}
void Game::property() {
  auto land = game.yard();
  int k = std::max(1, std::min(client.w / 514, (client.h - cap) / 226));
  int x = middle(client).x - 257 * k, y = middle(client).y - 113 * k - cap / 2;
  garden = {x, y, 514 * k, 226 * k};
  check(SDL_SetRenderClipRect(r, &client));
  pic(mode == 0 ? 7000 : 7001, {x, y, 281 * k, 226 * k}, k);
  pic(7003, {x + 281 * k, y, 233 * k, 226 * k}, k);
  for (int j = 0; j < 16; ++j)
    for (int i = 0; i < 12; ++i) {
      auto &patch = land[size_t(i)][size_t(j)];
      bool here = chosen.x == i && chosen.y == j;
      Ink color = patch.black   ? patch.red ? 0xaa00aa : pen
                  : patch.red   ? scarlet
                  : patch.house ? silver
                                : 0x00aa00;
      // Original yard_screen_origin, 28 across and 10 down the diagonal.
      int xx = x + (169 + i * 28 - j * 10) * k, yy = y + (67 + j * 10) * k;
      if (mode == 2 || here || patch.current) {
        for (int q = 0; q < 8; q++) {
          Rect strip{xx - q * k, yy + q * k, 25 * k, k};
          if (mode == 2)
            fillBox(strip, color);
          if (here || patch.current) {
            auto c = here ? gold : white;
            if (q == 0 || q == 7)
              fillBox(strip, c);
            else {
              fillBox({strip.x, strip.y, 2 * k, k}, c);
              fillBox({strip.x + 23 * k, strip.y, 2 * k, k}, c);
            }
          }
        }
      }
      if (mode == 3) {
        for (int t = 0; t < 2; t++) {
          int len = ((t ? patch.red : patch.black) + 3) / 4 * k;
          fillBox({xx + (4 + t * 6) * k, yy + 5 * k - len, 5 * k, len},
                  t ? scarlet : pen);
        }
      }
    }
  if (mode < 2)
    for (auto &a : game.individuals())
      if (a.cell.plane == Plane::yard) {
        int id = a.kind == Species::human
                     ? (state.environment.mowing ? 8100 : 8000)
                 : a.kind == Species::dog ? 8500
                 : a.kind == Species::cat ? 1300
                                          : 1250;
        int xx = x + a.cell.x * k, yy = y + a.cell.y * k;
        if (xx >= x && xx < x + 514 * k && yy >= y && yy < y + 226 * k) {
          pic(id,
              {xx - 12 * k, yy - image(id).height * k, 24 * k,
               image(id).height * k},
              k);
        }
      }
  auto b = client;
  b.y += b.h - cap;
  b.h = cap;
  fillBox(b, white);
  text(b,
       state.decision ? assets.lineAt(1010, 20)
       : messageTime  ? message
                      : advice,
       14);
  check(SDL_SetRenderClipRect(r, nullptr));
}
void Game::transfer() {
  Command cmd = Transfer{chosen};
  if (state.decision)
    cmd = Relocate{state.decision->id, chosen};
  else if (place)
    cmd = PlaceQueen{chosen};
  if (apply(cmd) && place) {
    notify(assets.lineAt(1010, 9));
    place = shift;
  }
}
} // namespace four
