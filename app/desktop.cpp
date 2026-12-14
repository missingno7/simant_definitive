#include "game.hpp"
#include <cmath>

namespace frontend {
void Game::resize(int w, int h, float density, int scale) {
  bool reflow = started && W > 0;
  bool opened[6]{};
  for (int j = 0; j < 6; ++j)
    opened[j] = children[j].open;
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
  layout();
  if (reflow)
    for (int j = 0; j < 6; ++j)
      children[j].open = opened[j];
  yardSize();
}
void Game::yardSize() {
  auto &c = children[1];
  if (yard && c.open && !c.saved.w &&
      (c.rect.h < 226 * u + 2 * cap || c.rect.w < 514 * u)) {
    autoYard = true;
    c.saved = c.rect;
    c.rect = {0, bar, W, H - bar};
    raise(1);
  } else if (!yard && autoYard) {
    if (c.saved.w)
      c.rect = c.saved;
    c.saved = {};
    autoYard = false;
  }
}
void Game::layout() {
  autoYard = false;
  int tw = 210 * u + 2 * dpi, th = 170 * u + cap + dpi;
  int right = std::min(W - 180 * dpi, std::max(2 * tw, W * 44 / 100));
  int edge = W - right;
  int split = H - th;
  children[0] = {{0, bar, edge, H - bar}};
  children[1] = {{edge, bar, right, split - bar}};
  children[2] = {{W - 2 * tw, split, tw, th}};
  children[3] = {{W - tw, split, tw, th}};
  children[4] = {{(W - 320 * u) / 2, (H + bar - 180 * u - cap) / 2,
                  320 * u + 2 * dpi, 180 * u + cap + dpi},
                 false};
  int iw = std::min(W, 320 * u + px(20)),
      ih = std::min(H - bar, 200 * u + cap + px(20));
  children[5] = {{(W - iw) / 2, (H + bar - ih) / 2, iw, ih}, false};
  moving = -1;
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
  if (i == 4)
    teach(LessonGoal::inspect_population);
}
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
  if (mini && !yard)
    miniMap();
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
bool Game::moveChild(Input in) {
  using A = Action;
  auto p = in.at;
  if (moving >= 0) {
    if (moving >= 20)
      scroll(moving - 20, moving == 20 ? p.x : p.y);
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
    if (in.action == A::release)
      moving = -1;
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
    if (sizable && p.x > b.x + b.w - px(16) && p.y > b.y + b.h - px(16)) {
      moving = 10 + front;
      return true;
    }
    if (p.y < b.y + cap && p.x < b.x + b.w - (sizable ? 2 : 1) * cap) {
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
          scroll(j, j ? p.y : p.x);
          return true;
        }
  }
  return false;
}
} // namespace frontend
