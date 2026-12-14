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
  dpi = displayScale;
  ui.scale = dpi * 100;
  cap = ui.fonts.measure("Ag", px(14), false).y + px(10);
  menuH = cap - px(3);
  u = std::clamp(manualScale ? manualScale : 2 * dpi, 1,
                 std::max(1, std::min(w / 636, (h - 3 * cap) / 251)));
  // Two native art pixels per logical picture pixel at normal desktop DPI.
  // Keep the text readable even when the smallest art size is requested.
  if (manualScale) {
    ui.scale = std::max(85, u * 50);
    dpi = std::max(1, (ui.scale + 50) / 100);
    cap = ui.fonts.measure("Ag", px(14), false).y + px(10);
    menuH = cap - px(3);
  }
  bar = menuH + 73 * u;
  ribbon = {(W - 636 * u) / 2, menuH, 636 * u, 73 * u};
  if (initial)
    layout();
  else
    for (int j = 0; j < 6; ++j)
      fitChild(j);
}
void Game::fitChild(int i) {
  auto &c = children[i];
  Rect b = authored[i];
  // win_Open subtracts the ribbon height from the y offset. Clamp
  // captions to the available client so every window can still be moved.
  b = sub({0, menuH}, b.x, b.y, b.w, b.h, u);
  if (c.scale) {
    auto scale = [&](int v) { return (v * u + c.scale / 2) / c.scale; };
    b = {scale(c.normal.x), bar + scale(c.normal.y), scale(c.normal.w), scale(c.normal.h)};
  }
  if (i == 2 || i == 3 || i == 4) {
    auto &im = image(i == 2 ? 4600 : i == 3 ? 4620 : 16000);
    b.w = im.width * u + 2 * dpi;
    b.h = im.height * u + cap + dpi;
  }
  if (i == 5 && !c.scale) {
    b.w = 320 * u + px(20) + 2 * dpi;
    b.h = 200 * u + cap + dpi + px(20);
  }
  b.w = std::min(W, std::max(px(160), b.w));
  b.h = std::min(H - bar, std::max(px(100), b.h));
  b.x = std::clamp(b.x, 0, W - b.w);
  b.y = std::clamp(b.y, bar, H - b.h);
  if (c.saved.w) {
    c.saved = b;
    c.rect = {0, bar, W, H - bar};
  } else
    c.rect = b;
}
void Game::rememberChild(int i) {
  auto &c = children[i];
  c.normal = c.rect;
  c.normal.y -= bar;
  c.scale = u;
}
void Game::layout() {
  for (int j = 0; j < 6; ++j) {
    children[j].open = j < 4;
    fitChild(j);
  }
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
  if (!snapshot || snapshot->cells.front().at.plane != world.plane)
    snapshot = game.plane(world.plane);
  header();
  auto b = children[0].rect;
  world.resize(
      {b.x + dpi, b.y + cap, b.w - 2 * dpi - px(15), b.h - cap - dpi - px(15)});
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
                                                !scent || scent == 6
                                            ? int(world.plane)
                                        : scent == 1 ? 8
                                                     : scent + 2),
                    tr("controlBehavior"),
                    tr("controlCaste"),
                    tr("hist"),
                    cardTitle()};
  Rect sys{b.x + dpi, b.y + dpi, cap - dpi, cap - dpi};
  control(sys, "system" + to_string(i), tr("windowMenu"), [this, i] { systemChild = i; });
  if (ui.widgets().back().hovered)
    fillBox(sys, 0xd4e7fc);
  fillBox({middle(sys).x - px(5), middle(sys).y - dpi, px(10), dpi * 2}, pen);
  text({b.x + cap, b.y, b.w - 3 * cap - px(2), cap}, names[i], 14,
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
  check(SDL_SetRenderClipRect(r, &client));
  fillBox(client, 0xc3c3c3);
  if (i == 0) {
    local();
    scrollBar(0);
    scrollBar(1);
  } else if (i == 1) {
    if (yard)
      property();
    else {
      int overlayMode = scent;
      if (trails && !scent)
        scent = 6;
      overview();
      scent = overlayMode;
    }
  } else if (i <= 3) {
    triangle(client, i - 2);
  } else if (i == 4)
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
        b.w = std::clamp(beginRect.w + dx, std::min(px(160), W - b.x), W - b.x);
        b.h = std::clamp(beginRect.h + dy, std::min(px(100), H - b.y), H - b.y);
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
bool Game::pressChild(Input in, int front) {
  using A = Action;
  auto p = in.at;
  if (started && layer == Layer::none && drop < 0 && in.action == A::press &&
      front >= 0) {
    auto b = children[front].rect;
    raise(front);
    beginRect = b;
    bool sizable = front < 2 || front == 5;
    if (children[front].saved.w && p.y < b.y + cap && in.delta == 2 &&
        p.x >= b.x + cap && p.x < b.x + b.w - 2 * cap) {
      activate("max" + to_string(front));
      return true;
    }
    if (!children[front].saved.w && sizable && p.x > b.x + b.w - px(16) && p.y > b.y + b.h - px(16)) {
      moving = 10 + front;
      return true;
    }
    if (!children[front].saved.w && p.y < b.y + cap && p.x >= b.x + cap && p.x < b.x + b.w - (sizable ? 2 : 1) * cap) {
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
  bool enabledItems[] = {bool(c.saved.w), !c.saved.w, sizable && !c.saved.w,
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
