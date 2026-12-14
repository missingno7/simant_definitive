#include "game.hpp"
#include "../resources/src/reader.hpp"
#include <sstream>

namespace frontend {
namespace {
// TickCount = GetTickCount()/55. MacTickCount = 3*TickCount.
// DialogWaitInit multiplies its argument by 18, unlike myDelay.
constexpr int tick = 55;
constexpr int waitMs(int seconds) { return seconds * 18 * tick; }
constexpr int delayMs(int mac) { return mac / 3 * tick; }
constexpr int animationMs(int mac) { return (mac + 2) / 3 * tick; }
}

// ShowIntro, CustomerIDDialog and DecodeString. Read the installed data
// segment as bytes only. Never persist the registration or log its contents.
void Game::registration(const std::filesystem::path &path) {
  namespace res = resources::detail;
  auto file = path / "SIMANTW.EXE";
  auto bytes = res::load(file);
  res::Reader exe{bytes, file};
  const auto header = exe.from(exe.from(60).le32());
  header.from(0).tag("NE");
  auto alignment = header.from(50).le();
  header.require(alignment <= 16, "NE segment alignment");
  auto segment = header.from(header.from(34).le() + 7 * 8);
  size_t offset = size_t(segment.le()) << alignment;
  auto name = exe.from(offset).part(segment.le()).from(0x8b3e).take(46);
  String customer, number(8, '\0');
  for (auto v : name) {
    if (!v)
      break;
    customer += char((v << 4) | (v >> 4));
  }
  for (int i = 0; i < 256; ++i) {
    auto &c = number[size_t(i % 8)];
    c = char((c + Sint8(name[size_t(i % 30)]) + i) % 10 + '0');
  }
  dialogText[0] = {"", customer, " ", "", number, " "};
}

void Game::intro() {
  auto &lines = dialogText.at(0);
  lines[0] = dialogText.at(131).at(0);
  lines[3] = dialogText.at(132).at(0);
  dialogs.push_back({Dialog::intro});
  dialogs.push_back({Dialog::picture});
  nextDialog();
}

// Keep the engine's ordering, including pictures ahead of a decision.
// A mandatory Picture is never filtered a second time by the Events switch.
void Game::queueDialog(const EventData &e) {
  auto illustration = [&](int key) {
    return key ? &assets.artwork.illustration(key).front() : nullptr;
  };
  if (auto l = std::get_if<LessonGiven>(&e)) {
    lessonOrigin = scrollPosition();
    dialogs.push_back({Dialog::picture, illustration(int(l->illustration)), int(l->text)});
  } else if (auto p = std::get_if<Picture>(&e)) {
    if (p->mandatory || state.settings.pictures)
      dialogs.push_back({Dialog::picture, illustration(int(p->illustration)), int(p->text)});
  } else if (std::holds_alternative<Payoff>(e)) {
    dialogs.push_back({Dialog::payoff, &image("scene.payoff")});
  } else if (state.settings.pictures) {
    if (auto predator = std::get_if<Predator>(&e)) {
      if (predator->cause == DeathCause::spider)
        dialogs.push_back({Dialog::spiderBite, &image("scene.spider")});
      else
        dialogs.push_back({Dialog::lion, &image("scene.antlion")});
    } else if (auto n = std::get_if<Notice>(&e))
      dialogs.push_back({Dialog::yellow, illustration(int(n->picture)), 23 + int(n->message)});
    else if (std::holds_alternative<Meal>(e))
      dialogs.push_back({Dialog::yellow, &image("scene.eat")});
  }
}

void Game::nextDialog() {
  dialogPressed = false;
  dialogMs = frameIndex = 0;
  tailAt = -1;
  moving = -1;
  first.reset();
  if (dialogs.empty() && state.decision) {
    switch (state.decision->kind) {
    case Decision::Kind::relocation:
      close();
      yard = true;
      mode = 2;
      propertyView.step.reset();
      propertyView.preview.reset();
      propertyView.prompt.clear();
      place = false;
      chosen = state.patch;
      raise(1);
      return;
    case Decision::Kind::result:
      show(Layer::finish);
      return;
    case Decision::Kind::payoff:
      dialogs.push_back({Dialog::payoff, &image("scene.payoff")});
      break;
    }
  }
  if (dialogs.empty()) {
    close();
    return;
  }
  show(Layer::sequence);
  auto d = dialogs.front();
  switch (d.type) {
  case Dialog::intro:
  case Dialog::spiderBite:
  case Dialog::lion:
  case Dialog::yellow:
    break;
  case Dialog::payoff:
    yard = true;
    mode = 0;
    raise(1);
    break;
  case Dialog::picture: break;
  }
}

void Game::dismissDialog() {
  auto d = dialogs.front();
  dialogs.pop_front();
  if (d.type == Dialog::picture)
    sound.pictureDone();
  else if (d.type != Dialog::yellow || dialogMs < delayMs(300) + waitMs(3))
    sound.interrupt();
  syncPose();
  if (d.type == Dialog::spiderBite) {
    dialogs.push_front({Dialog::picture, &image("scene.spider"), 10047 + SDL_rand(2)});
    dialogMs = 0;
    dialogPressed = false;
    ui.down.clear();
    return;
  }
  if (d.type == Dialog::payoff && state.decision &&
      state.decision->kind == Decision::Kind::payoff) {
    close();
    apply(Acknowledge{state.decision->id});
  } else
    nextDialog();
}

void Game::tickDialog(int ms) {
  if (layer == Layer::about) {
    dialogMs += ms;
    return;
  }
  if (layer != Layer::sequence)
    return;
  auto d = dialogs.front();
  dialogMs += ms;
  switch (d.type) {
  case Dialog::intro:
    if (dialogMs >= waitMs(40))
      dismissDialog();
    break;
  case Dialog::picture:
    if (dialogMs >= waitMs(15))
      dismissDialog();
    break;
  case Dialog::spiderBite:
    frameIndex = std::min(dialogMs, waitMs(8)) / animationMs(8);
    if (dialogMs >= waitMs(8))
      dismissDialog();
    break;
  case Dialog::lion:
    frameIndex = std::min(dialogMs, animationMs(300) - 1) / animationMs(30);
    if (dialogMs >= animationMs(300))
      dismissDialog();
    break;
  case Dialog::yellow: {
    if (d.art == &image("scene.eat") && !frameIndex && dialogMs >= delayMs(45)) {
      frameIndex = 1;
    }
    if (dialogMs >= delayMs(d.art == &image("scene.eat") ? 90 : 300) + waitMs(3))
      dismissDialog();
    break;
  }
  case Dialog::payoff: {
    int t = dialogMs - delayMs(150);
    if (t < 0)
      break;
    if (tailAt < 0 && t >= waitMs(10))
      tailAt = waitMs(10);
    int elapsed = tailAt >= 0 ? tailAt : t;
    if (elapsed >= animationMs(30))
      frameIndex = 1 + (elapsed - animationMs(30)) / animationMs(8);
    if (tailAt >= 0 && t >= tailAt + delayMs(300))
      dismissDialog();
    break;
  }
  }
}

void Game::notices() {
  auto d = dialogs.front();
  auto centered = [&](int w, int h) {
    return Rect{(W - w) / 2, (H + menuH - h) / 2, w, h};
  };
  if (d.type == Dialog::intro) {
    int z = std::min({u, W / 512, (H - menuH) / 372});
    overlay = centered(512 * z, 372 * z);
    pic("title.upper", sub(overlay, 0, 0, 512, 172, z), z);
    pic("title.lower", sub(overlay, 0, 172, 512, 200, z), z);
  } else if (d.type == Dialog::payoff && dialogMs < delayMs(150)) {
    overlay = {0, 0, W, H};
  } else if (d.type != Dialog::picture || d.art == &image("scene.spider")) {
    auto &im = *d.art;
    auto b = overlay = centered(im.width * u, im.height * u);
    box(inset(b, -2 * u), silver);
    pic(*d.art, b, u);
    auto draw = [&](std::string_view key, int index, Point originAt = {}) {
      auto &frame = image(key, index);
      pic(frame, sub(b, originAt.x + frame.dx, originAt.y + frame.dy, frame.width, frame.height, u), u);
    };
    if (d.art == &image("scene.spider") && (frameIndex || d.type == Dialog::picture))
      draw("overlay.spider", (frameIndex + 3) % 4);
    if (d.type == Dialog::lion && frameIndex) {
      draw("overlay.antlion", 0);
      if (frameIndex > 1)
        draw("overlay.antlion", 1 + frameIndex % 2);
    }
    if (d.art == &image("scene.eat") && frameIndex)
      draw("overlay.eat", 0);
    if (d.art == &image("scene.birth"))
      text(sub(b, 0, -1, im.width, 16, u), dialogText.at(1010).at(size_t(d.list)), 15);
    if (d.type == Dialog::payoff && frameIndex)
      for (Point p : {Point{72,74}, {87,66}, {175,64}, {191,66}, {159,122}, {179,124}})
        draw("overlay.eyes", (frameIndex - 1) % 3, p);
  }
  if (d.type == Dialog::picture) {
    const auto &lines = dialogText.at(d.list);
    int line = ui.fonts.measure("Ag", px(16), false).y;
    int w = 50 * u, h = int(lines.size()) * line + 8 * u;
    int ih = 0;
    if (d.art && d.art != &image("scene.spider")) {
      ih = d.art->height * u;
      w = std::max(w, d.art->width * u);
      h += ih + 2 * u;
    }
    for (auto &s : lines)
      w = std::max(w, width(s, 16));
    auto b = overlay = centered(std::min(W, w + 8 * u), h);
    box(b, white, true);
    if (ih)
      pic(*d.art, {b.x, b.y + dpi, b.w, ih}, u);
    int y = b.y + ih + 2 * u;
    for (auto &s : lines) {
      text({b.x + 4 * u, y, b.w - 8 * u, line}, s, 16);
      y += line;
    }
  }
  control(overlay, d.list >= 11000 ? "lesson" : "event", tr("dismiss"),
          [this] { dialogInput({Action::activate}); });
}

void Game::credits() {
  const auto &lines = dialogText.at(1700);
  auto b = popup(320, 200, {(W - 320 * u) / 2, (H - 200 * u) / 2});
  pic("about.base", b, u);
  auto area = sub(b, 33, 61, 254, 110, u);
  int line = ui.fonts.measure("Ag", px(15), false).y;
  int pixels = (int(lines.size()) * line + u - 1) / u;
  int elapsed = dialogMs / tick % (90 + 54 + pixels);
  if (elapsed < 90)
    pic("about.credits", area, u);
  else {
    check(SDL_SetRenderClipRect(r, &area));
    int y = area.y - std::max(0, elapsed - 90 - 54) * u;
    for (auto &row : lines) {
      if (y + line > area.y && y < area.y + area.h)
        text({area.x, y, area.w, line}, row, 15);
      y += line;
    }
    check(SDL_SetRenderClipRect(r, nullptr));
  }
  control(b, "dismiss", tr("dismiss"), [this] { close(); });
}

void Game::result() {
  auto b = popup(320, 200, {(W - 320 * u) / 2, (H - 200 * u) / 2});
  pic("scene.score", b, u);
  auto stats = game.statistics();
  text(sub(b, 49, 92, 221, 12, u), assets.lineAt(1001, int(state.type)), 18);
  text(sub(b, 49, 104, 221, 14, u), to_string(stats.score), 20);
  text(sub(b, 50, 154, 218, 16, u), assets.lineAt(1900, stats.rating_index), 21);
  // WINGANT 4.5, a literal in the Windows template.
  text(sub(b, 0, 188, 320, 12, u), dialogText.at(1010).at(14), 14);
  control(b, "continue", tr("dismiss"), [this] { finishResult(); });
}

void Game::finishResult() {
  auto decision = state.decision->id;
  close();
  apply(Acknowledge{decision});
  started = dirty = chooserLoad = false;
}

void Game::title() {
  if (!started) {
    fillBox({0, 0, W, H}, 0xababab);
    systemMenu();
  }
  ui.modal();
  auto &im = image("chooser");
  auto b = popup(im.width, im.height,
                 {(W - im.width * u) / 2, (H + menuH - im.height * u) / 2});
  pic("chooser", b, u);
  auto choice = [&](String id, GameType type) {
    auto key = type == GameType::experimental ? "chooser.experiment" : "chooser." + id;
    hotPicture(b, key, id, tr(id), [this, type] { start(type); });
  };
  choice("quick", GameType::quick);
  choice("full", GameType::full);
  choice("experimental", GameType::experimental);
  auto cancel = piece(b, "chooser.cancel");
  push(inset(cancel, -2 * u), "cancel", tr("cancel"), [this] {
    if (started)
      close();
    else
      quit = true;
  });
  choice("tutorial", GameType::tutorial);
  hotPicture(b, "chooser.load", "load", tr("load"), [this] {
    chooserLoad = true;
    afterFile = 0;
    files(false);
  });
}

void Game::messageBox(String caption, String body, std::function<void()> done) {
  captureQuestion = false;
  alertTitle = std::move(caption);
  alertBody = std::move(body);
  alertDone = std::move(done);
  show(Layer::alert);
}

void Game::sheet() {
  ui.modal();
  switch (layer) {
  case Layer::scenario: return title();
  case Layer::orders: return menu();
  case Layer::toolsMenu:
  case Layer::options:
  case Layer::switchMode: return palette();
  case Layer::assign: return assignButton();
  case Layer::load:
  case Layer::save: return fileDialog();
  case Layer::confirm:
  case Layer::finished: return filePrompt();
  case Layer::sequence:
    if (!eventPose)
      notices();
    return;
  case Layer::finish: return result();
  case Layer::about: return credits();
  case Layer::population:
  case Layer::status: {
    auto id = layer == Layer::status ? "panel.status" : "panel.population";
    auto &im = image(id);
    Point at{ribbon.x + ribbon.w - im.width * u, bar};
    if (layer == Layer::status)
      at = {middle(tiles[4]).x - im.width * u / 2, middle(tiles[4]).y - im.height * u / 2};
    auto b = popup(im.width, im.height, at);
    pic(id, b, u);
    statistics(b);
    control(b, "dismiss", tr("dismiss"), [this] { close(); });
    return;
  }
  case Layer::help: {
    int w = std::min(W - px(20), px(760)), h = H - px(72);
    auto b = overlay = Rect{(W - w) / 2, (H - h) / 2, w, h};
    box(b, white, true);
    text({b.x, b.y, w, cap}, topics.at(size_t(topic)).title, 14);
    return help();
  }
  case Layer::alert: {
    int w = std::min(W - px(20), px(550));
    std::vector<String> rows;
    std::istringstream input(alertBody);
    for (String line; std::getline(input, line);) {
      auto parts = wrap(line, w - px(32), 14);
      rows.insert(rows.end(), parts.begin(), parts.end());
    }
    int h = cap * (3 + int(rows.size()));
    auto b = overlay = Rect{(W - w) / 2, (H - h) / 2, w, h};
    box(b, silver, true);
    text({b.x + px(10), b.y, w - px(20), cap}, alertTitle, 14, pen, -1, true);
    int y = b.y + cap;
    for (auto &line : rows) {
      text({b.x + px(10), y, w - px(20), cap}, line, 14);
      y += cap;
    }
    auto answer = [this] {
      auto fn = std::move(alertDone);
      close();
      if (fn)
        fn();
    };
    if (captureQuestion) {
      // MAINWNDPROC tests the nonzero MessageBox result. Both IDYES and
      // IDNO therefore release the capture and close the indexed window.
      push({middle(b).x - px(98), y + cap / 2, px(92), cap}, "yes", tr("yes"), answer, true);
      push({middle(b).x + px(6), y + cap / 2, px(92), cap}, "no", tr("no"), answer);
    } else
      push({middle(b).x - px(46), y + cap / 2, px(92), cap}, "ok", tr("ok"), answer, true);
    return;
  }
  case Layer::none: return;
  }
}

bool Game::dialogInput(const Input &in) {
  using A = Action;
  auto a = in.action;
  bool chooser = layer == Layer::scenario || (!started && layer == Layer::none);
  if (a == A::shortcut && in.key == "Ctrl+F") {
    int window = -1, child = -1;
    if (propertyView.notice) {
      window = 30;
      propertyView.notice = 0;
      sound.pictureDone();
    } else if (chooser)
      window = 2;
    else if (layer == Layer::sequence) {
      auto type = dialogs.front().type;
      window = type == Dialog::intro ? 3 : type == Dialog::picture ? 30 : 26;
    } else if (layer == Layer::finish)
      window = 4;
    else if (layer == Layer::status)
      window = 24;
    else if (layer == Layer::population)
      window = 23;
    else if (layer == Layer::about)
      window = 31;
    else if (layer == Layer::assign)
      window = 36;
    else if (layer == Layer::orders)
      window = actions.empty() ? 29 : spider() ? 32 : founder() ? 8 : 7;
    else if (layer == Layer::toolsMenu || layer == Layer::options) {
      constexpr int menusByTool[]{9, 12, 15, 16, 17, 13, 14};
      window = flyout > 0 && flyout < 7 ? menusByTool[flyout] : 9;
    } else if (layer == Layer::switchMode)
      window = state.type == GameType::quick ? 10 : 11;
    else if (mini)
      window = 20;
    else if (place || pressed || moving >= 0 || !ui.down.empty()) {
      constexpr int windowIds[]{0, 1, 18, 19, 21, 5};
      child = place ? 1 : frontChild();
      if (child >= 0)
        window = child == 1 && yard ? 25 : windowIds[child];
    }
    if (window >= 0) {
      releaseCapture();
      std::ostringstream label;
      label << tr("capturedWindow") << " 0x" << std::hex << (window << 8)
            << " " << tr("captureDebug");
      messageBox("SimAnt Capture", label.str(), [this, window, child] {
        if (window == 4)
          finishResult();
        else if (!dialogs.empty())
          dismissDialog();
        else if (!started)
          quit = true;
        else if (child >= 0)
          children[child].open = false;
      });
      captureQuestion = true;
      return true;
    }
  }
  if (a == A::shortcut && layer == Layer::none && started && !state.decision) {
    if (in.key == "Ctrl+V") {
      messageBox("SimAnt For Windows", "Ver 1.34 Sep 16 1992 13:01:13");
      return true;
    }
    if (in.key == "Ctrl+F") {
      messageBox("SimAnt Capture", tr("noCapture"));
      return true;
    }
  }
  if (layer == Layer::sequence) {
    if (eventPose)
      return true;
    auto d = dialogs.front();
    if (a == A::press) {
      dialogPressed = true;
      return true;
    }
    if (a == A::release && !std::exchange(dialogPressed, false))
      return true;
    bool mouse = a == A::release || a == A::context;
    if (mouse && d.type == Dialog::picture && !contains(overlay, in.at)) {
      effect(1);
      return true;
    }
    if (d.type == Dialog::lion && dialogMs < 0)
      return true;
    if (mouse || a == A::activate || a == A::cancel) {
      if (d.type == Dialog::payoff && tailAt < 0) {
        if (dialogMs < delayMs(150))
          dialogMs = delayMs(150);
        else
          tailAt = dialogMs - delayMs(150);
      } else if (d.art == &image("scene.eat") && !frameIndex) {
        dialogMs = delayMs(45);
        tickDialog(0);
      } else
        dismissDialog();
    }
    return true;
  }
  if (chooser && a == A::activate && (!ui.keyboard || ui.focus.empty())) {
    start(GameType::full);
    return true;
  }
  if (layer == Layer::alert && (a == A::cancel || a == A::activate) &&
      (!ui.keyboard || ui.focus.empty() || a == A::cancel)) {
    activate(captureQuestion ? "yes" : "ok");
    return true;
  }
  if (layer == Layer::about && (a == A::activate || a == A::cancel ||
                                 a == A::release || a == A::context)) {
    // AboutDialog consumes the first two holds and early scroll ticks.
    if (dialogMs < 90 * tick)
      dialogMs = 90 * tick;
    else if (dialogMs < 144 * tick)
      dialogMs = 144 * tick;
    else if (dialogMs < 146 * tick)
      dialogMs += tick;
    else
      close();
    return true;
  }
  if (layer == Layer::finish && a == A::activate) {
    activate("continue");
    return true;
  }
  bool file = layer == Layer::save || layer == Layer::load;
  if (file && (a == A::left || a == A::right)) {
    fileKey(a == A::left ? "Left" : "Right");
    return true;
  }
  if ((file || layer == Layer::finished) && a == A::cancel) {
    cancelFile();
    return true;
  }
  if (chooser || file || layer == Layer::confirm || layer == Layer::finished ||
      layer == Layer::alert || layer == Layer::finish) {
    if (a == A::context || (a == A::press && !contains(overlay, in.at))) {
      effect(1);
      return true;
    }
  }
  return false;
}
} // namespace frontend
