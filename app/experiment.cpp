#include "game.hpp"
#include <fstream>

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
  int img = human() ? 5000 : state.type == GameType::quick ? 5010 : 5011;
  int x = ribbonCentre(10);
  auto b = popup(image(img).width, image(img).height,
                 {x - image(img).width * u / 2, bar});
  pic(img, b, u);
  if (img == 5011) {
    control(b, "dismiss", tr("dismiss"), [this] { close(); });
    return;
  }
  if (img == 5010) {
    hotPicture(
        b, 10, 1, 2, "experimentMode", tr("experimentMode"),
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
    auto c = crop(9, 1, 2 + j);
    if (contains(sub(b, c.x, c.y, c.w, c.h, u), pointer))
      flyout = j;
  }
  for (int j = 0; j < 8; ++j) {
    String id = j == 7 ? "returnAnt" : tools[j];
    hotPicture(
        b, 9, 1, 2 + j, id, tr(id),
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
  constexpr int wins[] = {0, 12, 15, 16, 17, 13, 14};
  int win = wins[flyout];
  auto a = crop(9, 1, 2 + flyout);
  auto &im = image(5000 + flyout);
  auto subMenu =
      popup(im.width, im.height, {b.x + (a.x + a.w) * u, b.y + a.y * u});
  pic(5000 + flyout, subMenu, u);
  auto labels = variants(flyout);
  int selected = variantsByTool[flyout];
  for (int j = 0; j < int(labels.size()); ++j) {
    auto c = crop(win, 1, 2 + j);
    if (contains(sub(subMenu, c.x, c.y, c.w, c.h, u), pointer))
      selected = j;
  }
  for (int j = 0; j < int(labels.size()); ++j) {
    auto id = labels[size_t(j)];
    hotPicture(
        subMenu, win, 1, j + 2, win == 13 ? "paint" + id : id, tr(id),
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

// RC MAGCURSOR through SPRAYCURSOR. The eight 32x32 monochrome RT_CURSOR
// records in the supplied SIMANTW.EXE start at 500736, spaced by 512.
// Each includes a hotspot, BITMAPINFOHEADER, two RGBQUADs, XOR and AND.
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
  if (id < 0) {
    if (window && !pointers.empty() &&
        SDL_GetCursor() != SDL_GetDefaultCursor())
      check(SDL_SetCursor(SDL_GetDefaultCursor()));
    return;
  }
  if (!pointers.contains(id)) {
    std::ifstream file(windowsAssets / "SIMANTW.EXE", std::ios::binary);
    Uint8 bytes[308]{}, data[128]{}, mask[128]{};
    file.seekg(501248 + id * 512);
    if (!file.read(reinterpret_cast<char *>(bytes), sizeof(bytes)) ||
        bytes[4] != 40 || bytes[8] != 32 || bytes[12] != 64 || bytes[18] != 1)
      throw std::runtime_error("Missing SIMANTW.EXE cursor R0" +
                               to_string(id + 1));
    for (int i = 0; i < 128; ++i) {
      int src = 52 + (31 - i / 4) * 4 + i % 4;
      mask[i] = Uint8(~bytes[src + 128]);
      data[i] = mask[i] ^ bytes[src];
    }
    if (!window) {
      // A software script has no system cursor. Apply the same AND/XOR
      // masks at the hotspot so captures also exercise inverse pixels.
      Rect area{pointer.x - bytes[0], pointer.y - bytes[2], 32, 32};
      Rect screen{0, 0, W, H}, clip{};
      if (!SDL_GetRectIntersection(&area, &screen, &clip))
        return;
      Surface pixels(SDL_RenderReadPixels(r, &clip), SDL_DestroySurface);
      check(bool(pixels));
      for (int y = 0; y < clip.h; ++y)
        for (int x = 0; x < clip.w; ++x) {
          int bit = (y + clip.y - area.y) * 32 + x + clip.x - area.x;
          int value = 128 >> (bit & 7);
          bool m = (mask[bit / 8] & value) != 0,
               d = (data[bit / 8] & value) != 0;
          if (!m && !d)
            continue;
          Ink ink = d ? 0 : white;
          if (!m) {
            Uint8 red{}, green{}, blueChannel{}, alpha{};
            check(SDL_ReadSurfacePixel(pixels.get(), x, y, &red, &green,
                                       &blueChannel, &alpha));
            ink = white ^ (Ink(red) * 65536 + Ink(green) * 256 + blueChannel);
          }
          fillBox({clip.x + x, clip.y + y, 1, 1}, ink);
        }
      return;
    }
    auto cur = SDL_CreateCursor(data, mask, 32, 32, bytes[0], bytes[2]);
    check(cur != nullptr);
    pointers.emplace(id,
                     std::unique_ptr<SDL_Cursor, decltype(&SDL_DestroyCursor)>(
                         cur, SDL_DestroyCursor));
  }
  if (SDL_GetCursor() != pointers.at(id).get())
    check(SDL_SetCursor(pointers.at(id).get()));
}
} // namespace frontend
