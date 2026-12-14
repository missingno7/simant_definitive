#include "game.hpp"

namespace frontend {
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

  balloon(a, z);
  if (human() && contains(a, pointer) && layer == Layer::none)
    pic(5100 + tool, {pointer.x + px(8), pointer.y + px(8), 16 * u, 16 * u}, u);
  check(SDL_SetRenderClipRect(r, nullptr));
}
void Game::focusPlayer() {
  if (actor) {
    tracking = true;
    cursor.reset();
    world.show(actor->cell, true);
    edgePan = false;
    teach(LessonGoal::center_player);
  }
}
void Game::view(Plane plane) {
  close();
  yard = false;
  cursor.reset();
  tracking = false;
  scent = 0;
  mapScale = mapGoal = 1;
  mapX = mapY = 0;
  if (plane == Plane::surface)
    teach(LessonGoal::view_surface);
  if (actor && actor->cell.plane == plane) {
    focusPlayer();
    return;
  }
  Location at{plane, plane == Plane::surface ? 64 : 32,
              plane == Plane::surface ? 32 : 8};
  Side side = plane == Plane::red_nest || (plane == Plane::surface &&
                                           world.plane == Plane::red_nest)
                  ? Side::red
                  : Side::black;
  auto cells = game.plane(plane).value();
  for (auto &c : cells.cells)
    if ((plane == Plane::surface && c.entrance && c.entrance->colony == side) ||
        (plane != Plane::surface && c.occupant &&
         c.occupant->caste == Caste::queen)) {
      at = c.at;
      break;
    }
  world.show(at);
}
} // namespace frontend
