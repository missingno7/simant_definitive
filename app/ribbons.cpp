#include "game.hpp"

namespace frontend {
namespace {
constexpr const char *names[] = {"behavior", "caste",    "history", "info",
                                 "trails",   "pause",    "speed",   "music",
                                 "mystery",  "sound",    "silly",   "track",
                                 "events",   "messages", "save",    "center"};
} // namespace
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
    trailMap.clear();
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
  fillBox({0, menuH, W, 73 * u}, panelInk(12));
  pic(yard ? "ribbon.yard" : "ribbon.patch", ribbon, u);
  auto &rw = ribbons[yard];
  auto area = [&](int j) {
    auto [x, y, a, b] = rw.objects.at(size_t(j)).bounds;
    return sub(ribbon, x - rw.bounds[0], y - rw.bounds[1], a - x, b - y, u);
  };
  const int base = yard ? 11 : 16;
  auto picture = [&](int j, String identity, String id, String name,
                     std::function<void()> fn, bool on = false,
                     String disabled = "", int stateBase = 0) {
    Rect b = area(j);
    if (j < base) {
      // Clear the printed button and shadow. The scent hit boxes extend
      // into the colony borders, and Manual includes the tip of an arrow.
      if (yard && j == 10) {
        b.x = area(9).x;
        b.w = area(9).w;
      }
      if (!yard && j >= 11 && j != 13) {
        b.w = area(11).w + u;
        b.h = area(11).h;
        fillBox(b, panelInk(12));
      } else {
        fillBox({b.x, b.y, b.w + u, b.h + u}, panelInk(12));
      }
      // Include the entire MAP label and alarm in the hit target.
      const auto &up = image(identity);
      int dw = std::max(0, up.width * u - b.w), dh = std::max(0, up.height * u - b.h);
      b = {b.x - dw / 2, b.y - dh / 2, b.w + dw, b.h + dh};
    }
    control(b, id, name, fn, on, disabled, !disabled.empty());
    auto &w = ui.widgets().back();
    bool down = w.pressed || on || (flashTime && flash == id);
    auto &im = image(identity, stateBase + int(down));
    if (j < base)
      pic(im, b, u);
    else
      pic(im, {b.x, b.y, im.width * u, im.height * u}, u);
    if (w.focused)
      fillBox(b, royal, dpi);
    if (w.disabled)
      fillBox(b, panelInk(12), 0, 88);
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
          j + 2, String("button.view.") + planes[n], planes[n], tr(planes[n]),
          [this, n] {
            if (n)
              view(Plane(n));
            else
              command(0x21 + mode);
          }, n && int(world.plane) == n);
    }
    picture(
        6, "button.patch.mini", "mini", tr("mini"),
        [this] {
          mini = !mini;
        },
        mini);
    picture(
        7, "button.patch.spider", "spider", tr("spider"),
        [this] {
          if (state.spider) {
            tracking = false;
            world.show(game.individual(state.spider->id)->cell);
            raise(0);
          } else
            effect(1);
        });
    picture(8, "button.patch.help", "help", tr("help"), helpFn);
    picture(9, "button.patch.status", "status", tr("status"), [this] { command(0x17); });
    picture(
        10, human() ? String("button.tool.") + toolNames[tool] : "button.patch.tools", "tools", tr(human() ? tools[tool] : "experimental"),
        [this] { toolMenu(); }, toolPress,
        "");
    constexpr const char *scentNames[] = {"blackNest", "blackTrail", "alarm", "redNest", "redTrail"};
    int sc[] = {2, 3, 1, 4, 5};
    for (int j = 0; j < 5; j++) {
      int i = sc[j];
      picture(
          11 + j, String("button.scent.") + scentNames[j], smells[i], tr(smells[i]),
          [this, i] {
            if (world.plane != Plane::surface)
              view(Plane::surface);
            trailMap.clear();
            scent = i == scent ? 0 : i;
            editScent = -1;
          },
          scent == i || (i == 1 && state.player.depositing_alarm && editScent == 1));
    }
    String msg = messageTime ? message : advice;
    text(piece(ribbon, "ribbon.message"), msg, 14);
  } else {
    const char *views[] = {"patch", "house", "strategic", "graphic"};
    for (int j = 0; j < 4; j++)
      picture(
          j + 2, String("button.view.") + views[j], views[j], tr(views[j]),
          [this, j] {
            if (!j) {
              // wf_YardToMap explicitly selects plane 1 before the swap.
              view(Plane::surface);
              raise(1);
            } else
              command(0x21 + (j == 1 ? int(mode == 0) : j));
          }, j == 1 ? mode < 2 : j && mode == j);
    picture(
        6, "button.yard.mate", "mate", tr("mate"),
        [this] { yardAction(false); }, false, reason(game.can(MatingFlight{})));
    picture(
        7, "button.yard.place", "place", tr("place"),
        [this] { yardAction(true); }, place,
        state.black.stored_queens ? "" : dialogText.at(1010).at(state.type == GameType::full ? 7 : 16));
    picture(8, "button.yard.help", "help", tr("help"), helpFn);
    for (int j = 0; j < 2; j++)
      picture(
          9 + j, j ? "button.yard.manual" : "button.yard.auto",
          j ? "manual" : "auto", tr(j ? "manual" : "auto"),
          [this, j] {
            place = false;
            apply(SetDispersal{!j});
          },
          state.settings.automatic_dispersal == !j,
          reason(game.can(SetDispersal{!j})));
    text(piece(ribbon, "count.yard.queens"), to_string(state.black.stored_queens), 14);
    text(piece(ribbon, "count.yard.blackColonies"), to_string(state.black.colonies), 14);
    text(piece(ribbon, "count.yard.redColonies"), to_string(state.red.colonies), 14, panelInk(3));
  }
  int toggles[] = {0, 0,    0,    0,    0,    0,    0, 0x32,
                   0, 0x33, 0x36, 0x31, 0x34, 0x35, 0, 0};
  for (int n = 0; n < 8; n++) {
    int f = users[yard][n];
    picture(
        base + n, String("button.user.") + names[f], "user" + to_string(n),
        tr(names[f]), [this, n] { user(n); },
        f == 4 ? trails : f == 5 ? state.paused : checked(toggles[f]));
  }
  for (int n = 0; n < 7; n++)
    picture(
        base + 8 + n, "button.bookmark." + to_string(n + 1), "mark" + to_string(n),
        tr("bookmark") + " " + to_string(n + 1), [this, n] { bookmark(n); },
        false, "", marks[n] ? 2 : 0);
  String strip = yard ? ".yard." : ".patch.";
  control(yard ? area(36) : piece(ribbon, "ribbon.gauges"), "population", tr("population"),
          [this] { show(Layer::population); });
  // win_Recalc decrements right/bottom, win_GetObjRect and win_DrawHBar restore them.
  // Compute the 16.16 split in artwork pixels before scaling.
  auto gauge = [&](const String &identity, int value, int maximum, Ink color, int warning = -1) {
    auto b = piece(ribbon, identity);
    int fraction = int(65536LL * value / maximum);
    int extent = (b.w / u * fraction / 65536) * u;
    fillBox(b, panelInk(12));
    if (extent)
      fillBox({b.x, b.y, extent, b.h}, color);
    if (warning >= 0) {
      int x = b.w / u * warning / 100 * u;
      fillBox({b.x + x, b.y, u, b.h}, 0xffffff ^ (x < extent ? color : panelInk(12)));
    }
    return b;
  };
  int total = std::max({1, state.black.adults, state.red.adults});
  for (int j = 0; j < 3; j++) {
    auto &c = j == 2 ? state.red : state.black;
    Ink color = !j ? panelInk(1) : j == 1 ? panelInk(15) : panelInk(3);
    int v = j == 0 ? state.player.health : j == 2 && !c.adults ? 0 : c.health;
    int warning = j == 0 ? state.player.warning : j == 1 ? c.warning.value() : -1;
    String side = !j ? "player" : j == 1 ? "black" : "red";
    auto b = gauge("gauge" + strip + side, v, 100, color, warning);
    if (j < 2) {
      health[j] = b;
      control(b, "warning" + to_string(j), tr("warning"), [] {}, false,
              tr("warning") + " " + to_string(warning) + "%");
    }
    if (j) {
      text(piece(ribbon, "count" + strip + side + "Adults"), to_string(c.adults), 14, color);
      auto population = gauge("population" + strip + side, c.adults, total, color);
      control(population, "pop" + to_string(j), tr("population"),
              [this] { show(Layer::population); });
    }
  }
}
void Game::assignButton() {
  const auto &im = image("ribbon.assign");
  auto b = popup(im.width, im.height, {origin.x, bar});
  pic(im, b, u);
  for (int j = 0; j < 16; j++) {
    auto key = String("assign.") + names[j];
    auto dest = piece(b, key);
    control(dest, "choice" + to_string(j), tr("assign"), [this, j] {
      users[yard][slot] = j;
      if (!shift)
        users[!yard][slot] = j;
      close();
    });
    auto &w = ui.widgets().back();
    if (w.hovered || w.focused || (ui.hot.empty() && ui.focus.empty() && users[yard][slot] == j))
      pic(key, dest, u, 1);
  }
}
} // namespace frontend
