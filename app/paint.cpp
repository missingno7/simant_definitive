#include "game.hpp"
#include <sstream>

namespace frontend {
void Game::fillBox(Rect b, Ink c, int border, int alpha) {
  fill(r, b,
       {float(c >> 16), float((c >> 8) & 255), float(c & 255), float(alpha)}, 0,
       border);
}
void Game::box(Rect b, Ink color, bool active) {
  fillBox(b, active ? royal : 0x999999);
  fillBox(inset(b, dpi), color);
}
int Game::width(const String &s, int size, bool bold) {
  return ui.fonts.measure(s, px(size), bold).x;
}
void Game::text(Rect b, const String &s, int size, Ink color, int align,
                bool bold, int artScale) {
  if (s.empty() || b.w <= 0 || b.h <= 0)
    return;
  int h = artScale ? size * artScale : px(size);
  auto m = ui.fonts.measure(s, h, bold);
  while ((m.x > b.w || m.y > b.h + (artScale ? 2 * artScale : px(3))) && h > (artScale ? 5 : px(8)))
    m = ui.fonts.measure(s, --h, bold);
  int x = b.x + (align < 0 ? 0 : align > 0 ? b.w - m.x : (b.w - m.x) / 2);
  ui.fonts.draw(s, h, bold, {x, b.y + (b.h - m.y) / 2},
                {Uint8(color >> 16), Uint8(color >> 8), Uint8(color), 255});
}
std::vector<String> Game::wrap(const String &s, int w, int size) {
  std::vector<String> lines;
  String run;
  std::istringstream input(s);
  for (String word; input >> word;) {
    auto next = run.empty() ? word : run + " " + word;
    if (!run.empty() && width(next, size, false) > w) {
      lines.push_back(run);
      run = word;
    } else
      run = next;
  }
  if (!run.empty())
    lines.push_back(run);
  return lines;
}
Texture Game::texture(int w, int h, const std::vector<render::Pixel> &data) {
  if (w <= 0 || h <= 0 || size_t(w) * size_t(h) != data.size())
    throw std::runtime_error("Invalid RGBA buffer for " + to_string(w) + "x" + to_string(h));
  Texture t(SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32,
                              SDL_TEXTUREACCESS_STATIC, w, h),
            SDL_DestroyTexture);
  check(bool(t));
  check(SDL_SetTextureScaleMode(t.get(), SDL_SCALEMODE_NEAREST));
  check(SDL_SetTextureBlendMode(t.get(), SDL_BLENDMODE_BLEND));
  check(SDL_UpdateTexture(t.get(), nullptr, data.data(), w * 4));
  return t;
}
SDL_Texture *Game::texture(const resources::ArtFrame &im) {
  auto it = pictures.find(&im);
  if (it == pictures.end())
    it = pictures.emplace(&im, texture(im.width, im.height, im.pixels)).first;
  return it->second.get();
}

void Game::pic(const resources::ArtFrame &im, Rect b, int k) {
  int w = k * im.width, h = k * im.height;
  auto dst = fr({b.x + (b.w - w) / 2, b.y + (b.h - h) / 2, w, h});
  check(SDL_RenderTexture(r, texture(im), nullptr, &dst));
}

void Game::control(Rect b, String id, String label, std::function<void()> fn,
                   bool selected, String tip, bool disabled) {
  if (tip.empty())
    tip = label;
  buttons.emplace(id, std::move(fn));
  auto layout = ui.floating(ui.row(pixels(b.w), pixels(b.h)), {b.x, b.y});
  CLAY(ui.control({id, label, selected ? Role::toggle : Role::button, selected,
                   disabled, tip},
                  layout)) {}
}

void Game::push(Rect b, String id, String name, std::function<void()> fn,
                bool on, String tip, bool disabled) {
  control(b, id, name, fn, on, tip, disabled);
  auto &w = ui.widgets().back();
  box(b,
      disabled    ? 0xececec
      : (w.pressed || (flashTime && flash == id)) ? 0xcce4f7
      : w.hovered ? 0xe4f2ff
      : on        ? 0xd7ecfc
                  : white,
      w.focused || on || w.hovered);
  text(inset(b, dpi), name, 13, disabled ? shade : pen);
  if (w.focused)
    fillBox(inset(b, 3 * dpi), royal, dpi);
}
Rect Game::crop(int win, int base, int j) const {
  auto &list =
      std::get<resources::Window>(assets.graphics.at(0, int16_t(win)).value)
          .objects;
  auto [x, y, a, b] = list.at(size_t(j)).bounds;
  auto ref = list.at(size_t(base)).bounds;
  return {x - ref[0], y - ref[1], a - x, b - y};
}
Rect Game::piece(Rect b, std::string_view name) const {
  auto &im = image(name);
  return sub(b, im.dx, im.dy, im.width, im.height, u);
}

void Game::hotPicture(Rect b, std::string_view name, String id,
                      String titleText, std::function<void()> fn, bool on,
                      String tip, bool disabled, int scale) {
  auto &im = image(name);
  int k = scale ? scale : u;
  Rect dest = sub(b, im.dx, im.dy, im.width, im.height, k);
  control(dest, id, titleText, fn, on, tip, disabled);
  auto &w = ui.widgets().back();
  if (!disabled && (w.pressed || on || (flashTime && flash == id)))
    pic(name, dest, k, 1);
  if (w.focused)
    fillBox(dest, royal, dpi);
}
Rect Game::popup(int w, int h, Point p) {
  w *= u;
  h *= u;
  return overlay = {std::clamp(p.x, 0, std::max(0, W - w)),
                    std::clamp(p.y, menuH, std::max(menuH, H - h)), w, h};
}
void Game::tooltip() {
  auto w = ui.find(ui.keyboard ? ui.focus : ui.hot);
  if (!w || !w->interactive || ui.hoverMs < 550 || w->tip.empty() ||
      drop >= 0 || w->id.starts_with("men") || w->id.starts_with("frame"))
    return;
  auto b = w->rect;
  int tw = std::min(width(w->tip, 13) + px(18), W / 2);
  auto lines = wrap(w->tip, tw - px(16), 13);
  int th = px(8 + int(lines.size()) * 20);
  Rect t{std::clamp(middle(b).x - tw / 2, 0, W - tw),
         b.y > H / 2 ? b.y - th - dpi : b.y + b.h + dpi, tw, th};
  box(t, 0xfffee4);
  int y = t.y + px(4);
  for (auto &l : lines) {
    text({t.x, y, tw, px(20)}, l, 13);
    y += px(20);
  }
}
} // namespace frontend
