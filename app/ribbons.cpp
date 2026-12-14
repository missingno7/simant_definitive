#include "game.hpp"

namespace frontend {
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
void Game::assignButton() {
  auto b = popup(187, 166, origin);
  pic(7200, b, u);
  for (int j = 0; j < 16; j++)
    control(sub(b, 3 + 90 * (j / 8), 3 + 20 * (j % 8), 90, 20, u),
            "choice" + to_string(j), tr("assign"), [this, j] {
              users[yard][slot] = j;
              if (!only)
                users[!yard][slot] = j;
              close();
            });
}
} // namespace frontend
