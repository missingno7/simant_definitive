#include "game.hpp"
#include <cmath>

namespace frontend {
static int minimumZoom(const Camera &camera, Rect area) {
  int width = camera.plane == Plane::surface ? 2048 : 1024;
  // Keep the focus in the unobstructed rectangle. A centred view must
  // have enough terrain on its right for the wider rows below the tiles.
  int span = area.w;
  for (auto band : camera.extra)
    if (band.h > 0)
      span = std::max(span, 2 * (band.x + band.w - area.x) - area.w);
  return std::max({1, (span + width - 1) / width, (area.h + 1023) / 1024});
}

void Camera::clamp() {
  auto axis = [](double x, double length) {
    return length > 0 ? std::clamp(x, 0., length) : length / 2;
  };
  left = axis(left, (plane == Plane::surface ? 2048 : 1024) * scale - area.w);
  top = axis(top, 1024 * scale - area.h);
}
void Camera::resize(Rect b) {
  // A larger viewport may outgrow even the entire plane at the old zoom.
  // Keep the focal point in world coordinates when raising the minimum.
  double minimum = minimumZoom(*this, b);
  double next = std::max(scale, minimum);
  left = (left + area.w * .5) * next / scale - b.w * .5;
  top = (top + area.h * .5) * next / scale - b.h * .5;
  scale = next;
  zoom = int(scale);
  goal = std::max(goal, minimum);
  area = b;
  clamp();
}
// SetMapPlane / ScrollToCenter. Store the centre in native pixels so a
// resize or zoom while away does not change the selected landmark.
void Camera::resetViews() {
  centres[1] = {64 * 16 + 8, 32 * 16 + 8};
  centres[2] = centres[3] = {32 * 16 + 8, 16 + 8};
  plane = Plane::surface;
  switchPlane(plane);
}
void Camera::remember() {
  centres[int(plane)] = {(left + area.w * .5) / scale,
                         (top + area.h * .5) / scale};
}
void Camera::switchPlane(Plane next) {
  if (next != plane)
    remember();
  auto c = centres[int(next)];
  plane = next;
  left = c.x * scale - area.w * .5;
  top = c.y * scale - area.h * .5;
  following = false;
  clamp();
  invalidate();
}
void Camera::setLayer(int next) {
  if (layer != next) {
    layer = next;
    invalidate();
  }
}
void Camera::show(Location at, bool follow) {
  if (plane != at.plane)
    remember();
  if (plane != at.plane)
    invalidate();
  plane = at.plane;
  following = follow;
  left = (at.x * 16 + 8) * scale - area.w / 2;
  top = (at.y * 16 + 8) * scale - area.h / 2;
  clamp();
}
void Camera::pan(double dx, double dy) {
  following = false;
  left += dx;
  top += dy;
  clamp();
}
void Camera::magnify(double d, Point p) {
  anchor = {p.x - area.x, p.y - area.y};
  goal = std::clamp(goal + d, double(minimumZoom(*this, area)), 16.);
  zoomTime = 0;
}
void Camera::animate(int ms) {
  // Every texel has the same integral footprint, even during a wheel burst.
  // Never feed an eased fractional rectangle into nearest-neighbour sampling.
  zoomTime = std::min(1000, zoomTime + ms);
  while (goal != scale && zoomTime >= 45) {
    zoomTime -= 45;
    double next = scale + (goal > scale ? 1 : -1);
    left = (left + anchor.x) * next / scale - anchor.x;
    top = (top + anchor.y) * next / scale - anchor.y;
    scale = next;
    zoom = int(scale);
    clamp();
  }
}
Point Camera::project(Location at) const {
  return {area.x + int(std::round((at.x * 16 + 8) * scale - left)),
          area.y + int(std::round((at.y * 16 + 8) * scale - top))};
}
std::optional<Location> Camera::pick(Point p) const {
  double x = (p.x - area.x + std::round(left)) / (16 * scale),
         y = (p.y - area.y + std::round(top)) / (16 * scale);
  if (!visible(p) || x < 0 || y < 0 ||
      x >= (plane == Plane::surface ? 128 : 64) || y >= 64)
    return {};
  return Location{plane, int(x), int(y)};
}
void Camera::draw(Ui &ui, const Engine &game, std::optional<Location> cursor) {
  auto r = ui.renderer;
  if (!snapshot) {
    snapshot.emplace(game, plane);
    // DoCalcTile (asmmod_ColorMap). Replace only the ground. Life is
    // composited above the selected scent tile by WorldArt.
    if (layer && plane == Plane::surface)
      for (auto &cell : snapshot->plane.cells) {
        const auto &s = cell.scent.value();
        int v[] = {0,          s.alarm,    s.black_home, s.black_trail,
                   s.red_home, s.red_trail};
        if (v[layer] > 16)
          cell.terrain_variant = Uint8(240 + (v[layer] >> 4));
      }
    if (pose && pose->at.plane == plane) {
      auto &cells = snapshot->plane.cells;
      for (auto &c : cells)
        if (c.occupant && c.occupant->controlled)
          c.occupant.reset();
      auto &c =
          cells.at(size_t(pose->at.y * snapshot->plane.width + pose->at.x));
      c.occupant = pose->body;
      if (pose->body.caste == Caste::queen && pose->body.heading) {
        constexpr int dx[] = {0, 1, 1, 1, 0, -1, -1, -1};
        constexpr int dy[] = {-1, -1, 0, 1, 1, 1, 0, -1};
        int heading = int(*pose->body.heading);
        int x = pose->at.x - dx[heading], y = pose->at.y - dy[heading];
        if (x >= 0 && x < snapshot->plane.width && y >= 0 && y < 64) {
          auto &tail = cells.at(size_t(y * snapshot->plane.width + x));
          tail.occupant = pose->body;
          tail.occupant->part = Segment::tail;
        }
      }
      if (pose->ground >= 0)
        c.terrain_variant = Uint8(pose->ground);
    }
    int w = snapshot->plane.width * 16, h = 1024;
    if (!texture || texture->w != w) {
      texture.reset(SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32,
                                      SDL_TEXTUREACCESS_STREAMING, w, h));
      check(bool(texture));
      check(SDL_SetTextureScaleMode(texture.get(), SDL_SCALEMODE_NEAREST));
    }
    void *ptr{};
    int pitch{};
    check(SDL_LockTexture(texture.get(), nullptr, &ptr, &pitch));
    if (pitch != 4 * w)
      throw std::runtime_error("World texture requires packed RGBA rows");
    render::Canvas canvas{
        w, h, {static_cast<render::Pixel *>(ptr), size_t(w) * 1024}};
    art.draw(canvas, *snapshot, 0, 0, game.state().step);
    if (laser && plane == Plane::surface)
      laser->draw(canvas, false);
    SDL_UnlockTexture(texture.get());
  }
  // Submit only the whole texels touching each strip. The software
  // renderer would otherwise scale the entire plane for each clip.
  int x = area.x - int(std::round(left)), y = area.y - int(std::round(top));
  for (auto band : {area, extra[0], extra[1]}) {
    if (band.w <= 0 || band.h <= 0)
      continue;
    check(SDL_SetRenderClipRect(r, &band));
    fill(r, band, night);
    int sx = (band.x - x) / zoom, sy = (band.y - y) / zoom;
    int right = std::min(texture->w, (band.x + band.w - x + zoom - 1) / zoom);
    int bottom = std::min(texture->h, (band.y + band.h - y + zoom - 1) / zoom);
    if (right <= sx || bottom <= sy)
      continue;
    auto src = fr({sx, sy, right - sx, bottom - sy});
    auto dst = fr({x + sx * zoom, y + sy * zoom, (right - sx) * zoom, (bottom - sy) * zoom});
    check(SDL_RenderTexture(r, texture.get(), &src, &dst));
  }
  check(SDL_SetRenderClipRect(r, &area));
  if (cursor) {
    auto p = project(*cursor);
    int rad = int(8 * scale);
    fill(r, {p.x - rad, p.y - rad, 2 * rad, 2 * rad}, blue, 0, ui.px(2));
  }
  check(SDL_SetRenderClipRect(r, nullptr));
}
} // namespace frontend
