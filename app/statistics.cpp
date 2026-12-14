#include "game.hpp"

namespace frontend {
namespace {
// drawHistGraph transposes the two rows of buttons before indexing the
// HistGraphs and AltHistGraphs tables (data_04_history_ptrs).
constexpr int HistoryPoint::*fields[] = {
    &HistoryPoint::black_population, &HistoryPoint::black_food,
    &HistoryPoint::black_health, &HistoryPoint::surface_food,
    &HistoryPoint::black_expired, &HistoryPoint::red_population,
    &HistoryPoint::red_food, &HistoryPoint::red_health,
    &HistoryPoint::black_eaten, &HistoryPoint::black_killed};
constexpr int alternate[] = {5, 6, 7, 3, 9, 0, 1, 2, 9, 8};
constexpr int colours[] = {3, 6, 9, 5};
int field(int button) { return button % 2 * 5 + button / 2; }
} // namespace

void Game::history(Rect b) {
  constexpr const char *series[] = {
      "blackPopulation", "redPopulation", "blackFood", "redFood", "blackHealth",
      "redHealth", "surfaceFood", "eaten", "expired", "killed"};
  int k = panelScale(4);
  pic(panel(4), b, k);
  for (int j = 0; j < 10; ++j) {
    auto selected = std::ranges::find(graphs, field(j), &Graph::series);
    hotPicture(b, String("button.history.") + series[j], "series" + to_string(j),
               assets.lineAt(1050, field(j)), [this, n = field(j)] {
      // ToggleHistButton keeps newest first and reuses the lowest free colour.
      auto it = std::ranges::find(graphs, n, &Graph::series);
      if (it != graphs.end()) {
        graphs.erase(it);
        return;
      }
      if (graphs.size() == 4)
        graphs.pop_back();
      int c = 0;
      while (std::ranges::find(graphs, c, &Graph::colour) != graphs.end())
        ++c;
      graphs.push_front({n, c});
    }, selected != graphs.end(), {}, false, k);
  }
  hotPicture(b, "button.history.help", "histHelp", tr("help"),
             [this] { helpContext(0x1500); }, false, {}, false, k);
  auto g = sub(b, 4, 4, 311, 129, k); // W21.14
  control(g, "plot", tr("hist"), [] {});
  bool numbers = ui.down == "plot";
  check(SDL_SetRenderClipRect(r, &g));
  fillBox(g, panelInk(0));
  const auto stats = game.statistics();
  struct EndLabel {
    String name;
    Ink colour;
    int x, y;
  };
  std::vector<EndLabel> labels;
  int size = k == 1 ? 9 : 7;
  int line = ui.fonts.measure("Ag", size * k, false).y;
  int offset = 0;
  for (auto [n, c] : graphs) {
    auto value = fields[n];
    int high = 0;
    for (auto &point : stats.history)
      high = std::max({high, point.*value, point.*fields[alternate[n]]});
    int mul = 1, div = 1;
    int h = g.h / k - 16;
    if (high > 0) {
      while (high * mul < h)
        ++mul;
      if (mul > 1)
        --mul;
      else
        while (high / div > h)
          ++div;
    }
    auto colour = panelInk(colours[c]);
    auto ordinate = [&](int j) {
      return 8 + h - stats.retained_history[size_t(j)].*value * mul / div;
    };
    int x = 0, y = ordinate(0);
    check(SDL_SetRenderDrawColor(r, Uint8(colour >> 16), Uint8(colour >> 8),
                                 Uint8(colour), 255));
    for (int j = 1; j < 64; ++j) {
      int xx = j * (g.w / k - 64) / 64 + offset, yy = ordinate(j);
      for (int dy = 0; dy < k; ++dy)
        for (int dx = 0; dx < k; ++dx)
          check(SDL_RenderLine(r, float(g.x + x * k + dx), float(g.y + y * k + dy),
                               float(g.x + xx * k + dx), float(g.y + yy * k + dy)));
      x = xx;
      y = yy;
    }
    auto name = numbers ? to_string(stats.retained_history.back().*value)
                        : assets.lineAt(1050, n);
    labels.push_back({name, colour, g.x + x * k, g.y + y * k});
    ++offset;
  }

  // Reserve one line for each remaining series, including ties at the
  // bottom of the plot. Preserve vertical order so leaders don't cross.
  std::stable_sort(labels.begin(), labels.end(),
                   [](auto &a, auto &other) { return a.y < other.y; });
  // Four ties still need four complete boxes at minimum scale. Fit
  // the label gutter independently of the desktop font setting.
  line = std::min(line, g.h / 4 - 4 * k);
  int pitch = line + 4 * k;
  int top = g.y + 2 * k, bottom = top + g.h - pitch * int(labels.size());
  for (auto &label : labels) {
    int y = std::clamp(label.y - line / 2, top, bottom);
    Rect box{g.x + 256 * k, y, g.w - 258 * k, line};
    auto ink = label.colour;
    check(SDL_SetRenderDrawColor(r, Uint8(ink >> 16), Uint8(ink >> 8), Uint8(ink), 255));
    check(SDL_RenderLine(r, float(label.x), float(label.y), float(box.x - k),
                         float(middle(box).y)));
    text(box, label.name, size, ink, 0, false, k);
    fillBox(inset(box, -k), ink, k);
    top = y + pitch;
    bottom += pitch;
  }
  check(SDL_SetRenderClipRect(r, nullptr));
}

void Game::statistics(Rect b) {
  if (layer == Layer::status) {
    // ScoreDialog and win_DrawScoreWindow, SHARED MiscStrs and WindPromptStrs.
    auto s = game.statistics();
    int v[] = {s.mean_health,    s.food_share,     s.brood_survival,
               s.loss_share,     s.colony_share,   s.colony_survival,
               s.yard_occupancy, s.house_occupancy};
    auto at = [&](int obj, String str, int size) {
      auto a = crop(24, 1, obj);
      text(sub(b, a.x, a.y, a.w, a.h, u), str, size, panelInk(15));
    };
    for (int j = 0; j < 8; ++j)
      at(2 + j, j >= 4 && state.type != GameType::full
                    ? assets.lineAt(1800, 16) : to_string(v[j]) + "%", 14);
    at(10, human() ? assets.lineAt(1800, 17)
                   : assets.lineAt(1800, 13) + assets.lineAt(1001, int(state.type)) +
                         assets.lineAt(1800, 14), 16);
    at(11, human() ? assets.lineAt(1800, 18) : to_string(s.score), 16);
    at(12, assets.lineAt(1010, 14), u > dpi ? 12 : 8);
    return;
  }
  // DrawCastePopUp. CastePop[0] has numbers but no bar and is not
  // included in the common maximum.
  int top = 1;
  for (auto &c : {state.black, state.red})
    top = std::max({top, c.workers, c.soldiers, c.males, c.young_queens, c.queens});
  auto area = sub(b, 89, 4, 89, 135, u);
  int size = u > dpi ? 14 : 8;
  auto lineHeight = [&] { return ui.fonts.measure("0", px(size), false).y; };
  while (size > 8 && lineHeight() * 12 > area.h)
    --size;
  int digit = 0;
  for (int j = 0; j < 10; ++j)
    digit = std::max(digit, width(to_string(j), size));
  int left = 4 * digit + 2 * u, span = area.w - left;
  int h = lineHeight(), gap = area.h - 12 * h + 3 * u;
  int acc = 0, y = area.y;
  for (int j = 0; j < 6; ++j) {
    acc += gap % 5;
    if (acc > 5) {
      ++y;
      acc -= 5;
    }
    if (j == 5)
      y -= u;
    for (int side = 0; side < 2; ++side) {
      auto &c = side ? state.red : state.black;
      int values[] = {c.census_brood, c.workers, c.soldiers,
                      c.males, c.young_queens, c.queens};
      Ink ink = panelInk(side ? 3 : 15);
      text({area.x, y, left, h}, to_string(values[j]), size, ink, -1);
      int len = values[j] * span / top;
      if (j && len > 0)
        fillBox({area.x + left, y + u, len, h - 3 * u}, ink);
      y += h;
    }
    y += gap / 5;
  }
}
} // namespace frontend
