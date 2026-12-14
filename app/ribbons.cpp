#include "game.hpp"

namespace frontend {
void Game::centreAnt() {
  if (human()) {
    effect(1);
    return;
  }
  yard = false;
  focusPlayer();
}
void Game::user(int n) {
  if (ctrl) {
    slot = n;
    origin.x = ui.find("user" + to_string(n))->rect.x;
    show(Layer::assign);
    return;
  }
  int index = users[yard][n];
  int cmds[] = {0x13, 0x14, 0x15, 0x16, 0,    0x41, 0, 0x32,
                0,    0x33, 0x36, 0x31, 0x34, 0x35, 5, 0};
  if (index == 4) {
    trails = !trails;
    trailMap.clear();
  } else if (index == 6) {
    speed = (speed + 1) % 4;
    prompt(tr("speedNow") + " " + (ui.tr.czech ? tr(speeds[speed]) : String(speeds[speed])) + ".");
  } else if (index == 8)
    apply(Special{SpecialAction::mystery});
  else if (index == 15) {
    if (yard)
      view(Plane::surface);
    raise(0);
    centreAnt();
  } else
    command(cmds[index]);
}
void Game::bookmark(int j) {
  if (ctrl) {
    double unit = 16 * world.scale;
    marks[j] = Mark{{world.plane, int(world.left / unit), int(world.top / unit)},
                    scent, mode, yard};
    prompt(tr("stored"));
  } else if (marks[j]) {
    auto m = *marks[j];
    // DoBookMark calls SetMapModeAnt, including its second-press toggle.
    scent = !yard && m.scent == scent ? 0 : m.scent;
    yard = m.yard;
    if (yard)
      mode = m.mode;
    if (!yard) {
      tracking = false;
      world.show(m.at);
      world.left = m.at.x * 16 * world.scale;
      world.top = m.at.y * 16 * world.scale;
      world.clamp();
    } else {
      chosen = state.patch;
      children[1].open = true;
    }
    raise(0);
  } else {
    prompt(tr("emptyMark"));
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
    bool down = w.pressed || on || (flashTime && flash == id);
    if (win >= 0) {
      int base = win == 1 || win == 25 ? 4 : 3;
      auto cut = crop(win, base, ob);
      int img = win == 1 ? 14000 : win == 25 ? 7010 : 15000;
      // The Windows background already includes its own button. Clear
      // the aperture before centring the differently sized DOS crop.
      fillBox({b.x, b.y, b.w + u, b.h + u}, 0xc0c0c0);
      pic(down ? -img : img, b, u, cut);
      if (!yard && j == 10)
        pic((down ? -1 : 1) * (human() ? 5100 + tool : 5107), b, u);
    } else {
      int i = down ? 0 : 2;
      int img = special
                    ? special + (down ? 50 : 0)
                    : obj.payload[size_t(i)] + 256 * obj.payload[size_t(i + 1)];
      auto &im = image(img);
      pic(img, {b.x, b.y, im.width * u, im.height * u}, u);
    }
    if (w.focused)
      fillBox(b, royal, dpi);
    if (w.disabled)
      fillBox(b, 0xeeeeee, 0, 145);
  };
  auto helpFn = [this] {
    if (!yard)
      teach(LessonGoal::map_help);
    helpContext(yard ? 0x2308 : 0x2208);
  };
  if (!yard) {
    int ids[] = {0, 2, 3, 1};
    for (int j = 0; j < 4; j++) {
      int n = ids[j];
      picture(
          j + 2, 1, 5 + n, planes[n], tr(planes[n]),
          [this, n] {
            if (n)
              view(Plane(n));
            else
              command(0x21 + mode);
          }, n && int(world.plane) == n);
    }
    picture(
        6, 0, 5, "mini", tr("mini"),
        [this] {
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
          } else
            effect(1);
        });
    picture(8, 1, 22, "help", tr("help"), helpFn);
    picture(9, 1, 20, "status", tr("status"), [this] { command(0x17); });
    picture(
        10, 1, 23, "tools", tr(human() ? tools[tool] : "experimental"),
        [this] { toolMenu(); }, toolPress,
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
            editScent = -1;
          },
          scent == i || (i == 1 && state.player.depositing_alarm && editScent == 1));
    }
    String msg = messageTime ? message : advice;
    text(area(31), msg, 14);
  } else {
    const char *names[] = {"patch", "house", "strategic", "graphic"};
    for (int j = 0; j < 4; j++)
      picture(
          j + 2, 25, 7 + j, names[j], tr(names[j]),
          [this, j] {
            if (!j) {
              // wf_YardToMap explicitly selects plane 1 before the swap.
              view(Plane::surface);
              raise(1);
            } else
              command(0x21 + (j == 1 ? int(mode == 0) : j));
          }, j == 1 ? mode < 2 : j && mode == j);
    picture(
        6, 25, 11, "mate", tr("mate"),
        [this] { yardAction(false); }, false, reason(game.can(MatingFlight{})));
    picture(
        7, 25, 16, "place", tr("place"),
        [this] { yardAction(true); }, place,
        state.black.stored_queens ? "" : dialogText.at(1010).at(state.type == GameType::full ? 7 : 16));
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
  control(area(firstGauge + 5), "population", tr("population"),
          [this] { show(Layer::population); });
  // win_Recalc decrements right/bottom, win_GetObjRect and win_DrawHBar restore them.
  // Compute the 16.16 split in artwork pixels before scaling.
  auto gauge = [&](int obj, int value, int maximum, Ink color, int warning = -1) {
    auto b = area(obj);
    int fraction = int(65536LL * value / maximum);
    int extent = (b.w / u * fraction / 65536) * u;
    fillBox(b, 0xc0c0c0);
    if (extent)
      fillBox({b.x, b.y, extent, b.h}, color);
    if (warning >= 0) {
      int x = b.w / u * warning / 100 * u;
      fillBox({b.x + x, b.y, u, b.h}, 0xffffff ^ (x < extent ? color : 0xc0c0c0));
    }
    return b;
  };
  int total = std::max({1, state.black.adults, state.red.adults});
  for (int j = 0; j < 3; j++) {
    auto &c = j == 2 ? state.red : state.black;
    Ink color = !j ? 0xffff00 : j == 1 ? 0 : scarlet;
    int v = j == 0 ? state.player.health : j == 2 && !c.adults ? 0 : c.health;
    int warning = j == 0 ? state.player.warning : j == 1 ? c.warning.value() : -1;
    auto b = gauge(firstGauge + j, v, 100, color, warning);
    if (j < 2) {
      health[j] = b;
      control(b, "warning" + to_string(j), tr("warning"), [] {}, false,
              tr("warning") + " " + to_string(warning) + "%");
    }
    if (j) {
      text(area((yard ? 26 : 31) + j), to_string(c.adults), 14, color);
      auto population = gauge(firstGauge + 2 + j, c.adults, total, color);
      control(population, "pop" + to_string(j), tr("population"),
              [this] { show(Layer::population); });
    }
  }
}
void Game::assignButton() {
  auto b = popup(187, 166, {origin.x, bar});
  pic(7200, b, u);
  for (int j = 0; j < 16; j++) {
    auto &rw = ribbons[2];
    auto [x, y, a, end] = rw.objects.at(size_t(j + 2)).bounds;
    Rect cut{x - rw.bounds[0], y - rw.bounds[1], a - x, end - y};
    auto dest = sub(b, cut.x, cut.y, cut.w, cut.h, u);
    control(dest, "choice" + to_string(j), tr("assign"), [this, j] {
      users[yard][slot] = j;
      if (!shift)
        users[!yard][slot] = j;
      close();
    });
    auto &w = ui.widgets().back();
    if (w.hovered || w.focused || (ui.hot.empty() && ui.focus.empty() && users[yard][slot] == j))
      pic(-7200, dest, u, cut);
  }
}
} // namespace frontend
