#include "../../resources/src/reader.hpp"
#include "four.hpp"
#include <cmath>
namespace four {
// WINGANT type 132 packed DIB. Same database and LZSS reader as
// tools/art_catalogue.cpp.
void Game::ribbonArt() {
  namespace res = resources;
  auto env = SDL_getenv("SIMANT_WINDOWS_ASSETS");
  auto path =
      env ? std::filesystem::path(reinterpret_cast<const char8_t *>(env))
          : dir.parent_path().parent_path() / "simantw_recon" / "assets";
  topics = res::read_winhelp(path);
  for (String db : {"SHARED", "WINGANT"}) {
    auto index = res::detail::load(path / (db + ".NDX")),
         bytes = res::detail::load(path / (db + ".DAT"));
    res::detail::Reader ndx{index, path / (db + ".NDX")};
    int count = ndx.le();
    ndx.take(18);
    while (count--) {
      auto offset = ndx.le32();
      auto id = ndx.sle();
      auto kind = ndx.byte();
      auto flags = ndx.byte();
      if (db == "SHARED"
              ? !(kind == 6 && id == 0)
              : !((kind == 2 && (id == 7200 || (id >= 14300 && id <= 14563))) ||
                  (kind == 0 && (id == 34 || id == 35))))
        continue;
      res::detail::Reader data{bytes, path / (db + ".DAT"),
                               res::Key{db, kind, id}};
      auto rec = data.from(size_t(offset) + 20);
      auto length = rec.le();
      rec.take(2);
      rec = rec.part(length);
      res::Bytes payload;
      if (flags & 1) {
        auto size = rec.le();
        payload = res::detail::lzss(rec, size);
        rec.data = payload;
      }
      if (kind == 6) {
        menus =
            std::get<res::Menu>(res::decode({"SHARED", kind, id}, rec.data));
        continue;
      }
      if (kind == 0) {
        ribbons[id - 34] =
            std::get<res::Window>(res::decode({"HCEGANT", kind, id}, rec.data));
        continue;
      }
      if (id == 7200) {
        icons[id] =
            std::get<res::Picture>(res::decode({"HCEGANT", 2, id}, rec.data))
                .image;
        continue;
      }
      rec.take(2);
      rec.require(rec.byte() == 132, "Windows colour button");
      rec.take(5);
      auto &im = icons[id];
      im.width = rec.le();
      im.height = rec.le();
      size_t stride = (size_t(im.width) + 7) / 8 * 4;
      rec.require(rec.data.size() == stride * im.height,
                  "packed DIB scanlines");
      for (int y = im.height - 1; y >= 0; --y)
        for (size_t x = 0; x < im.width; ++x)
          im.pixels.push_back(Uint8(
              (rec.data[size_t(y) * stride + x / 2] >> (x % 2 ? 0 : 4)) & 15));
    }
  }
}
void Camera::clamp() {
  auto axis = [](double x, double length) {
    return length > 0 ? std::clamp(x, 0., length) : length / 2;
  };
  left = axis(left, (plane == Plane::surface ? 2048 : 1024) * scale - area.w);
  top = axis(top, 1024 * scale - area.h);
}
void Camera::resize(Rect b) {
  left += (area.w - b.w) * 0.5;
  top += (area.h - b.h) * 0.5;
  area = b;
  clamp();
}
void Camera::show(Location at, bool follow) {
  if (plane != at.plane)
    invalidate();
  plane = at.plane;
  following = follow;
  left = (at.x * 16 + 8) * scale - area.w / 2;
  top = (at.y * 16 + 8) * scale - area.h / 2;
  clamp();
  vx = vy = 0;
}
void Camera::pan(double dx, double dy) {
  following = false;
  left += dx;
  top += dy;
  clamp();
}
void Camera::magnify(double d, Point p) {
  anchor = {p.x - area.x, p.y - area.y};
  goal = std::clamp(goal + d, 1., 16.);
}
void Camera::animate(int ms) {
  if (goal != scale) {
    double next = scale + (goal - scale) * (1 - std::exp(-ms / 65.));
    if (std::abs(goal - next) < 0.003)
      next = goal;
    left = (left + anchor.x) * next / scale - anchor.x;
    top = (top + anchor.y) * next / scale - anchor.y;
    scale = next;
    zoom = int(std::round(scale));
    clamp();
  }
  double decay = std::exp(-ms / 75.);
  if (std::abs(vx) + std::abs(vy) > 0.01)
    pan(vx * (1 - decay), vy * (1 - decay));
  vx *= decay;
  vy *= decay;
}
Point Camera::project(Location at) const {
  return {area.x + int(std::round((at.x * 16 + 8) * scale - left)),
          area.y + int(std::round((at.y * 16 + 8) * scale - top))};
}
std::optional<Location> Camera::pick(Point p) const {
  double x = (p.x - area.x + left) / (16 * scale),
         y = (p.y - area.y + top) / (16 * scale);
  if (!contains(area, p) || x < 0 || y < 0 ||
      x >= (plane == Plane::surface ? 128 : 64) || y >= 64)
    return {};
  return Location{plane, int(x), int(y)};
}
void Camera::draw(Ui &ui, const Engine &game, std::optional<Location> cursor) {
  auto r = ui.renderer;
  if (!snapshot) {
    snapshot.emplace(game, plane);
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
    art.draw({w, h, {static_cast<render::Pixel *>(ptr), size_t(w) * 1024}},
             *snapshot, 0, 0, game.state().step);
    SDL_UnlockTexture(texture.get());
  }
  check(SDL_SetRenderClipRect(r, &area));
  fill(r, area, night);
  SDL_FRect dst{float(area.x - std::round(left)),
                float(area.y - std::round(top)), float(texture->w * scale),
                float(1024 * scale)};
  check(SDL_RenderTexture(r, texture.get(), nullptr, &dst));
  if (cursor) {
    auto p = project(*cursor);
    int rad = int(8 * scale);
    fill(r, {p.x - rad, p.y - rad, 2 * rad, 2 * rad}, blue, 0, ui.px(2));
  }
  check(SDL_SetRenderClipRect(r, nullptr));
}
} // namespace four
