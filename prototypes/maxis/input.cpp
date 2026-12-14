#include "four.hpp"
namespace four {
std::optional<Location> Game::pick(Point p) const {
  if (over(p) == 1 && !yard && contains(map, p))
    return Location{world.plane, int((p.x - map.x + mapX) / (mapScale * dot)),
                    int((p.y - map.y + mapY) / (mapScale * dot))};
  if (over(p) == 0)
    return world.pick(p);
  return {};
}
void Game::activate(String id) {
  auto w = ui.find(id);
  if (!w || !w->interactive)
    return;
  if (w->disabled) {
    notify(w->tip);
    return;
  }
  auto fn = buttons.at(id);
  fn();
}
void Game::point(Input in) {
  auto p = pointer = in.at;
  int dummy{};
  using A = Action;

  int front = over(p);
  edgePan = in.action == A::hover && front == 0 && contains(world.area, p) &&
            !pressed && layer == Layer::none;
  if (in.action == A::press) {
    if (layer == Layer::none && drop < 0 && started) {
      if (eventTime && ui.hit(p) && ui.hit(p)->id == "event") {
        eventTime = 0;
        return;
      }
      if (mini && !contains(little, p))
        mini = false;
    }
    downAt = now;
    origin = last = p;
  }
  if (moving >= 0) {
    if (moving >= 20)
      scroll(moving - 20, moving == 20 ? p.x : p.y);
    else {
      int i = moving % 10;
      auto &b = children[i].rect;
      int dx = p.x - origin.x, dy = p.y - origin.y;
      if (moving >= 10) {
        b.w = std::clamp(beginRect.w + dx, std::min(px(160), W - b.x), W - b.x);
        b.h = std::clamp(beginRect.h + dy, std::min(px(100), H - b.y), H - b.y);
      } else {
        b.x = std::clamp(beginRect.x + dx, 0, std::max(0, W - b.w));
        b.y = std::clamp(beginRect.y + dy, bar, std::max(bar, H - b.h));
      }
    }
    if (in.action == A::release)
      moving = -1;
    return;
  }
  if (drop >= 0) {
    auto w = ui.hit(p);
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
  if (started && layer == Layer::none && drop < 0 && in.action == A::press &&
      front >= 0) {
    auto b = children[front].rect;
    raise(front);
    beginRect = b;
    bool sizable = front < 2 || front == 5;
    if (sizable && p.x > b.x + b.w - px(16) && p.y > b.y + b.h - px(16)) {
      moving = 10 + front;
      return;
    }
    if (p.y < b.y + cap && p.x < b.x + b.w - (sizable ? 2 : 1) * cap) {
      if (sizable && in.delta == 2)
        activate("max" + to_string(front));
      else
        moving = front;
      return;
    }
    if (front == 0)
      for (int j = 0; j < 2; j++)
        if (contains(scrolls[j], p)) {
          moving = 20 + j;
          scroll(j, j ? p.y : p.x);
          return;
        }
  }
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
  auto clicked = ui.input(in, dummy);

  if (worldInput && capture.empty() &&
      (in.action == A::press || in.action == A::hover)) {
    auto w = ui.hit(p);
    if (!w || (!w->id.starts_with("close") && !w->id.starts_with("max") &&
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
      mapGoal = std::clamp(mapGoal + in.delta, 1., 5.);
      mapAX = p.x - map.x;
      mapAY = p.y - map.y;
    } else if (front == 0 && contains(world.area, p)) {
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
      apply(SetWarning{
          HealthSubject(i),
          std::clamp((p.x - health[i].x) * 100 / health[i].w, 1, 100)});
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
  if (yard && front == 1) {
    if (in.action == A::press && contains(garden, p)) {
      int k = garden.w / 514;
      int dy = (p.y - garden.y) / k - 67, dx = (p.x - garden.x) / k - 169 + dy;
      if (dx >= 0 && dy >= 0 && dx < 336 && dy < 160) {
        chosen = {dx / 28, dy / 10};
        if (in.delta >= 2 || place || state.decision)
          transfer();
      }
    }
    return;
  }
  auto at = pick(p);
  if (in.action == A::press && at) {
    downAt = now;
    pressed = true;
    first = at;
    drag = (in.delta & 1) != 0 && !(human() && tool && ctrl);
    cursor.reset();
    if (front == 1) {
      children[0].open = true;
      teach(LessonGoal::focus_map);
      if (!drag) {
        tracking = false;
        world.show(*at);
      } else
        go(*at, in.delta >= 2);
      pressed = !drag;
      return;
    }
    teach(LessonGoal::focus_local);
    if (!drag && human() && tool)
      stroke = {*at};
  } else if (pressed && first) {
    if (over(origin) == 1) {
      if (std::abs(p.x - origin.x) + std::abs(p.y - origin.y) > px(5))
        drag = true;
      if (mapScale > 1.01) {
        mapX += last.x - p.x;
        mapY += last.y - p.y;
        last = p;
      } else if (at && contains(map, p))
        world.show(*at);
      if (in.action == A::release)
        pressed = false;
      return;
    }
    if (!stroke.empty()) {
      if (at && contains(world.area, p) && stroke.back() != *at) {
        auto from = stroke.back();
        int dx = at->x - from.x, dy = at->y - from.y,
            n = std::max(std::abs(dx), std::abs(dy));
        for (int i = 1; i <= n; ++i)
          stroke.push_back(
              {from.plane, from.x + dx * i / n, from.y + dy * i / n});
      }
      if (in.action == A::release) {
        paintStroke();
        pressed = false;
      }
      return;
    }
    if (std::abs(p.x - origin.x) + std::abs(p.y - origin.y) > px(7))
      drag = true;
    if (drag) {
      tracking = false;
      world.pan(last.x - p.x, last.y - p.y);
      last = p;
      teach(LessonGoal::scroll_or_wait);
    }
    if (in.action == A::release) {
      pressed = false;
      if (!drag && !held) {
        go(*first,
           in.delta == 2 || (previous == *first && now - lastClick < 310));
        previous = *first;
        lastClick = now;
      }
    }
  }
}
void Game::shortcut(String key) {
  if (layer == Layer::save || layer == Layer::load) {
    if (key == "Backspace") {
      if (!filename.empty())
        filename.pop_back();
    } else if (key.size() == 1 &&
               std::isalnum(static_cast<unsigned char>(key[0])) &&
               filename.size() < 24)
      filename += key;
    fileError.clear();
    return;
  }
  if (!started || state.decision)
    return;
  if (layer == Layer::orders) {
    for (auto &o : actions)
      if (o.key == key) {
        auto cmd = o.command;
        close();
        apply(cmd);
        return;
      }
    close();
  }
  if (layer != Layer::none)
    return;
  if (key == "Alt") {
    drop = drop < 0 ? 0 : -1;
    highlight = -1;
    return;
  }
  if (key == "?" || key == "F1") {
    command(0x18);
    return;
  }
  if (accelerators.contains(key)) {
    int id = accelerators.at(key);
    if (id < 0) {
      drop = -id - 1;
      highlight = -1;
    } else
      command(id);
    return;
  }
  if (drop >= 0)
    return;
  if (key == "Home") {
    yard = false;
    raise(0);
    focusPlayer();
    return;
  }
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
    int d = 16 * world.zoom;
    tracking = false;
    world.vx += key == "panLeft" ? -d : key == "panRight" ? d : 0;
    world.vy += key == "panUp" ? -d : key == "panDown" ? d : 0;
    return;
  }
  if (human())
    return;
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
        apply(o.command);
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
void Game::input(Input in) {
  using A = Action;
  auto action = in.action;
  if (action == A::shortcut) {
    shortcut(in.key);
    return;
  }

  if ((layer == Layer::load || layer == Layer::save) && !filenames.empty() &&
      (action == A::down || action == A::up)) {
    auto found = std::ranges::find(filenames, filename);
    int index = found == filenames.end()
                    ? 0
                    : std::clamp(int(found - filenames.begin()) +
                                     (action == A::up ? -1 : 1),
                                 0, int(filenames.size()) - 1);
    filename = filenames[size_t(index)];
    fileIndex = std::clamp(fileIndex, index - 6, index);
    ui.focus.clear();
    return;
  }
  if (drop >= 0 &&
      (action == A::left || action == A::right || action == A::up ||
       action == A::down || action == A::activate)) {
    if (action == A::activate) {
      if (highlight >= 0)
        command(highlight);
      return;
    }
    if (action == A::left || action == A::right) {
      drop = (drop + (action == A::left ? 4 : 1)) % 5;
      highlight = -1;
      return;
    }
    int index = highlight < 0 ? (action == A::down ? 0 : 15) : highlight % 16;
    for (int i = 0; i < 16; i++) {
      index = (index + (action == A::down ? 1 : 15)) % 16;
      auto w = ui.find("item" + to_string(drop * 16 + index));
      if (w && !w->disabled) {
        highlight = drop * 16 + index;
        break;
      }
    }
    return;
  }
  if (action == A::activate &&
      (!ui.keyboard || ui.focus.empty() || ui.focus == "filename")) {
    if (layer == Layer::save || layer == Layer::load) {
      commitFile();
      return;
    }
    if (!started && layer == Layer::none) {
      activate("quick");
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
  if (layer == Layer::none && drop < 0 && eventTime &&
      (action == A::activate || action == A::cancel)) {
    eventTime = 0;
    return;
  }
  if (action == A::cancel) {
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
    else if (yard)
      yard = false;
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
      chosen.x = std::clamp(chosen.x + dx, 0, 11);
      chosen.y = std::clamp(chosen.y + dy, 0, 15);
      if (action == A::activate)
        transfer();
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
} // namespace four
