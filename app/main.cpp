#include "game.hpp"
#include <SDL3/SDL_main.h>
#include <iostream>
#include <fstream>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace frontend {
void script(const char *path);

static void key(Game &app, const SDL_KeyboardEvent &e) {
  auto k = e.key;
  bool shift = (e.mod & SDL_KMOD_SHIFT) != 0;
  bool ctrl = (e.mod & SDL_KMOD_CTRL) != 0;
  bool alt = (e.mod & SDL_KMOD_ALT) != 0;
  if (k == SDLK_TAB)
    app.input({shift ? Action::previous : Action::next});
  else if (k == SDLK_ESCAPE)
    app.input({Action::cancel});
  else if (k == SDLK_SPACE && (ctrl || (app.started && !app.ui.keyboard &&
           app.layer == Game::Layer::none && app.drop < 0))) {
    if (!e.repeat)
      app.shortcut(ctrl ? "Ctrl+Space" : "Space");
  } else if (k == SDLK_RETURN || k == SDLK_SPACE) {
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
    if (k >= SDLK_A && k <= SDLK_Z && !ctrl && !alt && app.started &&
        app.layer == Game::Layer::none && app.drop < 0 && !app.menuFocus) {
      if (k == SDLK_J && SDL_GetKeyboardState(nullptr)[SDL_SCANCODE_TAB])
        app.input({Action::shortcut, {}, 0, "Tab+J"});
      else
        app.input({Action::shortcut, {}, 0, "letter:" + name});
      return;
    }
    if (k == SDLK_KP_0)
      name = "0";
    if (k >= SDLK_KP_1 && k <= SDLK_KP_4)
      name = to_string(1 + int(k - SDLK_KP_1));
    if (k == SDLK_SLASH || k == SDLK_QUESTION)
      name = "?";
    if (k == SDLK_LALT || k == SDLK_RALT)
      name = "Alt";
    else if (!arrows.contains(k)) {
      if ((e.mod & SDL_KMOD_CTRL) && k == SDLK_KP_2)
        name = "Ctrl+2";
      else if (e.mod & SDL_KMOD_CTRL)
        name = "Ctrl+" + name;
      else if (e.mod & SDL_KMOD_ALT)
        name = "Alt+" + name;
      else if (shift && k >= SDLK_KP_1 && k <= SDLK_KP_4)
        name = "Shift+" + to_string(1 + int(k - SDLK_KP_1));
      else if (shift && k == SDLK_KP_0)
        name = "Shift+0";
      else if (shift && ((k >= SDLK_0 && k <= SDLK_9) || k == SDLK_F1 || k == SDLK_BACKSPACE))
        name = "Shift+" + name;
    }
    if (k == SDLK_EQUALS || k == SDLK_KP_PLUS)
      name = ctrl && k == SDLK_KP_PLUS ? "Ctrl+F6" : "+";
    if (k == SDLK_KP_MINUS)
      name = ctrl ? "Ctrl+F4" : "-";
    app.input({Action::shortcut, {}, 0, name});
  }
}

