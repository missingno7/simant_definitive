#include "game.hpp"

namespace frontend {
// RibbonToolsMenu has no Tutorial case. The ribbon anchor is the centre
// of W34.10 in the client immediately below the ribbon.
int Game::ribbonCentre(int object) const {
  auto &rw = ribbons[0];
  auto &b = rw.objects.at(size_t(object)).bounds;
  return ribbon.x + ((b[0] + b[2]) / 2 - rw.bounds[0]) * u;
}
void Game::toolMenu() {
  if (state.type == GameType::tutorial)
    return;
  flyout = -1;
  show(human() ? Layer::toolsMenu : Layer::switchMode);
}

bool Game::holdMenu(Input in) {
  using A = Action;
  auto w = ui.hit(in.at);
  if (in.action == A::press && layer == Layer::none && drop < 0 && !yard && w &&
      w->id == "tools") {
    origin = in.at;
    toolMenu();
    toolPress = layer != Layer::none;
    return true;
  }
  if (layer == Layer::orders && held) {
    if (in.action == A::release) {
      if (w && w->interactive && buttons.contains(w->id))
        activate(w->id);
      else
        close();
    }
    return true;
  }
  if (layer != Layer::toolsMenu && layer != Layer::options &&
      layer != Layer::switchMode)
    return false;
  if (in.action == A::press) {
    origin = in.at;
    toolPress = true;
  }
  if (in.action == A::release && toolPress) {
    toolPress = false;
    auto ribbonTool = ui.find("tools");
    if (ribbonTool && contains(ribbonTool->rect, in.at))
      return true;
    if (w && w->interactive && buttons.contains(w->id)) {
      if (flyout > 0 && flyout < 7 && w->id == tools[flyout] &&
          !contains(w->rect, origin)) {
        tool = flyout;
        variant = variantsByTool[tool];
        close();
      } else
        activate(w->id);
    } else
      close();
  }
  return true;
}

void Game::palette() {
  String img = human() ? "menu.tools" : state.type == GameType::quick ? "menu.quick" : "menu.full";
  int x = ribbonCentre(10);
  auto b = popup(image(img).width, image(img).height,
                 {x - image(img).width * u / 2, bar});
  pic(img, b, u);
  if (img == "menu.full") {
    control(b, "dismiss", tr("dismiss"), [this] { close(); });
    return;
  }
  if (img == "menu.quick") {
    hotPicture(
        b, "menu.quick.switch", "experimentMode", tr("experimentMode"),
        [this] {
          close();
          apply(EnterExperiment{});
        },
        contains(b, pointer));
    return;
  }
  // MAINWNDPROC tracks the proximate item and opens the corresponding
  // flyout at its top right, leaving the parent visible and captured.
  for (int j = 0; j < 8; ++j) {
    if (contains(piece(b, img + "." + toolNames[j]), pointer))
      flyout = j;
  }
  for (int j = 0; j < 8; ++j) {
    String id = j == 7 ? "returnAnt" : tools[j];
    hotPicture(
        b, img + "." + toolNames[j], id, tr(id),
        [this, j] {
          if (j == 7) {
            close();
            if (apply(LeaveExperiment{}))
              focusPlayer();
          } else if (j == 0) {
            tool = variant = 0;
            close();
          } else {
            flyout = j;
            show(Layer::options);
          }
        },
        (flyout < 0 ? tool : flyout) == j);
  }
  if (flyout <= 0 || flyout >= 7)
    return;
  constexpr const char *rows[][5] = {
      {}, {"connected", "pebbles"}, {"open", "fill"}, {"black", "red"},
      {"single", "scatter"}, {"blackNest", "blackTrail", "redNest", "redTrail", "alarm"},
      {"scatter", "single"}};
  auto a = piece(b, img + "." + toolNames[flyout]);
  String menuName = String("menu.") + (flyout == 5 ? "trail" : toolNames[flyout]);
  auto &im = image(menuName);
  auto subMenu = popup(im.width, im.height, {a.x + a.w, a.y});
  pic(im, subMenu, u);
  auto row = [&](int j) { return menuName + "." + rows[flyout][j]; };
  auto labels = variants(flyout);
  int selected = variantsByTool[flyout];
  for (int j = 0; j < int(labels.size()); ++j) {
    if (contains(piece(subMenu, row(j)), pointer))
      selected = j;
  }
  for (int j = 0; j < int(labels.size()); ++j) {
    auto id = labels[size_t(j)];
    hotPicture(
        subMenu, row(j), flyout == 5 ? "paint" + id : id, tr(id),
        [this, j, choice = flyout] {
          tool = choice;
          variant = variantsByTool[tool] = j;
          close();
        },
        selected == j);
  }
}
std::vector<String> Game::variants(int choice) const {
  static const std::vector<String> choices[] = {
      {},
      {"wall", "rocks"},
      {"dig", "fill"},
      {"black", "red"},
      {"one", "scatter"},
      {"blackHome", "blackTrail", "redHome", "redTrail", "alarm"},
      {"spray", "stream"}};
  return choices[choice];
}

void Game::paintStroke(bool continuation) {
  if (stroke.empty())
    return;
  switch (tool) {
  case 1:
    if (world.plane == Plane::surface)
      apply(PaintWall{stroke, ctrl ? Barrier::erase : Barrier(variant),
                      continuation});
    break;
  case 2:
    apply(Excavate{stroke, (variant == 1) != ctrl, continuation});
    break;
  case 3:
    apply(PlaceAnt{stroke, Side(variant), continuation});
    break;
  case 4:
    apply(PaintFood{stroke, variant == 1, ctrl, continuation});
    break;
  case 5:
    if (world.plane == Plane::surface)
      apply(PaintScent{stroke, Scent((variant + 1) % 5), ctrl, continuation});
    break;
  case 6:
    apply(Kill{stroke, variant == 0, continuation});
    break;
  }
}
void Game::extendStroke(Input in, std::optional<Location> at) {
  if (at && at->plane == stroke.back().plane &&
      (*at != stroke.back() || (tool >= 5 && in.action != Action::release))) {
    stroke.push_back(*at);
    paintStroke(true);
    stroke = {*at};
  }
  if (in.action == Action::release) {
    stroke.clear();
    pressed = false;
  }
}

// SDL monochrome data and mask preserve the inspect lens destination XOR.
SDL_Cursor *Game::makeCursor(const resources::ArtFrame &im) {
  int w = im.width * u, h = im.height * u;
  auto source = [&](int i) {
    return size_t((i / w / u) * im.width + i % w / u);
  };
  if (im.invert.empty()) {
    std::vector<resources::Rgba> pixels(size_t(w * h));
    for (int i = 0; i < w * h; ++i)
      pixels[size_t(i)] = im.pixels[source(i)];
    Surface surface(SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_RGBA32, pixels.data(), w * 4),
                    SDL_DestroySurface);
    check(bool(surface));
    auto cur = SDL_CreateColorCursor(surface.get(), -im.dx * u, -im.dy * u);
    check(cur != nullptr);
    return cur;
  }
  if (w % 8)
    throw std::logic_error("Cursor width must be byte aligned");
  resources::Bytes data(size_t(w * h / 8)), mask(data.size());
  for (int i = 0; i < w * h; ++i) {
    auto ink = im.pixels[source(i)];
    auto bit = Uint8(128 >> (i % 8));
    if (ink.a)
      mask[size_t(i / 8)] |= bit;
    if ((ink.a && !ink.r) || im.invert[source(i)])
      data[size_t(i / 8)] |= bit;
  }
  auto cur = SDL_CreateCursor(data.data(), mask.data(), w, h, -im.dx * u, -im.dy * u);
  check(cur != nullptr);
  return cur;
}

