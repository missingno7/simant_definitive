#include "game.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

namespace frontend {
static void report(const Game &app) {
  auto s = app.engine().state();
  auto ant = app.engine().individual(s.player.body);
  std::cout << "step " << s.step << " hash " << app.engine().state_hash()
            << " followers " << s.player.followers;
  if (ant)
    std::cout << " plane " << int(ant->cell.plane) << " cell " << ant->cell.x
              << " " << ant->cell.y << " load " << int(ant->load);
  if (s.tutorial)
    std::cout << " lesson " << s.tutorial->number;
  std::cout << " hp " << s.player.health << " dug " << s.black.dug
            << " adults " << s.black.adults << " breeders " << s.black.males + s.black.young_queens
            << " storage " << s.black.stored_queens << " colonies " << s.black.colonies
            << " flight " << s.black.flight_remaining;
  if (!app.dialogs.empty())
    std::cout << " dialog " << app.dialogs.front().list;
  if (s.decision)
    std::cout << " decision " << int(s.decision->kind);
  std::cout << " focus " << app.ui.focus << '\n';
}

void script(const char *path) {
  std::ifstream file(
      std::filesystem::path(std::u8string(path, path + SDL_strlen(path))));
  int w{}, h{}, scale{};
  String header, language;
  if (!(file >> header >> w >> h >> scale >> language) || header != "display" ||
      (language != "en" && language != "cs") || scale < 75 || scale > 300 ||
      scale % 25 || w < 1280 * scale / 100 || h < 720 * scale / 100)
    throw std::invalid_argument(String(path) +
                                " needs display WIDTH HEIGHT SCALE en|cs");
  Surface surface(SDL_CreateSurface(w, h, SDL_PIXELFORMAT_RGBA32),
                  SDL_DestroySurface);
  check(bool(surface));
  std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
      SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
  check(bool(renderer));
  Assets assets;
  Game app(renderer.get(), assets, {3, 12345, 305419896});
  app.resize(w, h, 1, scale);
  app.ui.tr.czech = language == "cs";
  app.frame();
  auto click = [&](Point p) {
    app.input({Action::press, p});
    app.input({Action::release, p});
  };
  static const std::map<String, Action> keys{{"next", Action::next},
                                             {"previous", Action::previous},
                                             {"left", Action::left},
                                             {"right", Action::right},
                                             {"up", Action::up},
                                             {"down", Action::down},
                                             {"activate", Action::activate},
                                             {"cancel", Action::cancel}};
  std::optional<uint64_t> remembered;
  for (String lineText; std::getline(file, lineText);) {
    std::istringstream read(lineText);
    String op, arg;
    if (!(read >> op) || op.starts_with("#"))
      continue;
    int n{};
    Point p{};
    if (op == "intro" && !app.started)
      app.intro();
    else if (op == "desktop" && read >> arg >> n) {
      auto &edit = app.children[0];
      auto share = [&](size_t i) {
        return (app.state.settings.behavior.shares[i] * 100 + 0x3fff) / 65535;
      };
      const std::map<String, int> values{
          {"scale", app.u}, {"behaviorScale", app.panelScale(2)}, {"casteScale", app.panelScale(3)},
          {"historyScale", app.panelScale(4)}, {"forage", share(0)}, {"dig", share(1)}, {"nurse", share(2)},
          {"tool", app.tool}, {"inspecting", app.layer == Game::Layer::orders && app.actions.empty()},
          {"dialog", app.dialogs.empty() ? -1 : app.dialogs.front().list},
          {"trails", app.trails}, {"flight", app.state.black.flight_remaining},
          {"lesson", app.state.tutorial ? app.state.tutorial->number : 0},
          {"win", app.state.winner == Side::black}, {"front", app.frontChild()}, {"max", edit.saved.w != 0},
          {"width", edit.rect.w}, {"x", edit.rect.x}, {"y", edit.rect.y - app.bar},
          {"left", int(app.world.left)}, {"top", int(app.world.top)},
          {"plane", int(app.world.plane)}, {"yard", app.yard ? app.mode : -1},
          {"player", app.state.player.warning}, {"black", app.state.black.warning.value()},
          {"autoTrack", app.autoTrack}, {"effects", app.state.settings.effects},
          {"mapSlot", app.users[0][0]}, {"yardSlot", app.users[1][0]},
          {"placing", app.place}, {"automatic", app.state.settings.automatic_dispersal},
          {"paused", app.state.paused}, {"message", app.messageTime > 0},
          {"population", app.layer == Game::Layer::population},
          {"queens", app.state.black.stored_queens}, {"menu", app.drop},
          {"topic", int(app.topics.at(size_t(app.topic)).id)},
          {"pointerX", app.pointer.x}, {"pointerY", app.pointer.y}};
      if (values.at(arg) != n)
        throw std::runtime_error(lineText + " got " + to_string(values.at(arg)));
    } else if (op == "profile" && read >> arg && (arg == "save" || arg == "load")) {
      auto filePath = std::filesystem::path(reinterpret_cast<const char8_t *>(SDL_GetBasePath())) /
                      (std::filesystem::path(path).stem().string() + "-test.ini");
      app.profile(filePath, arg == "save");
      if (arg == "load") {
        app.resize(w, h, 1, scale);
        std::filesystem::remove(filePath);
      }
    } else if (op == "type" && read >> arg) {
      for (char c : arg)
        app.shortcut("letter:" + String(1, c));
    } else if (op == "watch" && read >> arg >> n) {
      // Stop on a real observation and position the camera just like aim.
      std::optional<Location> subject;
      while (n-- > 0 && !app.engine().pending() && !subject) {
        app.step(1);
        if (arg == "fight") {
          for (auto &a : app.engine().individuals())
            if (a.activity == Activity::fighting || a.caste == Caste::fight) {
              subject = a.cell;
              break;
            }
        } else if (arg == "foot") {
          if (auto f = app.engine().state().environment.foot)
            subject = Location{Plane::surface, f->left + f->width / 2,
                               f->top + f->height / 2};
        } else
          throw std::invalid_argument(lineText);
      }
      if (!subject)
        throw std::runtime_error("No subject: " + arg);
      app.tracking = false;
      app.world.show(*subject);
    } else if (op == "ctrl" && read >> n)
      app.ctrl = n != 0;
    else if (op == "shift" && read >> n)
      app.shift = n != 0;
    else if (op == "decision") {
      if (!app.engine().pending())
        throw std::runtime_error("Expected a decision");
    } else if (op == "lesson" && read >> n) {
      app.step(160);
      auto &lesson = app.state.tutorial;
      if (!lesson || lesson->number != n || app.dialogs.empty() ||
          app.dialogs.front().list != int(lesson->text)) {
        report(app);
        throw std::runtime_error("Expected " + lineText);
      }
    } else if (op == "remember") {
      remembered = app.engine().state_hash();
    } else if (op == "identical" || op == "changed") {
      if (!remembered || (*remembered == app.engine().state_hash()) != (op == "identical"))
        throw std::runtime_error("Expected " + op + " engine state");
    } else if (op == "focus" && read >> n) {
      app.focus(n != 0);
    } else if (op == "colony") {
      auto target = app.chosen;
      if (!app.game.yard().at(size_t(target.x)).at(size_t(target.y)).black)
        throw std::runtime_error("No black colony at placement");
    } else if (op == "ending" && read >> n && n > 0) {
      int budget = 1200;
      while (app.layer != Game::Layer::finish && app.state.step < unsigned(n) && --budget) {
        if (app.layer == Game::Layer::sequence) {
          app.animate(550);
          if (!app.eventPose && app.layer == Game::Layer::sequence)
            app.input({Action::activate});
        } else {
          auto before = app.state.step;
          app.step(unsigned(n) - before);
          if (before == app.state.step)
            throw std::runtime_error("Play stalled before result");
        }
      }
      if (app.layer != Game::Layer::finish)
        throw std::runtime_error("Expected game result");
    } else if (op == "battle" && read >> n) {
      while (n-- > 0 && app.layer == Game::Layer::none &&
             (!app.world.pose || app.world.pose->body.caste != Caste::fight))
        app.step(1);
      if (!app.world.pose || app.world.pose->body.caste != Caste::fight) {
        report(app);
        throw std::runtime_error("Player never fought");
      }
    } else if (op == "double" && read >> p.x >> p.y) {
      Location at{app.world.plane, p.x, p.y};
      if (!app.engine().inspect(at))
        throw std::runtime_error(lineText);
      if (!contains(app.world.area, app.world.project(at)))
        app.world.show(at);
      auto pt = app.world.project(at);
      app.input({Action::press, pt, 2});
      app.input({Action::release, pt, 2});
    } else if (op == "shot" && std::getline(read >> std::ws, arg))
      check(SDL_SavePNG(surface.get(), arg.c_str()));
    else if (op == "step" && read >> n && n >= 0)
      app.step(unsigned(n));
    else if (op == "wait" && read >> n && n >= 0 && n <= 60000)
      app.animate(n);
    else if (op == "advance" && read >> n && n >= 0 && n <= 60000)
      app.advance(n);
    else if (op == "key" && read >> arg)
      app.input({Action::shortcut, {}, 0, arg});
    else if (op == "click" && read >> arg) {
      auto wgt = app.ui.find(arg);
      if (!wgt || !wgt->interactive || wgt->disabled)
        throw std::runtime_error("Unavailable widget " + arg);
      click(middle(wgt->rect));
    } else if ((op == "cell" || op == "aim" || op == "hold" || op == "context") &&
               read >> p.x >> p.y) {
      Location at{app.world.plane, p.x, p.y};
      if (!app.engine().inspect(at))
        throw std::runtime_error("Outside map " + lineText);
      if (!app.world.following ||
          !contains(app.world.area, app.world.project(at))) {
        app.world.show(at);
        app.frame();
      }
      auto point = app.world.project(at);
      if (op == "cell")
        click(point);
      else if (op == "hold")
        app.input({Action::press, point});
      else
        app.input({op == "aim" ? Action::hover : Action::context, point});
    } else if ((op == "hover" || op == "press" || op == "release" ||
                op == "scroll") &&
               read >> p.x >> p.y) {
      if (op == "scroll" && !(read >> n))
        throw std::invalid_argument(lineText);
      app.input({op == "hover"     ? Action::hover
                 : op == "press"   ? Action::press
                 : op == "release" ? Action::release
                                   : Action::scroll,
                 p, n});
    } else if (keys.contains(op))
      app.input({keys.at(op)});
    else if (op == "expect") {
      String plane, load;
      int x{}, y{}, followers{};
      auto state = app.engine().state();
      auto body = app.engine().individual(state.player.body);
      if (!(read >> n >> plane >> x >> y >> load >> followers) || n < 0 ||
          state.step != unsigned(n) || !body ||
          plane != planes[int(body->cell.plane)] || x != body->cell.x ||
          y != body->cell.y || load != loads[int(body->load)] ||
          followers != state.player.followers) {
        report(app);
        throw std::runtime_error("Expectation failed " + lineText);
      }
    } else if (op == "report")
      report(app);
    else
      throw std::invalid_argument("Unknown or incomplete script line " +
                                  lineText);
    app.frame();
  }
}
} // namespace frontend
