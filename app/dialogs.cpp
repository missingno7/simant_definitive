#include "game.hpp"

namespace frontend {
void Game::title() {
  if (!started) {
    fillBox({0, 0, W, H}, 0xababab);
    systemMenu();
  }
  ui.modal();
  auto &im = image(2500);
  auto b = popup(im.width, im.height,
                 {(W - im.width * u) / 2, (H + menuH - im.height * u) / 2});
  pic(2500, b, u);
  const char *names[] = {"quick",  "full",     "experimental",
                         "cancel", "tutorial", "load"};
  GameType types[] = {GameType::quick, GameType::full, GameType::experimental,
                      GameType::quick, GameType::tutorial};
  for (int i = 0; i < 6; i++) {
    String id = names[i];
    if (i == 3) {
      push(sub(b, 99, 231, 71, 21, u), id, tr(id), [this] {
        if (started)
          close();
        else
          quit = true;
      });
    } else
      hotPicture(b, 2, 1, i + 2, id, tr(id), [this, i, type = types[i % 5]] {
        if (i == 5)
          files(false);
        else
          start(type);
      });
  }
}
void Game::sheet() {
  ui.modal();
  if (layer == Layer::scenario) {
    title();
    return;
  }
  if (layer == Layer::orders) {
    menu();
    return;
  }
  if (layer == Layer::toolsMenu || layer == Layer::options ||
      layer == Layer::switchMode) {
    palette();
    return;
  }
  if (layer == Layer::assign) {
    assignButton();
    return;
  }
  if (layer == Layer::load || layer == Layer::save) {
    fileDialog();
    return;
  }
  int id = layer == Layer::about        ? 3000
           : layer == Layer::status     ? 13000
           : layer == Layer::population ? 14002
                                        : 0;
  if (id) {
    auto &im = image(id);
    auto b = popup(im.width, im.height,
                   {(W - im.width * u) / 2, (H - im.height * u) / 2});
    pic(id, b, u);
    if (layer == Layer::about)
      pic(3001, sub(b, 32, 58, 254, 112, u), u);
    if (layer == Layer::status || layer == Layer::population)
      statistics(b);
    control(b, "dismiss", tr("dismiss"), [this] { close(); });
    return;
  }
  if (layer == Layer::finish &&
      state.decision->kind != Decision::Kind::payoff) {
    auto lines = wrap(ending, 320 * u, 14);
    int h = 200 * u + int(lines.size()) * px(21) + cap + px(18);
    auto b = overlay = Rect{(W - 320 * u) / 2, (H - h) / 2, 320 * u, h};
    box(b, white);
    pic(16100, sub(b, 0, 0, 320, 200, u), u);
    auto stats = game.statistics();
    text(sub(b, 49, 94, 222, 25, u), to_string(stats.score), 18);
    text(sub(b, 49, 153, 222, 27, u), assets.lineAt(1900, stats.rating_index),
         16);
    int y = b.y + 200 * u;
    for (auto &l : lines) {
      text({b.x, y, b.w, px(21)}, l, 14);
      y += px(21);
    }
    push({middle(b).x - px(50), y + px(7), px(100), cap}, "continue", tr("ok"),
         [this] {
           auto id0 = state.decision->id;
           close();
           apply(Acknowledge{id0});
           started = false;
           ending.clear();
         });
    return;
  }
  int w = std::min(W - px(20), px(layer == Layer::help ? 760 : 510));
  int h = layer == Layer::help     ? H - px(72)
          : layer == Layer::finish ? std::min(H - px(40), px(452))
                                   : cap * 5;
  auto b = overlay = Rect{(W - w) / 2, (H - h) / 2, w, h};
  box(b, white, true);
  text({b.x, b.y, w, cap},
       layer == Layer::help ? topics.at(size_t(topic)).title : tr("title"), 14);
  if (layer == Layer::help) {
    help();
    return;
  }
  Rect bottom{b.x + px(16), b.y + h - cap - px(14), w - px(32), cap};
  if (layer == Layer::confirm || layer == Layer::finished) {
    bool overwrite = layer == Layer::finished;
    text({b.x, b.y + cap, w, cap * 2},
         tr(overwrite ? "overwrite" : "confirmSave"), 15);
    push(part(bottom, 0, 3, px(8)), "yes", tr("yes"), [this, overwrite] {
      if (overwrite)
        commitFile();
      else
        files(true);
    });
    push(part(bottom, 1, 3, px(8)), "no", tr("no"), [this, overwrite] {
      if (overwrite) {
        show(Layer::save);
        return;
      }
      close();
      if (afterFile == 8)
        quit = true;
      else if (afterFile == 4)
        files(false);
      else
        show(Layer::scenario);
    });
    push(part(bottom, 2, 3, px(8)), "cancel", tr("cancel"),
         [this] { close(); });
    return;
  }
  pic(16200, {b.x, b.y + cap, w, h - 3 * cap});
  push(part(bottom, 1, 3), "continue", tr("ok"), [this] {
    auto id0 = state.decision->id;
    close();
    apply(Acknowledge{id0});
  });
}
void Game::notices() {
  if (!eventTime || eventText.empty())
    return;
  int iw = eventPic ? image(eventPic).width * u : 0;
  int w = std::min(W - px(20), px(420) + iw);
  auto lines = wrap(eventText, w - iw - px(46), 14);
  int h = std::max(eventPic ? image(eventPic).height * u : 0,
                   int(lines.size()) * px(21)) +
          px(34);
  Rect b{(W - w) / 2, (H - h) / 2, w, h};
  box(b, white, true);
  if (eventPic)
    pic(eventPic, {b.x + px(12), b.y, iw, h}, u);
  int y = middle(b).y - int(lines.size()) * px(21) / 2;
  for (auto &s : lines) {
    text({b.x + iw + px(24), y, w - iw - px(40), px(21)}, s, 14, pen, -1);
    y += px(21);
  }
  control(
      b, "event", eventText, [this] { eventTime = 0; }, false, tr("dismiss"));
}
} // namespace frontend
