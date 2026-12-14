#include "four.hpp"
#include <sstream>
namespace four {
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
                bool bold) {
  if (s.empty() || b.w <= 0 || b.h <= 0)
    return;
  int h = px(size);
  auto m = ui.fonts.measure(s, h, bold);
  while ((m.x > b.w || m.y > b.h + px(3)) && h > px(8))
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
  Texture t(SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32,
                              SDL_TEXTUREACCESS_STATIC, w, h),
            SDL_DestroyTexture);
  check(bool(t));
  check(SDL_SetTextureScaleMode(t.get(), SDL_SCALEMODE_NEAREST));
  check(SDL_SetTextureBlendMode(t.get(), SDL_BLENDMODE_BLEND));
  check(SDL_UpdateTexture(t.get(), nullptr, data.data(), w * 4));
  return t;
}
const resources::Image &Game::image(int id) const {
  if (icons.contains(id))
    return icons.at(id);
  return std::get<resources::Picture>(art.ui(2, int16_t(id))).image;
}
void Game::pic(int id, Rect b, int k, Rect crop) {
  auto &im = image(std::abs(id));
  if (!pictures.contains(id)) {
    std::vector<render::Pixel> data(size_t(im.width) * im.height, {0, 0, 0, 0});
    if (icons.contains(id)) {
      for (size_t i = 0; i < data.size(); ++i) {
        int v = im.pixels[i];
        auto ch = [v](int bit) {
          return Uint8(v == 8 ? 192 : (v & bit) ? v > 8 ? 255 : 128 : 0);
        };
        data[i] = {ch(1), ch(2), ch(4)};
      }
    } else {
      render::Canvas canvas{im.width, im.height, data};
      art.picture(canvas, 0, 0, int16_t(std::abs(id)));
      if (id < 0)
        for (int y = 0; y < im.height; ++y)
          for (int x = 0; x < im.width; ++x)
            art.invert(canvas, x, y);
    }
    pictures.emplace(id, texture(im.width, im.height, data));
  }
  if (!crop.w)
    crop = {0, 0, im.width, im.height};
  if (!k)
    k = std::max(1, std::min(b.w / crop.w, b.h / crop.h));
  int w = k * crop.w, h = k * crop.h;
  auto src = fr(crop),
       dst = fr({b.x + (b.w - w) / 2, b.y + (b.h - h) / 2, w, h});
  check(SDL_RenderTexture(r, pictures.at(id).get(), &src, &dst));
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
      : w.pressed ? 0xcce4f7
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
void Game::hotPicture(Rect b, int win, int base, int j, String id,
                      String titleText, std::function<void()> fn, bool on,
                      String tip, bool disabled) {
  auto &q =
      std::get<resources::Window>(assets.graphics.at(0, int16_t(win)).value)
          .objects.at(size_t(base))
          .payload;
  int img = q[0] + 256 * q[1];
  Rect piece = crop(win, base, j);
  Rect dest = sub(b, piece.x, piece.y, piece.w, piece.h, u);
  control(dest, id, titleText, fn, on, tip, disabled);
  auto &w = ui.widgets().back();
  if (w.pressed || on)
    pic(-img, dest, u, piece);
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
void Game::title() {
  if (!started) {
    fillBox({0, 0, W, H}, 0xababab);
    systemMenu();
  }
  ui.modal();
  auto &im = image(2500);
  auto b = popup(im.width, im.height,
                 {(W - im.width * u) / 2, (H + menuH - im.height * u) / 2});
  pic(2500, b, u);
  const char *names[] = {"quick",  "full",     "experimental",
                         "cancel", "tutorial", "load"};
  GameType types[] = {GameType::quick, GameType::full, GameType::experimental,
                      GameType::quick, GameType::tutorial};
  for (int i = 0; i < 6; i++) {
    String id = names[i];
    if (i == 3) {
      push(sub(b, 99, 231, 71, 21, u), id, tr(id), [this] {
        if (started)
          close();
        else
          quit = true;
      });
    } else
      hotPicture(b, 2, 1, i + 2, id, tr(id), [this, i, type = types[i % 5]] {
        if (i == 5)
          files(false);
        else
          start(type);
      });
  }
}
} // namespace four
