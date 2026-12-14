#include "four.hpp"
#include <cctype>
namespace four {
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
  bool values[] = {tracking,   s.music,  s.effects,
                   s.pictures, s.advice, s.chatter};
  if (id >= 0x31 && id <= 0x36)
    return values[id - 0x31];
  if (id >= 0x38 && id <= 0x3e)
    return id - 0x37 == u;
  return id == 0x43 + speed;
}
bool Game::enabled(int id) const {
  if (state.decision || (id == 0x31 && !actor))
    return false;
  if (id == 0x41)
    return game.can(Pause{!state.paused}) == Admission::allowed;
  if (id >= 0x38 && id <= 0x3e)
    return id - 0x37 <= std::min(W / 636, (H - 3 * cap) / 251);
  return true;
}
void Game::command(int id) {
  drop = highlight = -1;
  if (!enabled(id))
    return;
  if (id >= 0x11 && id <= 0x16) {
    raise(id - 0x11);
    return;
  }
  if (id >= 0x21 && id <= 0x24) {
    yard = true;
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
  case 8:
    afterFile = id;
    show(Layer::confirm);
    break;
  case 5:
  case 6:
    afterFile = 0;
    files(true);
    if (id == 5 && !current.empty()) {
      filename = current;
      commitFile();
    }
    break;
  case 0x17:
    show(Layer::status);
    break;
  case 0x18:
    topic = 0;
    helpBack.clear();
    show(Layer::help);
    teach(LessonGoal::map_help);
    break;
  case 0x31:
    if (tracking)
      tracking = world.following = false;
    else
      focusPlayer();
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
        drop = drop == i ? -1 : i;
        highlight = -1;
      });
      auto &w = ui.widgets().back();
      if (w.hovered || w.focused || drop == i)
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
void Game::user(int n) {
  if (ctrl) {
    slot = n;
    only = shift;
    show(Layer::assign);
    return;
  }
  int index = users[yard][n];
  int cmds[] = {0x13, 0x14, 0x15, 0x16, 0,    0x41, 0, 0x32,
                0,    0x33, 0x36, 0x31, 0x34, 0x35, 5, 0};
  if (index == 4) {
    scent = scent == 6 ? 0 : 6;
    tracks.clear();
  } else if (index == 6) {
    speed = (speed + 1) % 4;
    notify(tr(speeds[speed]));
  } else if (index == 8)
    apply(Special{SpecialAction::mystery});
  else if (index == 15) {
    yard = false;
    raise(0);
    focusPlayer();
  } else
    command(cmds[index]);
}
void Game::bookmark(int j) {
  if (ctrl) {
    if (auto at = world.pick(middle(world.area))) {
      marks[j] = Mark{*at, scent, mode, yard};
      notify(tr("stored"));
    }
  } else if (marks[j]) {
    auto m = *marks[j];
    yard = m.yard;
    mode = m.mode;
    scent = m.scent;
    tracking = false;
    world.show(m.at);
    raise(1);
    if (!yard)
      raise(0);
  }
}
void Game::header() {
  fillBox({0, menuH, W, 73 * u}, 0xc0c0c0);
  pic(yard ? 14300 : 14301, ribbon, u);
  auto &rw = ribbons[yard];
  auto area = [&](int j) {
    auto [x, y, a, b] = rw.objects.at(size_t(j)).bounds;
    return sub(ribbon, x - rw.bounds[0], y - rw.bounds[1], a - x, b - y, u);
  };
  auto picture = [&](int j, int win, int ob, String id, String name,
                     std::function<void()> fn, bool on = false,
                     String disabled = "", int special = 0) {
    Rect b = area(j);
    if (!yard && j == 6) {
      b.x -= 8 * u;
      b.w = 41 * u;
    }
    auto &obj = rw.objects.at(size_t(j));
    control(b, id, name, fn, on, disabled, !disabled.empty());
    auto &w = ui.widgets().back();
    bool down = w.pressed || on;
    if (win >= 0) {
      int base = win == 1 || win == 25 ? 4 : 3;
      auto cut = crop(win, base, ob);
      int img = win == 1 ? 14000 : win == 25 ? 7010 : 15000;
      pic(down ? -img : img, b, u, cut);
      if (!yard && j == 10)
        pic((down ? -1 : 1) * (human() ? 5100 + tool : 5107), b, u);
    } else {
      int i = down ? 0 : 2;
      int img = special
                    ? special + (down ? 50 : 0)
                    : obj.payload[size_t(i)] + 256 * obj.payload[size_t(i + 1)];
      pic(img, b, u);
    }
    if (w.focused)
      fillBox(b, royal, dpi);
    if (w.disabled)
      fillBox(b, 0xeeeeee, 0, 145);
  };
  auto helpFn = [this] {
    helpOn(yard ? "Yard Ribbon Bar" : "Patch Ribbon Bar");
  };
  if (!yard) {
    int ids[] = {0, 2, 3, 1};
    for (int j = 0; j < 4; j++) {
      int n = ids[j];
      picture(
          j + 2, 1, 5 + n, planes[n], tr(planes[n]),
          [this, n] { command(n ? 0x25 + n : 0x21); }, false);
    }
    picture(
        6, 0, 5, "mini", tr("mini"),
        [this] {
          raise(0);
          mini = !mini;
        },
        mini);
    picture(
        7, 0, 12, "spider", tr("spider"),
        [this] {
          if (state.spider) {
            tracking = false;
            world.show(game.individual(state.spider->id)->cell);
            raise(0);
          }
        },
        false, state.spider ? "" : tr("missing"));
    picture(8, 1, 22, "help", tr("help"), helpFn);
    picture(9, 1, 20, "status", tr("status"), [this] { command(0x17); });
    picture(
        10, 1, 23, "tools", tr(human() ? tools[tool] : "experimental"),
        [this] { show(human() ? Layer::toolsMenu : Layer::switchMode); }, false,
        "");
    int sc[] = {2, 3, 1, 4, 5};
    for (int j = 0; j < 5; j++) {
      int i = sc[j];
      picture(
          11 + j, 1, 9 + j, smells[i], tr(smells[i]),
          [this, i] {
            if (world.plane != Plane::surface)
              view(Plane::surface);
            scent = i == scent ? 0 : i;
          },
          scent == i);
    }
    String msg =
        cueTime ? cue
        : state.player.selection != Selection::none
            ? assets.lineAt(1010,
                            state.player.selection == Selection::body ? 3 : 17)
        : messageTime           ? message
        : state.paused          ? assets.lineAt(1010, 2)
        : state.settings.advice ? advice
                                : "";
    Rect b = area(31);
    check(SDL_SetRenderClipRect(r, &b));
    int length = width(msg, 14);
    if (length > b.w) {
      int off = std::max(0, (now / 14) % (length + px(100)) - px(80));
      text({b.x - off, b.y, length, b.h}, msg, 14, pen, -1);
    } else
      text(b, msg, 14);
    check(SDL_SetRenderClipRect(r, nullptr));
  } else {
    const char *names[] = {"patch", "house", "strategic", "graphic"};
    for (int j = 0; j < 4; j++)
      picture(
          j + 2, 25, 7 + j, names[j], tr(names[j]),
          [this, j] { command(j ? 0x21 + j : 0x26); }, j && mode == j);
    picture(
        6, 25, 11, "mate", tr("mate"),
        [this] {
          if (apply(MatingFlight{}))
            notify(assets.lineAt(1010, 6));
        },
        false, reason(game.can(MatingFlight{})));
    picture(
        7, 25, 16, "place", tr("place"),
        [this] {
          place = !place;
          if (place)
            notify(assets.lineAt(1010, 8));
        },
        place, state.black.stored_queens ? "" : tr("noQueens"));
    picture(8, 25, 17, "help", tr("help"), helpFn);
    for (int j = 0; j < 2; j++)
      push(
          area(9 + j), j ? "manual" : "auto", tr(j ? "manual" : "auto"),
          [this, j] {
            place = false;
            apply(SetDispersal{!j});
          },
          state.settings.automatic_dispersal == !j,
          reason(game.can(SetDispersal{!j})),
          game.can(SetDispersal{!j}) != Admission::allowed);
    text(area(26), to_string(state.black.stored_queens), 14);
    text(area(29), to_string(state.black.colonies), 14);
    text(area(30), to_string(state.red.colonies), 14, scarlet);
  }
  const char *names[] = {"behavior", "caste",    "history", "info",
                         "trails",   "pause",    "speed",   "music",
                         "mystery",  "sound",    "silly",   "track",
                         "events",   "messages", "save",    "center"};
  int objs[] = {15, 17, 19, 21, 14, 0, 0, 0, 18, 0, 0, 0, 0, 0, 0, 16};
  int toggles[] = {0, 0,    0,    0,    0,    0,    0, 0x32,
                   0, 0x33, 0x36, 0x31, 0x34, 0x35, 0, 0};
  int base = yard ? 11 : 16;
  for (int n = 0; n < 8; n++) {
    int f = users[yard][n];
    picture(
        base + n, objs[f] ? 1 : -1, objs[f], "user" + to_string(n),
        tr(names[f]), [this, n] { user(n); },
        f == 5 ? state.paused : checked(toggles[f]), "", 14423 + f);
  }
  for (int n = 0; n < 7; n++)
    picture(
        base + 8 + n, -1, 0, "mark" + to_string(n),
        tr("bookmark") + " " + to_string(n + 1), [this, n] { bookmark(n); },
        false, "", (marks[n] ? 14507 : 14439) + n);
  int firstGauge = yard ? 31 : 34;
  for (int j = 0; j < 3; j++) {
    auto &c = j == 2 ? state.red : state.black;
    auto b = area(firstGauge + j);
    if (j)
      text(area((yard ? 26 : 31) + j), to_string(c.adults), 14,
           j == 1 ? pen : scarlet);
    int v = j ? c.health : state.player.health;
    fillBox({b.x, b.y, b.w * std::clamp(v, 0, 100) / 100, b.h}, j == 0 ? gold
                                                                : j == 1
                                                                    ? pen
                                                                    : scarlet);
    if (j < 2) {
      health[j] = b;
      int warning = j ? c.warning.value_or(0) : state.player.warning;
      fillBox({b.x + b.w * warning / 100, b.y, u, b.h}, royal);
      control(
          b, "warning" + to_string(j), tr("warning"), [] {}, false,
          tr("warning") + " " + to_string(warning) + "%");
    }
    if (j) {
      b = area(firstGauge + 2 + j);
      int total = std::max({1, state.black.adults, state.red.adults});
      fillBox({b.x, b.y, b.w * c.adults / total, b.h}, j == 1 ? pen : scarlet);
      control(b, "pop" + to_string(j), tr("population"),
              [this] { show(Layer::population); });
    }
  }
}
} // namespace four