#ifdef _WIN32
// WINMAIN checks AntRoot before creating a window. SDL uses a common
// window class, so distinguish this host by a private window property.
static constexpr auto rootProperty = L"SimAnt.Desktop.AntRoot";
static BOOL CALLBACK findRoot(HWND hwnd, LPARAM result) {
  if (!GetPropW(hwnd, rootProperty))
    return TRUE;
  *reinterpret_cast<HWND *>(result) = hwnd;
  return FALSE;
}
struct HostIcons {
  HWND host;
  HICON icons[11]{};
  int current = -1;
  Uint64 deadline{};
  explicit HostIcons(SDL_Window *window) {
    host = static_cast<HWND>(SDL_GetPointerProperty(SDL_GetWindowProperties(window),
                                                   SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr));
    if (!host || !SetPropW(host, rootProperty, host))
      throw std::runtime_error("Cannot register SimAnt desktop window");
  }
  void update(const Game &app, Uint64 now) {
    bool minimized = IsIconic(host);
    if (minimized && now < deadline)
      return;
    deadline = now + (GetForegroundWindow() == host ? 17 : 170);
    // MYTIMERFUNC uses SRand1(7). D12 keeps this draw outside simulation.
    int n = 0;
    if (minimized && app.started && !app.state.paused)
      n = app.state.winner ? (*app.state.winner == Side::black ? 10 : 9)
                           : 1 + int(SDL_rand_bits() & 7);
    if (n == current)
      return;
    if (!icons[n]) {
      auto name = String(n < 2 ? "R0" : "R") + to_string(8 + n) + ".ICO";
      auto path = app.windowsAssets.parent_path() / "src/resources/payloads" / name;
      icons[n] = static_cast<HICON>(LoadImageW(nullptr, path.c_str(), IMAGE_ICON, 0, 0, LR_LOADFROMFILE));
      if (!icons[n])
        throw std::runtime_error("Cannot load SimAnt icon " + path.string());
    }
    for (auto size : {ICON_SMALL, ICON_BIG})
      SendMessageW(host, WM_SETICON, WPARAM(size), reinterpret_cast<LPARAM>(icons[n]));
    current = n;
  }
  ~HostIcons() {
    RemovePropW(host, rootProperty);
    for (auto size : {ICON_SMALL, ICON_BIG})
      SendMessageW(host, WM_SETICON, WPARAM(size), 0);
    for (auto icon : icons)
      if (icon)
        DestroyIcon(icon);
  }
};
#endif

static void desktop() {
#ifdef _WIN32
  HWND previous{};
  EnumWindows(findRoot, reinterpret_cast<LPARAM>(&previous));
  if (previous) {
    if (IsIconic(previous))
      ShowWindow(previous, SW_RESTORE);
    BringWindowToTop(previous);
    SetForegroundWindow(previous);
    return;
  }
#endif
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
#ifdef _WIN32
  HostIcons host(window.get());
#endif
  std::unique_ptr<SDL_Cursor, decltype(&SDL_DestroyCursor)> busy(
      SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_WAIT), SDL_DestroyCursor);
  check(bool(busy));
  auto profile = std::filesystem::path(reinterpret_cast<const char8_t *>(SDL_GetBasePath())) / "Desktop.ini";
  app.profile(profile, false);
  auto size = [&] {
    int w{}, h{};
    check(SDL_GetWindowSizeInPixels(window.get(), &w, &h));
    if (w && h) {
      auto cursor = SDL_GetCursor();
      check(SDL_SetCursor(busy.get()));
      app.resize(w, h, SDL_GetWindowDisplayScale(window.get()));
      check(SDL_SetCursor(cursor));
    }
  };
  size();
  app.intro();
  app.frame();
  auto last = SDL_GetTicks();
  while (!app.quit) {
    auto now = SDL_GetTicks();
#ifdef _WIN32
    host.update(app, now);
#endif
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
        if (!app.started || app.state.decision)
          app.quit = true;
        else if (app.layer == Game::Layer::none)
          app.fileCommand(8);
        break;
      case SDL_EVENT_WINDOW_FOCUS_GAINED:
        app.sound.focus(true);
        check(SDL_SetCursor(SDL_GetDefaultCursor()));
        break;
      case SDL_EVENT_WINDOW_FOCUS_LOST:
        app.sound.focus(false);
        check(SDL_SetCursor(busy.get()));
        app.ui.down.clear();
        app.pressed = app.edgePan = false;
        app.moving = -1;
        app.yardFocusLost();
        if (app.layer == Game::Layer::about)
          app.close();
        if (app.assigning || app.drop >= 0 || app.systemChild >= 0)
          app.close();
        break;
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
      case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        app.input({Action::hover, {-1, -1}});
        break;
      case SDL_EVENT_MOUSE_BUTTON_DOWN:
      case SDL_EVENT_MOUSE_BUTTON_UP: {
        Point p{int(e.button.x), int(e.button.y)};
        bool press = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        if (e.button.button == SDL_BUTTON_RIGHT) {
          if (press)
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
    if (SDL_GetWindowFlags(window.get()) & SDL_WINDOW_INPUT_FOCUS)
      check(SDL_SetCursor(app.helpArmed ? app.questionCursor.get() : SDL_GetDefaultCursor()));
    app.frame();
    SDL_Delay(14);
  }
  app.profile(profile, true);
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
