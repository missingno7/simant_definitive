#include "game.hpp"

namespace frontend {
void Game::history(Rect b) {
  pic(16000, b, u);
  auto stats = game.statistics();
  auto values = [](HistoryPoint d) {
    return std::array<int, 10>{
        d.black_population, d.red_population, d.black_food,   d.red_food,
        d.black_health,     d.red_health,     d.surface_food, d.black_eaten,
        d.black_expired,    d.black_killed};
  };
  int high = 1;
  for (auto d : stats.history)
    for (size_t i = 0; i < 10; i++)
      if (series[i])
        high = std::max(high, values(d)[i]);
  Ink colors[] = {0,        scarlet,  0x008800, 0x880000, royal,
                  0xaa00aa, 0x00aa00, 0x888888, 0xaa5500, pen};
  Rect g = sub(b, 5, 4, 309, 127, u);
  for (int i = 0; i < 10; i++) {
    auto ix = size_t(i);
    hotPicture(
        b, 21, 2, i + 3, "series" + to_string(i), assets.lineAt(1050, i),
        [this, i] { series[i] = !series[i]; }, series[i]);
    if (!series[i])
      continue;
    int x = g.x, y = g.y + g.h;
    for (size_t j = 0; j < stats.history.size(); ++j) {
      int xx = g.x + int(j) * g.w / std::max(1, int(stats.history.size()) - 1);
      int yy = g.y + g.h - values(stats.history[j])[ix] * g.h / high;
      if (j)
        for (int q = x; q <= xx; q++)
          fillBox({q, y + (yy - y) * (q - x) / std::max(1, xx - x), u, u},
                  colors[i]);
      x = xx;
      y = yy;
    }
  }
  hotPicture(b, 21, 2, 13, "histHelp", tr("help"),
             [this] { helpOn("History Window"); });
}
void Game::statistics(Rect b) {
  if (layer == Layer::status) {
    auto s = game.statistics();
    int v[] = {s.mean_health,    s.food_share,     s.brood_survival,
               s.loss_share,     s.colony_share,   s.colony_survival,
               s.yard_occupancy, s.house_occupancy};
    for (int j = 0; j < 8; j++) {
      auto a = crop(24, 1, 2 + j);
      text(sub(b, a.x, a.y, a.w, a.h, u), to_string(v[j]) + "%", 14);
    }
    text(sub(b, 14, 124, 284, 18, u), tr("score") + " " + to_string(s.score),
         15);
    text(sub(b, 14, 147, 284, 18, u), assets.lineAt(1900, s.rating_index),
         15);
  }
  if (layer == Layer::population) {
    int top = 1;
    for (auto &c : {state.black, state.red})
      top = std::max(
          {top, c.workers, c.soldiers, c.males, c.young_queens, c.queens});
    int i = 0;
    for (auto &c : {state.black, state.red}) {
      int values[] = {c.census_brood, c.workers,      c.soldiers,
                      c.males,        c.young_queens, c.queens};
      for (int j = 0; j < 6; j++) {
        Ink ink = i ? scarlet : pen;
        int y = 2 + j * 24 + i * 10;
        text(sub(b, 88, y, 27, 10, u), to_string(values[j]), u > dpi ? 13 : 9,
             ink);
        if (j)
          fillBox(sub(b, 115, y + 1, 60 * values[j] / top, 8, u), ink);
      }
      ++i;
    }
  }
}
} // namespace frontend
