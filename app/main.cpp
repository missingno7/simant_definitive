#include "game.hpp"
#include <SDL3/SDL_main.h>
#include <iostream>

namespace frontend {
void script(const char *path);

static void key(Game &app, const SDL_KeyboardEvent &e) {
  auto k = e.key;
  bool shift = (e.mod & SDL_KMOD_SHIFT) != 0;
  if (k == SDLK_TAB)
    app.input({shift ? Action::previous : Action::next});
  else if (k == SDLK_ESCAPE)
    app.input({Action::cancel});
  else if (k == SDLK_RETURN || k == SDLK_SPACE) {
    if (!e.repeat)
      app.input({Action::activate});
  } else {
    static const std::map<SDL_Keycode, Action> arrows{
        {SDLK_LEFT, Action::left},
        {SDLK_UP, Action::up},
        {SDLK_RIGHT, Action::right},
        {SDLK_DOWN, Action::down}};
    String name = SDL_GetKeyName(k);
    if (arrows.contains(k)) {
      if (!(e.mod & SDL_KMOD_CTRL)) {
        app.input({arrows.at(k)});
        return;
      }
      name = "pan" + name;
    } else if (e.repeat)
      return;
    if (k == SDLK_SLASH || k == SDLK_QUESTION)
      name = "?";
    if (k == SDLK_LALT || k == SDLK_RALT)
      name = "Alt";
    else if (!arrows.contains(k)) {
      if (e.mod & SDL_KMOD_CTRL)
        name = "Ctrl+" + name;
      else if (e.mod & SDL_KMOD_ALT)
        name = "Alt+" + name;
      else if (shift && k >= SDLK_KP_1 && k <= SDLK_KP_4)
        name = "Shift+" + to_string(1 + int(k - SDLK_KP_1));
      else if (shift && k == SDLK_KP_0)
        name = "Shift+0";
      else if (shift && k >= SDLK_0 && k <= SDLK_9)
        name = "Shift+" + name;
    }
    if (k == SDLK_EQUALS || k == SDLK_KP_PLUS)
      name = "+";
    if (k == SDLK_KP_MINUS)
      name = "-";
    app.input({Action::shortcut, {}, 0, name});
  }
}

static void desktop() {
  Assets assets;
  SDL_Rect bounds{};
  check(SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &bounds));
  int w0 = std::clamp(bounds.w * 9 / 10, bounds.w >= 1330 ? 1280 : 800, 3840);
  int h0 = std::clamp(bounds.h * 9 / 10, 550, 2160);
  std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
      SDL_CreateWindow(Strings{}("title").c_str(), w0, h0,
                       SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_RESIZABLE),
      SDL_DestroyWindow);
  check(bool(window));
  check(SDL_SetWindowMinimumSize(window.get(), 640, 480));
  std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
      SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
  check(bool(renderer));
  Game app(renderer.get(), assets,
           {SDL_rand_bits(), uint16_t(SDL_rand_bits()), SDL_rand_bits()}, true);
  auto size = [&] {
    int w{}, h{};
    check(SDL_GetWindowSizeInPixels(window.get(), &w, &h));
    if (w && h)
      app.resize(w, h, SDL_GetWindowDisplayScale(window.get()));
  };
  size();
  app.frame();
  auto last = SDL_GetTicks();
  while (!app.quit) {
    auto now = SDL_GetTicks();
    int elapsed = int(std::min<Uint64>(now - last, 1000));
    last = now;
    app.advance(elapsed);
    app.animate(elapsed);
    SDL_Event e{};
    while (SDL_PollEvent(&e)) {
      if (e.type >= SDL_EVENT_MOUSE_MOTION && e.type <= SDL_EVENT_MOUSE_WHEEL)
        check(SDL_ConvertEventToRenderCoordinates(renderer.get(), &e));
      // Later events in this batch must see the result of earlier activations.
      if (e.type == SDL_EVENT_KEY_DOWN ||
          e.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
          e.type == SDL_EVENT_MOUSE_BUTTON_UP)
        app.frame();
      app.ctrl = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;
      app.shift = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
      switch (e.type) {
      case SDL_EVENT_QUIT:
        return;
      case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
      case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
        size();
        break;
      case SDL_EVENT_KEY_DOWN:
        key(app, e.key);
        break;
      case SDL_EVENT_MOUSE_MOTION:
        app.input({Action::hover, {int(e.motion.x), int(e.motion.y)}});
        break;
      case SDL_EVENT_WINDOW_FOCUS_LOST:
        app.yardFocusLost();
        break;
      case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        app.input({Action::hover, {-1, -1}});
        break;
      case SDL_EVENT_MOUSE_BUTTON_DOWN:
      case SDL_EVENT_MOUSE_BUTTON_UP: {
        Point p{int(e.button.x), int(e.button.y)};
        bool press = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        if (e.button.button == SDL_BUTTON_RIGHT) {
          if (!press)
            app.input({Action::context, p, e.button.clicks == 2 ? 2 : 0});
        } else if (e.button.button == SDL_BUTTON_MIDDLE ||
                   e.button.button == SDL_BUTTON_LEFT) {
          bool drag = e.button.button == SDL_BUTTON_MIDDLE ||
                      (SDL_GetModState() & (SDL_KMOD_CTRL | SDL_KMOD_SHIFT));
          app.input({press ? Action::press : Action::release, p,
                     (drag ? 1 : 0) + (e.button.clicks == 2 ? 2 : 0)});
        }
        break;
      }
      case SDL_EVENT_MOUSE_WHEEL:
        if (e.wheel.y)
          app.input({Action::scroll,
                     {int(e.wheel.mouse_x), int(e.wheel.mouse_y)},
                     e.wheel.y > 0 ? 1 : -1});
        break;
      default:
        break;
      }
    }
    app.frame();
    SDL_Delay(14);
  }
}
} // namespace frontend

int main(int argc, char **argv) try {
  bool headless = argc == 3 && std::string_view(argv[1]) == "--script";
  if (argc != 1 && !headless)
    throw std::invalid_argument("Usage: simant [--script FILE]");
  if (headless)
    ui::check(SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy",
                                      SDL_HINT_OVERRIDE));
  ui::check(SDL_Init(SDL_INIT_VIDEO));
  ui::check(TTF_Init());
  if (headless && !SDL_getenv("SIMANT_ASSETS")) {
    std::cerr << "Set SIMANT_ASSETS for original game data\n";
    return 77;
  }
  if (headless)
    frontend::script(argv[2]);
  else
    frontend::desktop();
  TTF_Quit();
  SDL_Quit();
  return 0;
} catch (const std::exception &e) {
  std::cerr << "simant: " << e.what() << '\n';
  return 1;
}
