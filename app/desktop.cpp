#include "game.hpp"
#include <cmath>
#include <fstream>

namespace frontend {
void Game::resize(int w, int h, float density, int scale) {
  bool initial = !W;
  moving = adjusting = -1;
  edgePan = false;
  W = ui.width = w;
  H = ui.height = h;
  displayScale = std::clamp(scale ? scale / 100 : int(std::round(density)), 1,
                            std::max(1, std::min(w / 640, h / 480)));
  // Budget the caption rows at the candidate scale, not the current one.
  // Leave room for a complete 4 x 4 Map raster and the larger of the panels.
  maxScale = std::clamp(W / 636, 1, 7);
  for (; maxScale > 1; --maxScale) {
    ui.scale = maxScale * 50;
    int row = ui.fonts.measure("Ag", px(14), false).y;
    if (H >= (73 + panel(2).height) * maxScale + 256 + 3 * row +
             px(7) + 2 * (px(6) + (maxScale + 1) / 2))
      break;
  }
  int oldScale = u;
  u = std::min(manualScale ? manualScale : 2 * displayScale, maxScale);
  // Recreate picture textures when crossing scale steps. On the SDL
  // software renderer reusing a 1x Info layer can lose the scaled blit.
  if (oldScale != u)
    pictures.clear();
  if ((initial || oldScale != u) && SDL_GetRenderWindow(r)) {
    pointers.clear();
    questionCursor.reset();
    if (helpArmed)
      armHelp(true);
  }
  ui.scale = std::max(85, u * 50);
  dpi = (u + 1) / 2;
  int line = ui.fonts.measure("Ag", px(14), false).y;
  cap = line + px(6);
  menuH = line + px(7);
  bar = menuH + 73 * u;
  ribbon = {(W - 636 * u) / 2, menuH, 636 * u, 73 * u};
  if (initial)
    layout();
  else
    tile();
}

const resources::ArtFrame &Game::panel(int i) const {
  return image(i == 2 ? "panel.behavior" : i == 3 ? "panel.caste" : "panel.history");
}

int Game::panelScale(int i) const {
  return (children[i].rect.w - 2 * dpi) / panel(i).width;
}

void Game::tile() {
  tiledYard = yard;
  tiledNest = !yard && world.plane != Plane::surface;
  const int height = H - bar, frame = cap + dpi;
  const int pw = panel(2).width * u + 2 * dpi, ph = panel(2).height * u + frame;
  const int rasterW = tiledNest ? 256 : 512;
  const int rasterH = yard ? 226 + image("property.legend").height : 256;
  // Stack only when it gives Edit more width and still leaves a complete Map.
  bool stackPanels = height >= rasterH + frame + 2 * ph && rasterW + 2 * dpi < 2 * pw;
  int panelsW = stackPanels ? pw : 2 * pw;
  int panelsH = stackPanels ? 2 * ph : ph;
  // Use the nearest whole raster to the controls' width, centred over them.
  int k = std::max(1, std::min((height - panelsH - frame) / rasterH,
                              (panelsW - 2 * dpi + rasterW / 2) / rasterW));
  while (k > 1 && (W - rasterW * k - 2 * dpi) * height <=
                       (rasterW * k + 2 * dpi) * (rasterH * k + frame))
    --k;
  int mw = rasterW * k + 2 * dpi, mh = rasterH * k + frame;
  if (!yard && height < ph + mh) {
    // At very small host heights even 1x cannot fit a full dither.
    int dotSize = std::max(1, (height - ph - frame) / 64);
    mw = rasterW / 4 * dotSize + 2 * dpi;
    mh = 64 * dotSize + frame;
  }
  int side = std::max(mw, panelsW);
  int left = W - side;
  tiles[0] = {0, bar, left, height};
  int panelsX = left + (side - panelsW) / 2;
  tiles[1] = {left + (side - mw) / 2, bar, mw, mh};
  tiles[2] = {panelsX, bar + mh, pw, ph};
  tiles[3] = {panelsX + panelsW - pw, bar + mh + panelsH - ph, pw, ph};
  auto &im = image("panel.history");
  int hw = im.width * u + 2 * dpi;
  int iw = 320 * u + px(20) + 2 * dpi;
  // Open reference material over Map first, leaving the colony controls
  // accessible when there's room to extend a little way into Edit.
  auto reference = [&](int w, int h) {
    auto m = tiles[1];
    int right = m.x + m.w;
    if (right - w <= left / 2 || h > m.h)
      return Rect{W - w, bar, w, h};
    return Rect{std::min(right - w, middle(m).x - w / 2),
                middle(m).y - h / 2, w, h};
  };
  tiles[4] = reference(hw, im.height * u + frame);
  tiles[5] = reference(iw, 201 * u + frame + px(20));
  for (int j = 0; j < 6; ++j)
    fitChild(j);
}

void Game::sizeChild(int i, Rect &b, int w, int h) const {
  if (i >= 2 && i <= 4) {
    auto &im = panel(i);
    int limit = std::min((W - 2 * dpi) / im.width, (H - bar - cap - dpi) / im.height);
    int k = std::clamp((w - 2 * dpi + im.width / 2) / im.width, 1, std::max(1, limit));
    b.w = k * im.width + 2 * dpi;
    b.h = k * im.height + cap + dpi;
    b.x = std::min(b.x, W - b.w);
    b.y = std::min(b.y, H - b.h);
    return;
  }
  int minW = px(160), minH = px(100);
  if (i == 1 && yard) {
    minW = 512 + 2 * dpi;
    minH = 226 + image("property.legend").height + cap + dpi;
  } else if (i == 1) {
    minW = std::min(minW, 256 + 2 * dpi);
  } else if (i == 5) {
    minW = std::max(minW, 320 + 2 * dpi);
    minH = std::max(minH, 201 + cap + dpi);
  }
  b.w = std::min(W - b.x, std::max(minW, w));
  b.h = std::min(H - b.y, std::max(minH, h));
}

void Game::fitChild(int i) {
  auto &c = children[i];
  Rect b = tiles[i];
  if (c.scale) {
    auto scale = [&](int v) { return (v * u + c.scale / 2) / c.scale; };
    b.x = scale(c.normal.x);
    b.y = bar + scale(c.normal.y);
    if (i >= 2 && i <= 4) {
      // Scale art steps independently of caption and border rounding.
      auto &im = panel(i);
      int steps = c.normal.w / im.width;
      b.w = scale(steps) * im.width + 2 * dpi;
    } else {
      b.w = scale(c.normal.w);
      b.h = scale(c.normal.h);
    }
  }
  Point pos{b.x, b.y};
  b.x = 0;
  b.y = bar;
  sizeChild(i, b, b.w, b.h);
  b.x = std::clamp(pos.x, 0, W - b.w);
  b.y = std::clamp(pos.y, bar, H - b.h);
  if (c.saved.w) {
    c.saved = b;
    c.rect = {0, bar, W, H - bar};
  } else
    c.rect = b;
}
void Game::rememberChild(int i) {
  auto &c = children[i];
  if (SDL_RectsEqual(&c.rect, &beginRect))
    return;
  c.normal = c.rect;
  c.normal.y -= bar;
  c.scale = u;
}
void Game::layout() {
  tile();
  for (int j = 0; j < 6; ++j)
    children[j].open = j < 4;
  stack = {3, 2, 1, 0, 4, 5};
  moving = adjusting = -1;
}
void Game::profile(const std::filesystem::path &path, bool save) {
  if (save) {
    auto tmp = path;
    tmp += ".tmp";
    std::ofstream out(tmp);
    out << "SimAnt1 " << manualScale;
    for (int i = 0x31; i <= 0x36; ++i)
      out << ' ' << checked(i);
    for (auto &bank : users)
      for (int f : bank)
        out << ' ' << f;
    for (auto &c : children)
      out << '\n' << c.scale << ' ' << c.normal.x << ' ' << c.normal.y << ' '
          << c.normal.w << ' ' << c.normal.h;
    out.close();
    if (!out)
      throw std::runtime_error("Cannot write desktop profile " + tmp.string());
    std::filesystem::rename(tmp, path);
    return;
  }
  if (!std::filesystem::exists(path))
    return;
  std::ifstream in(path);
  String version;
  auto invalid = [&] { throw std::runtime_error("Invalid desktop profile " + path.string()); };
  if (!(in >> version >> manualScale) || version != "SimAnt1" || manualScale < 0 || manualScale > 7)
    invalid();
  for (int i = 0x31; i <= 0x36; ++i) {
    bool on;
    if (!(in >> on))
      invalid();
    if (on != checked(i))
      command(i);
  }
  for (auto &bank : users)
    for (int &f : bank)
      if (!(in >> f) || f < 0 || f > 15)
        invalid();
  for (auto &c : children) {
    auto &b = c.normal;
    if (!(in >> c.scale >> b.x >> b.y >> b.w >> b.h) ||
        c.scale < 0 || c.scale > 7 || b.x < 0 || b.y < 0 || b.w < 0 || b.h < 0 ||
        std::max({b.x,b.y,b.w,b.h}) > 100000)
      invalid();
  }
}
int Game::frontChild() const {
  for (auto it = stack.rbegin(); it != stack.rend(); ++it)
    if (children[*it].open)
      return *it;
  return -1;
}
int Game::over(Point p) const {
  for (auto i = stack.rbegin(); i != stack.rend(); i++)
    if (children[*i].open && contains(children[*i].rect, p))
      return *i;
  return -1;
}
void Game::raise(int i) {
  std::erase(stack, i);
  stack.push_back(i);
  children[i].open = true;
  if (i == 1)
    teach(LessonGoal::focus_map);
  if (i == 2)
    teach(LessonGoal::focus_behavior);
  if (i == 3)
    teach(LessonGoal::focus_caste);
}
void Game::play() {
  fillBox({0, 0, W, H}, 0xababab);
  // MapToYard swaps only Map and its ribbon. MapPlane2EditTab[0] and
  // BoundEditPosition keep the Edit origin and use the surface renderer.
  if (yard && world.plane != Plane::surface)
    world.switchPlane(Plane::surface);
  if (tiledYard != yard || tiledNest != (!yard && world.plane != Plane::surface))
    tile();
  if (!snapshot || snapshot->cells.front().at.plane != world.plane)
    snapshot = game.plane(world.plane);
  header();
  auto b = children[0].rect;
  Rect viewport{b.x + dpi, b.y + cap, b.w - 2 * dpi - px(15), b.h - cap - dpi - px(15)};
  world.resize(viewport);
  for (int i : stack)
    if (children[i].open)
      child(i);
  if (mini && !yard)
    miniMap();
  systemMenu();
  if (systemChild >= 0)
    childMenu();
}
void Game::child(int i) {
  ui.owner = i;
  Rect b = children[i].rect;
  bool active = true;
  for (auto it = stack.rbegin(); it != stack.rend() && *it != i; it++)
    if (children[*it].open)
      active = false;
  box(b, active ? white : 0xeeeeee, active);
  String names[] = {!editTitle.empty() ? editTitle : tr("title") + " - " + assets.lineAt(1001, int(state.type)),
                    assets.lineAt(1000, yard ? 9 + mode
                                        : world.plane != Plane::surface ||
                                                !scent
                                            ? int(world.plane)
                                        : scent == 1 ? 8
                                                     : scent + 2),
                    tr("controlBehavior"),
                    tr("controlCaste"),
                    tr("hist"),
                    cardTitle()};
  // A 1x panel or nest can be narrower than three high-DPI buttons.
  int buttonW = std::min(cap, b.w / 6);
  Rect sys{b.x + dpi, b.y + dpi, buttonW - dpi, cap - dpi};
  control(sys, "system" + to_string(i), tr("windowMenu"), [this, i] { systemChild = i; });
  if (ui.widgets().back().hovered)
    fillBox(sys, 0xd4e7fc);
  fillBox({middle(sys).x - px(5), middle(sys).y - dpi, px(10), dpi * 2}, pen);
  int buttonsWidth = (i < 2 || i == 5 ? 3 : 2) * buttonW;
  Rect title{b.x + buttonW, b.y, b.w - buttonsWidth - px(2), cap};
  if (title.w > 0) {
    check(SDL_SetRenderClipRect(r, &title));
    // A native-size Nest Map can have a 6x ribbon. Let its caption
    // shrink below the usual interface minimum to fit the raster.
    if (i == 1)
      text(title, names[i], px(14), active ? pen : 0x555555, -1, false, 1);
    else
      text(title, names[i], 14, active ? pen : 0x555555, -1);
    check(SDL_SetRenderClipRect(r, nullptr));
  }
  auto id = to_string(i);
  auto caption = [&](int n, String action, String glyph,
                     std::function<void()> fn) {
    Rect a{b.x + b.w - dpi - (n + 1) * buttonW, b.y + dpi, buttonW, cap - dpi};
    control(a, action + id, tr(action), fn);
    auto &w = ui.widgets().back();
    if (w.pressed || (flashTime && flash == w.id))
      fillBox(a, n ? 0x98c9ef : 0x9c2118);
    else if (w.hovered || w.focused)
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
  check(SDL_SetRenderClipRect(r, &client));
  fillBox(client, 0xc3c3c3);
  if (i == 0) {
    local();
    scrollBar(0);
    scrollBar(1);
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
  check(SDL_SetRenderClipRect(r, nullptr));
  ui.owner = -1;
}
bool Game::moveChild(Input in) {
  using A = Action;
  auto p = in.at;
  if (moving >= 0) {
    if (moving >= 20)
      scrollBar(moving - 20, true, in.action == A::release);
    else {
      int i = moving % 10;
      auto &b = children[i].rect;
      int dx = p.x - origin.x, dy = p.y - origin.y;
      if (moving >= 10) {
        b = beginRect;
        if (i >= 2 && i <= 4) {
          auto &im = panel(i);
          // The more strongly dragged axis selects the nearest art step.
          double sx = (resizeEdges & 1 ? -dx : dx) / double(im.width);
          double sy = (resizeEdges & 4 ? -dy : dy) / double(im.height);
          if (!(resizeEdges & 3))
            sx = 0;
          if (!(resizeEdges & 12))
            sy = 0;
          int steps = int(std::round(std::abs(sx) >= std::abs(sy) ? sx : sy));
          sizeChild(i, b, b.w + steps * im.width, b.h + steps * im.height);
          if (resizeEdges & 1)
            b.x = std::max(0, beginRect.x + beginRect.w - b.w);
          if (resizeEdges & 4)
            b.y = std::max(bar, beginRect.y + beginRect.h - b.h);
        } else
          sizeChild(i, b, b.w + dx, b.h + dy);
      } else {
        b.x = std::clamp(beginRect.x + dx, 0, std::max(0, W - b.w));
        b.y = std::clamp(beginRect.y + dy, bar, std::max(bar, H - b.h));
      }
    }
    if (in.action == A::release) {
      if (moving < 20)
        rememberChild(moving % 10);
      moving = -1;
    }
    return true;
  }
  return false;
}
// Bit 1 left, 2 right, 4 top, 8 bottom: the borders a press here would drag.
int Game::edgesAt(Point p, int front) const {
  if (!started || layer != Layer::none || drop >= 0 || front < 0)
    return 0;
  auto b = children[front].rect;
  int x = p.x - b.x, y = p.y - b.y, grip = px(16);
  if (front < 2 || front == 5)
    return !children[front].saved.w && x > b.w - grip && y > b.h - grip ? 2 | 8 : 0;
  if (ui.hit(p))
    return 0;
  if (y >= b.h - grip && (x < grip || x >= b.w - grip))
    return (x < grip ? 1 : 2) | 8;
  int edge = px(4);
  return (x < edge ? 1 : x >= b.w - edge ? 2 : 0) | (y < edge ? 4 : y >= b.h - edge ? 8 : 0);
}
void Game::shape(SDL_SystemCursor id) {
  if (!SDL_GetRenderWindow(r))
    return;
  if (!shapes.contains(id)) {
    auto cur = SDL_CreateSystemCursor(id);
    check(cur != nullptr);
    shapes.emplace(id, std::unique_ptr<SDL_Cursor, decltype(&SDL_DestroyCursor)>(cur, SDL_DestroyCursor));
  }
  check(SDL_SetCursor(shapes.at(id).get()));
}
void Game::pointerShape() {
  if (helpArmed) {
    check(SDL_SetCursor(questionCursor.get()));
    return;
  }
  int e = moving >= 10 && moving < 20 ? resizeEdges : moving < 0 && !pressed ? edgesAt(pointer, over(pointer)) : 0;
  shape(e == (1 | 4) || e == (2 | 8)   ? SDL_SYSTEM_CURSOR_NWSE_RESIZE
        : e == (2 | 4) || e == (1 | 8) ? SDL_SYSTEM_CURSOR_NESW_RESIZE
        : e & 3                        ? SDL_SYSTEM_CURSOR_EW_RESIZE
        : e                            ? SDL_SYSTEM_CURSOR_NS_RESIZE
                                       : SDL_SYSTEM_CURSOR_DEFAULT);
}
bool Game::pressChild(Input in, int front) {
  using A = Action;
  auto p = in.at;
  if (started && layer == Layer::none && drop < 0 && in.action == A::press &&
      front >= 0) {
    auto b = children[front].rect;
    raise(front);
    beginRect = b;
    int buttonW = std::min(cap, b.w / 6);
    bool sizable = front < 2 || front == 5;
    resizeEdges = edgesAt(p, front);
    if (resizeEdges && !sizable) {
      moving = 10 + front;
      return true;
    }
    if (children[front].saved.w && p.y < b.y + cap && in.delta == 2 &&
        p.x >= b.x + buttonW && p.x < b.x + b.w - 2 * buttonW) {
      activate("max" + to_string(front));
      return true;
    }
    if (resizeEdges) {
      moving = 10 + front;
      return true;
    }
    if (!children[front].saved.w && p.y < b.y + cap && p.x >= b.x + buttonW && p.x < b.x + b.w - (sizable ? 2 : 1) * buttonW) {
      if (sizable && in.delta == 2)
        activate("max" + to_string(front));
      else
        moving = front;
      return true;
    }
    if (front == 0)
      for (int j = 0; j < 2; j++)
        if (contains(scrolls[j], p)) {
          moving = 20 + j;
          scrollPart = 3;
          scrollBar(j, true);
          return true;
        }
  }
  return false;
}

void Game::editScroll(int axis, int cells) {
  tracking = edgePan = false;
  double delta = cells * 16 * world.scale;
  world.pan(axis ? 0 : delta, axis ? delta : 0);
  teach(LessonGoal::scroll_or_wait);
}

// DoEditScroll in tu_antedit_0000_00F4 uses a cell for line and visible
// columns/rows for page. The thumb retains the grab offset during capture.
void Game::scrollBar(int axis, bool input, bool release) {
  auto a = world.area;
  int d = px(15), span = axis ? a.h : a.w;
  auto &b = scrolls[axis];
  b = axis ? Rect{a.x + a.w, a.y, d, span} : Rect{a.x, a.y + a.h, span, d};
  auto strip = [&](int pos, int n) {
    return axis ? Rect{b.x, b.y + pos, d, n} : Rect{b.x + pos, b.y, n, d};
  };
  int cells = axis || world.plane != Plane::surface ? 64 : 128;
  double unit = 16 * world.scale;
  int pageCells = std::max(1, int(span / unit));
  int track = std::max(0, span - 2 * d);
  int size = std::clamp(track * pageCells / cells, std::min(track, px(10)), track);
  double range = std::max(0., cells * unit - span);
  double value = axis ? world.top : world.left;
  int start = d + (range ? int(std::round(value / range * (track - size))) : 0);
  int pos = axis ? pointer.y - b.y : pointer.x - b.x;
  if (moving == 20 + axis && !scrollPart)
    start = std::clamp(pos - scrollGrab, d, d + track - size);
  int partId = pos < d ? -1 : pos >= span - d ? 1 :
               pos < start ? -2 : pos >= start + size ? 2 : 0;
  if (input) {
    if (!range || size >= track)
      return;
    if (scrollPart == 3) {
      scrollPart = partId;
      scrollGrab = pos - start;
      repeatAt = now + 400;
      if (partId)
        editScroll(axis, std::abs(partId) == 1 ? partId : partId / 2 * pageCells);
    } else if (!scrollPart) {
      // SB_THUMBTRACK is gated by OptionStates[0]. SB_THUMBPOSITION always commits.
      if (!autoTrack && !release)
        return;
      double targetOffset = std::min(range, unit * std::round(
          double(start - d) * std::ceil(range / unit) / (track - size)));
      tracking = edgePan = false;
      world.pan(axis ? 0 : targetOffset - value, axis ? targetOffset - value : 0);
    } else if (contains(b, pointer) && scrollPart == partId && now >= repeatAt) {
      editScroll(axis, std::abs(partId) == 1 ? partId : partId / 2 * pageCells);
      repeatAt = now + 55;
    }
    return;
  }
  fillBox(b, silver);
  bool hot = over(pointer) == 0 && contains(b, pointer);
  for (int sign : {-1, 1}) {
    Rect button = strip(sign < 0 ? 0 : span - d, d);
    bool down = moving == axis + 20 && scrollPart == sign;
    fillBox(button, hot && partId == sign ? (down ? 0xbdbdbd : 0xdedede) : silver);
    auto m = middle(button);
    for (int k = 0; k < px(4); ++k) {
      int offset = sign * (px(2) - k);
      fillBox(axis ? Rect{m.x - k, m.y + offset, k * 2 + 1, 1}
                   : Rect{m.x + offset, m.y - k, 1, k * 2 + 1}, range ? pen : shade);
    }
  }
  if (range && size > 2 * dpi)
    fillBox(inset(strip(start, size), dpi), hot && !partId ? shade : 0xbababa);
}

bool Game::childKey(const String &key) {
  int i = frontChild();
  if (i < 0)
    return false;
  auto &c = children[i];
  systemChild = -1;
  if (key == "Ctrl+F4")
    c.open = false;
  else if (key == "Ctrl+Space") {
    systemChild = i;
    ui.focus.clear();
  } else if (key == "Ctrl+F6") {
    for (int j : stack)
      if (children[j].open) {
        raise(j);
        break;
      }
  } else if (key == "Ctrl+P" || key == "sizeWindow") {
    if (!c.saved.w) {
      adjusting = i + (key == "Ctrl+P" ? 0 : 10);
      beginRect = c.rect;
    }
  } else if (key == "Ctrl+Z") {
    if (i == 0)
      activate("max0");
  } else
    return false;
  return true;
}
void Game::childMenu() {
  int i = systemChild;
  auto &c = children[i];
  auto b = c.rect;
  bool sizable = i < 2 || i == 5;
  Rect list{b.x, b.y + cap};
  list.w = px(210);
  list.h = 6 * cap + 8 * dpi;
  list.x = std::min(list.x, W - list.w);
  list.y = std::min(list.y, H - list.h);
  ui.modal();
  box(list, white);
  String sysItems[] = {"restore", "moveWindow", "sizeWindow", "max", "close", "nextWindow"};
  bool enabledItems[] = {bool(c.saved.w), !c.saved.w, !c.saved.w,
                         sizable && !c.saved.w, true, true};
  for (int j = 0; j < 6; j++) {
    auto titleText = tr(sysItems[j]);
    Rect item{list.x + 3*dpi, list.y + 3*dpi + j*cap + (j == 5 ? 2*dpi : 0), list.w - 6*dpi, cap};
    control(item, "sys" + to_string(j), titleText, [this, i, j] {
      systemChild = -1;
      if (j == 0 || j == 3) {
        auto fn = buttons.at("max" + to_string(i));
        fn();
      } else
        childKey(j == 1 ? "Ctrl+P" : j == 2 ? "sizeWindow" : j == 4 ? "Ctrl+F4" : "Ctrl+F6");
    }, false, {}, !enabledItems[j]);
    auto &w = ui.widgets().back();
    if (w.hovered || w.focused)
      fillBox(item, 0xdbeeff);
    text(inset(item, px(5)), titleText, 14, w.disabled ? shade : pen, -1);
    if (j == 5)
      fillBox({item.x, item.y - dpi, item.w, dpi}, 0xdddddd);
    if (j >= 4)
      text(inset(item, px(5)), j == 4 ? "Ctrl+F4" : "Ctrl+F6", 14, pen, 1);
  }
}
} // namespace frontend
