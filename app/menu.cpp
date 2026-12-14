#include "game.hpp"
#include <cctype>

namespace frontend {
static String bytes(const resources::Bytes &b) { return {b.begin(), b.end()}; }
static String plain(String s) {
  std::erase(s, '&');
  return s.substr(0, s.find('\t'));
}
void Game::label(Rect b, String s, int size, Ink color) {
  auto pos = s.find('&');
  auto titleText = plain(s);
  text(b, titleText, size, color, -1);
  if (pos != String::npos) {
    int x = width(titleText.substr(0, pos), size);
    fillBox({b.x + x, middle(b).y + px(size) / 2 + dpi,
             width(titleText.substr(pos, 1), size), dpi},
            color);
  }
}
bool Game::checked(int id) const {
  auto &s = state.settings;
  bool values[] = {autoTrack,   s.music,  s.effects,
                   s.pictures, s.advice, s.chatter};
  if (id >= 0x31 && id <= 0x36)
    return values[id - 0x31];
  if (id >= 0x38 && id <= 0x3e)
    return id - 0x37 == u;
  return id == 0x43 + speed;
}
bool Game::enabled(int id) const {
  if (state.decision)
    return false;
  if (id == 0x41)
    return game.can(Pause{!state.paused}) == Admission::allowed;
  if (id >= 0x38 && id <= 0x3e)
    return id - 0x37 <= std::min(W / 636, (H - 3 * cap) / 251);
  return true;
}
void Game::command(int id) {
  drop = highlight = -1;
  menuFocus = false;
  if (!enabled(id))
    return;
  if (helpArmed) {
    helpContext(id == 0x18 || (id >= 0x38 && id <= 0x3e) ? 0x100u : 0xfd00u + unsigned(id));
    return;
  }
  if (id == 0x16 && !children[5].open) {
    card = 128;
    back.clear();
    definition.clear();
  }
  if (id >= 0x11 && id <= 0x16) {
    raise(id - 0x11);
    return;
  }
  if (id >= 0x21 && id <= 0x24) {
    yard = true;
    mini = false;
    mode = id - 0x21;
    chosen = state.patch;
    raise(1);
    teach(mode == 1 ? LessonGoal::view_house : LessonGoal::view_yard);
    return;
  }
  if (id >= 0x26 && id <= 0x28) {
    view(Plane(id - 0x25));
    raise(1);
    raise(0);
    return;
  }
  if (id >= 0x32 && id <= 0x36) {
    Notification ns[] = {Notification::music, Notification::effects,
                         Notification::pictures, Notification::advice,
                         Notification::chatter};
    apply(SetNotification{ns[id - 0x32], !checked(id)});
    return;
  }
  if (id >= 0x38 && id <= 0x3e) {
    manualScale = id - 0x37;
    resize(W, H, float(displayScale));
    return;
  }
  if (id >= 0x43 && id <= 0x46) {
    speed = id - 0x43;
    return;
  }
  switch (id) {
  case 1:
    show(Layer::about);
    break;
  case 3:
  case 4:
  case 5:
  case 6:
  case 8:
    fileCommand(id);
    break;
  case 0x17:
    show(Layer::status);
    break;
  case 0x18:
    helpContext(0x100);
    break;
  case 0x1a:
    for (auto &c : children)
      c = {};
    layout();
    break;
  case 0x31:
    autoTrack = !autoTrack;
    tracking = world.following = autoTrack && actor && actor->cell.plane == world.plane;
    break;
  case 0x41:
    apply(Pause{!state.paused});
    break;
  }
}
void Game::systemMenu() {
  accelerators.clear();
  fillBox({0, 0, W, menuH}, 0xf9f9f9);
  if (drop >= 0)
    ui.modal();
  int x = 0, start = 0;
  for (int i = 0; i < 5; i++) {
    auto s = bytes(menus.titles.strings.at(size_t(i)));
    Rect b{x, 0, width(plain(s), 14) + px(23), menuH};
    if (i == drop)
      start = x;
    if (started) {
      control(b, "menu" + to_string(i), plain(s), [this, i] {
        menuFocus = false;
        drop = drop == i ? -1 : i;
        highlight = -1;
      });
      auto &w = ui.widgets().back();
      if (w.hovered || w.focused || drop == i || (menuFocus && heading == i))
        fillBox(b, drop == i ? 0xcde6fd : 0xe6f1fb);
    }
    label({b.x + px(11), 0, b.w - px(15), b.h}, s, 14, started ? pen : shade);
    x += b.w;
    accelerators["Alt+" + s.substr(1, 1)] = -i - 1;
    auto &items = menus.items.at(size_t(i)).strings;
    for (size_t j = 0; j < items.size(); j++) {
      String item = bytes(items[j]);
      if (auto p = item.find('\t'); p != String::npos)
        accelerators[item.substr(p + 1)] = 16 * i + int(j) + 1;
    }
  }
  if (drop < 0)
    return;
  std::vector<String> rows;
  for (auto &b : menus.items.at(size_t(drop)).strings)
    rows.push_back(bytes(b));
  if (drop == 4 && state.paused)
    rows[0] = tr("unpause") + "\tShift+0";
  if (drop == 1) {
    rows.push_back("---");
    rows.push_back(tr("arrange"));
  }
  if (drop == 3) {
    rows.push_back("---");
    for (int n = 1; n <= std::min(7, W / 636); ++n)
      rows.push_back(tr("scale") + " " + to_string(n) + "x");
  }
  int w = 0, h = px(6), row = cap;
  for (auto &s : rows) {
    w = std::max(w, width(plain(s), 14) + px(64) +
                        (s.find('\t') != String::npos
                             ? width(s.substr(s.find('\t') + 1), 14)
                             : 0));
    h += s == "---" ? px(9) : row;
  }
  Rect b{std::min(start, W - w), menuH, w, h};
  box(b, white);
  int y = menuH + px(3), k = 16 * drop;
  for (auto &s : rows) {
    ++k;
    if (s == "---") {
      fillBox({b.x + px(25), y + px(4), w - px(31), dpi}, 0xdddddd);
      y += px(9);
      continue;
    }
    Rect a{b.x + px(3), y, w - px(6), row};
    bool dis = !enabled(k);
    control(
        a, "item" + to_string(k), plain(s), [this, k] { command(k); },
        checked(k), "", dis);
    if (highlight == k || ui.widgets().back().hovered)
      fillBox(a, 0xdbeeff);
    Ink color = dis ? shade : pen;
    label({a.x + px(25), y, a.w - px(27), row}, s, 14, color);
    if (auto p = s.find('\t'); p != String::npos)
      text({a.x, y, a.w - px(11), row}, s.substr(p + 1), 14, color, 1);
    if (checked(k)) {
      for (int j = 0; j < 10; j++)
        fillBox({a.x + px(6 + j), middle(a).y + (3 - std::abs(j - 3)) * dpi,
                 dpi, 2 * dpi},
                pen);
    }
    if (auto p = s.find('&'); p != String::npos)
      accelerators[String(1, char(std::toupper(s[p + 1])))] = k;
    y += row;
  }
}
bool Game::menuKey(Action action) {
  using A = Action;
  if (menuFocus) {
    if (action == A::left || action == A::right)
      heading = (heading + (action == A::left ? 4 : 1)) % 5;
    else if (action == A::down || action == A::up || action == A::activate) {
      drop = heading;
      menuFocus = false;
      highlight = drop * 16 + (action == A::up ? int(menus.items[size_t(drop)].strings.size()) : 1);
    } else if (action == A::cancel)
      menuFocus = false;
    else
      return false;
    return true;
  }
  if (drop >= 0 &&
      (action == A::left || action == A::right || action == A::up ||
       action == A::down || action == A::activate)) {
    if (action == A::activate) {
      if (highlight >= 0)
        command(highlight);
      return true;
    }
    if (action == A::left || action == A::right) {
      drop = (drop + (action == A::left ? 4 : 1)) % 5;
      highlight = -1;
      return true;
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
    return true;
  }
  return false;
}
} // namespace frontend