void Game::toolCursor() {
  if (helpArmed)
    return;
  auto window = SDL_GetRenderWindow(r);

  int front = over(pointer);
  bool active = false;
  for (auto i = stack.rbegin(); i != stack.rend(); ++i)
    if (children[*i].open) {
      active = *i == front;
      break;
    }
  int id = -1;
  if (started && active && layer == Layer::none && drop < 0 && !mini &&
      (front == 0 || (front == 1 && shift)) && pick(pointer)) {
    if (human())
      id = tool;
    // SetFancyCursor has no non-experimental target cursor. The class
    // pointer stays in use during exchange and chase.
  }
  if (id < 0)
    return;
  if (!pointers.contains(id)) {
    const auto &im = image(String("cursor.") + toolNames[id]);
    if (!window) {
      // A software script has no system cursor. Apply the same AND/XOR
      // masks at the hotspot so captures also exercise inverse pixels.
      Rect area{pointer.x + im.dx * u, pointer.y + im.dy * u, im.width * u, im.height * u};
      Rect screen{0, 0, W, H}, clip{};
      if (!SDL_GetRectIntersection(&area, &screen, &clip))
        return;
      Surface pixels(SDL_RenderReadPixels(r, &clip), SDL_DestroySurface);
      check(bool(pixels));
      for (int y = 0; y < clip.h; ++y)
        for (int x = 0; x < clip.w; ++x) {
          auto bit = size_t((y + clip.y - area.y) / u * im.width + (x + clip.x - area.x) / u);
          auto pixel = im.pixels[bit];
          bool invert = !im.invert.empty() && im.invert[bit];
          if (!pixel.a && !invert)
            continue;
          Ink ink = pixel.r ? white : 0;
          if (invert) {
            Uint8 red{}, green{}, blueChannel{}, alpha{};
            check(SDL_ReadSurfacePixel(pixels.get(), x, y, &red, &green,
                                       &blueChannel, &alpha));
            ink = white ^ (Ink(red) * 65536 + Ink(green) * 256 + blueChannel);
          }
          fillBox({clip.x + x, clip.y + y, 1, 1}, ink);
        }
      return;
    }
    auto cur = makeCursor(im);
    pointers.emplace(id,
                     std::unique_ptr<SDL_Cursor, decltype(&SDL_DestroyCursor)>(
                         cur, SDL_DestroyCursor));
  }
  if (SDL_GetCursor() != pointers.at(id).get())
    check(SDL_SetCursor(pointers.at(id).get()));
}
} // namespace frontend
