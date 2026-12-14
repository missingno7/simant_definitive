#include "game.hpp"

namespace frontend {
void Game::activate(String id) {
  auto w = ui.find(id);
  if (!w || !w->interactive)
    return;
  buttonSound(*w);
  if (w->disabled) {
    notify(w->tip);
    return;
  }
  flash = id;
  flashTime = 50;
  if (ui.keyboard && w->owner >= 0 && frontChild() != w->owner)
    raise(w->owner);
  auto fn = buttons.at(id);
  fn();
}
void Game::point(Input in) {
  auto p = pointer = in.at;
  int dummy{};
  using A = Action;

  if (systemChild >= 0) {
    auto selected = ui.input(in, dummy);
    if (!selected.empty())
      activate(selected);
    else if (in.action == A::press && !ui.hit(p))
      systemChild = -1;
    return;
  }
  if (in.action == A::press)
    menuFocus = false;
  if (layer == Layer::assign && assigning) {
    auto w = ui.hit(p);
    ui.hot = w ? w->id : "";
    if (in.action == A::release) {
      if (w)
        activate(w->id);
      else
        close();
    }
    return;
  }
  if (started && (holdMenu(in) || mapInput(in)))
    return;
  int front = over(p);
  edgePan = in.action == A::hover && front == 0 && world.visible(p) &&
            !pressed && layer == Layer::none;
  if (in.action == A::press) {
    downAt = now;
    origin = last = p;
  }
  if (moveChild(in))
    return;
  if (drop >= 0) {
    auto w = ui.hit(p);
    if (in.action == A::release && ui.down.starts_with("menu") && w && w->id.starts_with("item")) {
      ui.down.clear();
      activate(w->id);
      return;
    }
    if (in.action == A::hover && w) {
      if (w->id.starts_with("menu"))
        drop = w->id.back() - '0';
      highlight = -1;
    }
    if (in.action == A::press && !w) {
      close();
      return;
    }
  }
  if (in.action == A::press && ctrl && layer == Layer::none && drop < 0) {
    if (auto w = ui.hit(p); w && w->id.starts_with("user")) {
      user(w->id.back() - '0');
      assigning = true;
      return;
    }
  }
  if (in.action == A::press && layer == Layer::none && started && drop < 0) {
    if (auto w = ui.hit(p); w && w->id.starts_with("menu")) {
      activate(w->id);
      ui.down = "menu";
      return;
    }
    if (auto w = ui.hit(p); w && contains(ribbon, p) && !ctrl) {
      flash = w->id;
      flashTime = 50;
    }
  }
  if (pressChild(in, front))
    return;
  if (in.action == A::context) {
    if (layer != Layer::none) {
      if (!state.decision)
        close();
      return;
    }
    if (auto w = ui.hit(p); w && front != 0 && front != 1) {
      ui.hot = w->id;
      ui.hoverMs = 600;
      return;
    }
    if (!yard)
      if (auto at = pick(p))
        open(*at);
    return;
  }

  bool worldInput =
      started && drop < 0 && layer == Layer::none && (front == 0 || front == 1);
  auto capture = ui.down;
  if (in.action == A::release) {
    if (auto w = ui.hit(p); w && w->id == capture && w->disabled)
      buttonSound(*w);
  }
  auto clicked = ui.input(in, dummy);

  if (worldInput && capture.empty() &&
      (in.action == A::press || in.action == A::hover)) {
    auto w = ui.hit(p);
    if (!w || (!w->id.starts_with("close") && !w->id.starts_with("max") &&
               !w->id.starts_with("system") && w->id != "closeMini" &&
               w->id != "event" && w->id != "lesson")) {
      ui.hot.clear();
      ui.down.clear();
    }
  }
  if (in.action == A::scroll) {
    if (layer == Layer::load || layer == Layer::save) {
      fileIndex = std::clamp(fileIndex - in.delta, 0,
                             std::max(0, int(filenames.size()) - 7));
      return;
    }
    if (layer == Layer::help) {
      page = std::clamp(page - in.delta * 3, 0, helpLimit);
      return;
    }
    if (!worldInput)
      return;
    if (front == 1 && !yard && contains(map, p)) {
      mapTime = 0;
      mapGoal = std::clamp(mapGoal + in.delta, 1., 5.);
      mapAX = p.x - map.x;
      mapAY = p.y - map.y;
    } else if (front == 0 && world.visible(p)) {
      tracking = false;
      world.following = false;
      world.magnify(in.delta, p);
      teach(LessonGoal::scroll_or_wait);
    }
    return;
  }
  if (in.action == A::press) {
    capture = ui.down;
    origin = last = p;
    held = false;
    first.reset();
    pressed = false;
  }
  if (layer == Layer::none && (capture == "behavior" || capture == "caste" ||
                               capture.starts_with("warning"))) {
    if (capture.starts_with("warning")) {
      int i = capture.back() - '0';
      if (in.action == A::press && contains(health[i], p))
        apply(SetWarning{HealthSubject(i), ((p.x - health[i].x) / u) * 100 / (health[i].w / u)});
    } else
      change(capture == "caste", p);
    return;
  }
  if (in.action == A::release && in.delta == 2 && clicked.starts_with("file") &&
      clicked != "filename") {
    activate(clicked);
    commitFile();
    return;
  }
  if (!clicked.empty()) {
    activate(clicked);
    return;
  }
  if (in.action == A::press && !capture.empty())
    return;
  if (drop >= 0 || !started)
    return;
  if (layer != Layer::none) {
    if (in.action == A::press && !state.decision && layer != Layer::help &&
        !contains(overlay, p))
      close();
    return;
  }
  if (!viewInput(in) && yard && front == 1)
    yardInput(in);
}
// DoKeyDown keeps the last four letters, including case, until Enter.
void Game::specialLetter(char c) {
  constexpr const char *codes[] = {
      "oops","rand","erad","FUND","joke","hole","HOLE","qeen","QEEN",
      "eggs","EGGS","heal","HEAL","zhea","ZHEA","just","will","mick",
      "jeff","joel","fred","jenn","susi"};
  letters += shift ? c : char(c + 'a' - 'A');
  if (letters.size() > 4)
    letters.erase(0, 1);
  auto found = std::ranges::find(codes, letters);
  if (found != std::end(codes))
    apply(Special{SpecialAction(found - codes)});
}
void Game::shortcut(String key) {
  if (place || propertyView.notice)
    return;
  if (layer == Layer::save || layer == Layer::load) {
    fileKey(key);
    return;
  }
  if (!started || state.decision)
    return;
  if (layer == Layer::orders) {
    for (auto &o : actions)
      if (o.key == key) {
        auto choice = o;
        close();
        orderKey(choice);
        return;
      }
    close();
  }
  if (layer != Layer::none)
    return;
  if (key == "Alt") {
    menuFocus = drop < 0 && !menuFocus;
    heading = 0;
    drop = -1;
    highlight = -1;
    return;
  }
  if (menuFocus && accelerators.contains("Alt+" + key))
    key = "Alt+" + key;
  if (key == "?" || key == "F1") {
    if (highlight >= 0) {
      armHelp(true);
      command(highlight);
      return;
    }
    command(0x18);
    return;
  }
  if (accelerators.contains(key)) {
    int id = accelerators.at(key);
    if (id < 0) {
      menuFocus = false;
      drop = -id - 1;
      highlight = -1;
    } else
      command(id);
    return;
  }
  if (drop >= 0)
    return;
  if (key.starts_with("Ctrl+") && childKey(key))
    return;
  if (key == "Tab+J") {
    if (spider())
      apply(ToggleSpider{SpiderAbility::laser});
    return;
  }
  if (key == "letter:X")
    key = "X";
  if (key.starts_with("letter:")) {
    specialLetter(key.back());
    return;
  }
  if (key == "Space" || key == "Insert") {
    point({Action::press, pointer});
    point({Action::release, pointer});
    return;
  }
  if (key == "Home" || key == "Backspace" || key == "Shift+Backspace") {
    if (key == "Home") {
      effect(15);
      raise(0);
    }
    if (key == "Backspace") {
      if (game.can(Stop{}) == Admission::allowed)
        apply(Stop{});
      else if (actor) {
        yard = false;
        focusPlayer();
      }
    } else
      centreAnt();
    return;
  }
  if (key == "0" || key == "3" || key == "4") {
    if (human())
      return;
    if (key == "0")
      apply(SetAlarm{!state.player.depositing_alarm});
    else
      apply(Release{key == "3" ? ReleaseCount::half : ReleaseCount::all});
    return;
  }
  if (key == "Ctrl+2" && !human() && !founder() && !spider()) {
    apply(Recruit{RecruitCount::all});
    return;
  }
  if (key == "Ctrl+2")
    key = "2";
  if (key == "C" && actor) {
    focusPlayer();
    raise(0);
    open(actor->cell);
    return;
  }
  if (key == "P") {
    command(0x41);
    return;
  }
  if (key == "Q") {
    apply(QueenDropOrLift{});
    return;
  }
  if (key == "F") {
    apply(FoundNest{});
    return;
  }
  if (key == "+" || key == "-") {
    tracking = false;
    world.magnify(key == "+" ? 1 : -1, middle(world.area));
    return;
  }
  if (key.starts_with("pan")) {
    editScroll(key == "panUp" || key == "panDown", key == "panLeft" || key == "panUp" ? -1 : 1);
    return;
  }
  if (human())
    return;
  if (key == "1" && spider() && state.player.selection == Selection::prey) {
    apply(SelectTarget{Selection::none});
    return;
  }
  if (key == "X") {
    apply(SelectTarget{state.player.selection == Selection::body
                           ? Selection::none
                           : Selection::body});
    return;
  }
  if (key == "S") {
    apply(Stop{});
    return;
  }
  if (actor)
    for (auto &o : orders(actor->cell))
      if (o.key == key && key != "D" && key != "E") {
        orderKey(o);
        return;
      }
  auto at = cursor ? cursor : pick(pointer);
  if (!at && actor)
    at = actor->cell;
  if (!at)
    return;
  for (auto &o : orders(*at))
    if (o.key == key) {
      apply(o.command);
      return;
    }
  if (key == "G")
    apply(Dig{*at});
  else if (key == "D")
    apply(Drop{*at});
  else if (key == "E")
    apply(PickUp{*at});
}
void Game::releaseCapture() {
  ui.down.clear();
  dialogPressed = pressed = edgePan = mini = miniDrag = miniPress = mapDrag = drag = false;
  stroke.clear();
  first.reset();
  mapFocus.reset();
  definition.clear();
  if (moving >= 0 && moving < 20)
    rememberChild(moving % 10);
  moving = -1;
  yardFocusLost();
  if (layer == Layer::about || layer == Layer::population || layer == Layer::orders ||
      layer == Layer::toolsMenu || layer == Layer::options || layer == Layer::switchMode ||
      layer == Layer::assign || drop >= 0 || systemChild >= 0)
    close();
}

void Game::focus(bool active) {
  sound.focus(active);
  activeWindow = active;
  if (!active)
    releaseCapture();
}

void Game::input(Input in) {
  using A = Action;
  auto action = in.action;
  if (layer != Layer::sequence && (action == A::press || action == A::activate ||
      action == A::cancel || action == A::shortcut))
    sound.interrupt();
  if (dialogInput(in) || yardCapture(in) || panelInput(in))
    return;
  if (action == A::activate)
    letters.clear();
  if (adjusting >= 0) {
    int i = adjusting % 10;
    auto &b = children[i].rect;
    if (action == A::cancel || action == A::activate || action == A::press) {
      if (action == A::cancel)
        b = beginRect;
      else
        rememberChild(i);
      adjusting = -1;
    } else {
      int dx = (int(action == A::right) - int(action == A::left)) * 8 * dpi;
      int dy = (int(action == A::down) - int(action == A::up)) * 8 * dpi;
      if (adjusting < 10) {
        b.x = std::clamp(b.x + dx, 0, W - b.w);
        b.y = std::clamp(b.y + dy, bar, H - b.h);
      } else {
        if (i >= 2 && i <= 4) {
          int step = (dx + dy) / (8 * dpi);
          dx = step * panel(i).width;
          dy = step * panel(i).height;
        }
        sizeChild(i, b, b.w + dx, b.h + dy);
      }
    }
    return;
  }
  if (systemChild >= 0) {
    if (action == A::cancel || action == A::shortcut)
      systemChild = -1;
    else if (action == A::press || action == A::release || action == A::hover)
      point(in);
    else {
      int value{};
      if (action == A::up || action == A::down)
        in.action = action == A::up ? A::previous : A::next;
      auto selected = ui.input(in, value);
      if (!selected.empty())
        activate(selected);
    }
    return;
  }
  if (action == A::shortcut) {
    shortcut(in.key);
    return;
  }

  if (fileSelection(action))
    return;
  if (menuKey(action))
    return;
  if (action == A::activate &&
      (!ui.keyboard || ui.focus.empty() || ui.focus == "filename")) {
    if (layer == Layer::save || layer == Layer::load) {
      commitFile();
      return;
    }
    if (layer != Layer::none) {
      for (auto &w : ui.widgets())
        if (w.interactive && !w.disabled) {
          activate(w.id);
          return;
        }
    }
  }
  if (layer == Layer::help && (action == A::down || action == A::up)) {
    page = std::clamp(page + (action == A::down ? 1 : -1), 0, helpLimit);
    return;
  }
  if (action == A::cancel) {
    if (mini) {
      mini = miniDrag = miniPress = false;
      mapFocus.reset();
      return;
    }
    toolPress = false;
    if (drop >= 0) {
      close();
      return;
    }
    if (!started && layer == Layer::none) {
      quit = true;
      return;
    }
    if (state.decision)
      return;
    if (layer != Layer::none)
      close();
    else if (state.player.selection != Selection::none)
      apply(SelectTarget{Selection::none});
    else if (place) {
      place = false;
      advice.clear();
    } else if (yard)
      view(Plane::surface);
    else if (!ui.focus.empty() || cursor) {
      ui.keyboard = false;
      ui.focus.clear();
      cursor.reset();
    }
    return;
  }
  if (action == A::press || action == A::release || action == A::hover ||
      action == A::scroll || action == A::context) {
    point(in);
    return;
  }
  int dx = int(action == A::right) - int(action == A::left),
      dy = int(action == A::down) - int(action == A::up);
  if ((dx || dy) && started && !ui.keyboard && layer == Layer::none) {
    Point p = pointer.x < 0 ? middle(world.area) : pointer;
    p.x = std::clamp(p.x + dx * 8 * u, 0, W - 1);
    p.y = std::clamp(p.y + dy * 8 * u, 0, H - 1);
    if (auto window = SDL_GetRenderWindow(r))
      SDL_WarpMouseInWindow(window, float(p.x), float(p.y));
    point({A::hover, p});
    return;
  }
  if ((dx || dy) && ui.keyboard &&
      (ui.focus == "behavior" || ui.focus == "caste")) {
    int i = ui.focus == "caste";
    auto &v = i ? state.settings.caste : state.settings.behavior;
    auto b = wells[i];
    change(i, {b.x + int((2LL * v.shares[2] + v.shares[0]) * b.w / 131070) +
                   dx * b.w / 20,
               b.y + int((65535 - v.shares[0]) * b.h / 65535) + dy * b.h / 20});
    return;
  }
  if (started && layer == Layer::none && !ui.keyboard && action != A::next &&
      action != A::previous) {
    if (yard) {
      yardInput(in);
      return;
    }
    if (!cursor)
      cursor = actor && actor->cell.plane == world.plane &&
                       contains(world.area, world.project(actor->cell))
                   ? actor->cell
                   : *world.pick(middle(world.area));
    cursor->x =
        std::clamp(cursor->x + dx, 0, world.plane == Plane::surface ? 127 : 63);
    cursor->y = std::clamp(cursor->y + dy, 0, 63);
    if (!contains(world.area, world.project(*cursor))) {
      tracking = false;
      world.show(*cursor);
    }
    if (action == A::activate) {
      if (human() && tool)
        go(*cursor, true);
      else
        open(*cursor);
    }
    return;
  }
  int v{};
  if (action == A::activate)
    if (auto w = ui.find(ui.focus); w && w->disabled)
      buttonSound(*w);
  auto id = ui.input(in, v);
  if (action == A::next || action == A::previous) {
    for (size_t n = 0; n < ui.widgets().size(); n++) {
      auto w = ui.find(ui.focus);
      if (!w || !w->disabled)
        break;
      ui.input(in, v);
    }
  }
  if (!id.empty())
    activate(id);
}
} // namespace frontend
