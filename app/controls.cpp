#include "game.hpp"

namespace frontend {
namespace {
// W18/19.13 relative to the background, in original picture pixels.
constexpr Rect triangles[] = {{48, 38, 111, 96}, {48, 37, 109, 96}};

// InitTriVars and SetTriLatPoint (SIMANT B324).
Point project(Rect tri, const Ratios &v) {
  int apex = v.shares[0], lower = 65535 - apex;
  int w = (tri.w / 2) * apex / 65535, row = tri.w - 2 * w;
  int x = !lower || row < 3 ? tri.w / 2 : w + (row - 3) * v.shares[2] / lower;
  return {x + 2, (tri.h - 2) * lower / 65535};
}
} // namespace

Ink Game::panelInk(int index) const {
  auto c = art.colour(index);
  return (Ink(c.r) << 16) | (Ink(c.g) << 8) | c.b;
}

void Game::triangle(Rect b, int id) {
  constexpr const char *plates[][3] = {{"forage", "dig", "nurse"},
                                       {"breeders", "workers", "soldiers"}};
  pic(id ? "panel.caste" : "panel.behavior", b, panelScale);
  auto group = AllocationKind(id);
  const auto &v = id ? state.settings.caste : state.settings.behavior;
  String key = id ? "caste" : "behavior";
  auto t = triangles[id];
  auto tri = wells[id] = sub(b, t.x, t.y, t.w, t.h, panelScale);
  control(tri, key, tr(key), [this, id] { change(id, middle(wells[id])); },
          false, tr("knob"));
  if (ui.widgets().back().focused)
    fillBox(tri, royal, dpi);
  auto p = project(t, v);
  const auto &im = image("allocation.knob");
  pic(im, sub(tri, p.x - im.width / 2, p.y - im.height / 2,
                im.width, im.height, panelScale), panelScale);

  for (int j = 0; j < 5; j++) {
    String slotName = j < 2 ? (j ? "manual" : "automatic") : to_string(j - 1);
    String titleText = j < 2 ? tr(slotName) : tr("set") + " " + slotName;
    String button = j < 2 ? (j ? "manual" : "auto") : "set" + slotName;
    hotPicture(
        b, "button.allocation." + button, key + slotName, titleText,
        [this, group, j] {
          if (j < 2)
            apply(SetAutomatic{group, j == 0});
          else
            apply(SetPreset{group, j - 2});
        },
        j < 2 ? v.automatic == (j == 0) : !v.automatic && v.preset == j - 2,
        j < 2 ? tr("knob") : tr("preset"));
  }
  hotPicture(b, "button.allocation.help", key + "Help", tr("help"),
             [this, id] { helpContext(id ? 0x1300 : 0x1200); });

  // DrawControlLevels uses CastePopB[0] (brood), not the adult census.
  int total = id ? state.black.census_brood
                 : std::accumulate(v.counts.begin(), v.counts.end(), 0);
  constexpr int colours[][3] = {{8, 11, 7}, {4, 6, 2}}; // DOS 1B4A, 1B46
  constexpr Rect bars[] = {{167, 8, 32, 72}, {168, 8, 32, 72}};
  auto barArea = bars[id];
  int w = barArea.w / 5;
  for (int j = 0; j < 3; j++) {
    int level = v.shares[size_t(j)];
    auto field = crop(18 + id, 2, 9 + j);
    Rect a = sub(b, field.x, field.y, field.w, field.h, panelScale);
    auto scaled = [level](int n) {
      return to_string((level * 1LL * n + 0x3fff) / 65535);
    };
    text(a, counts[id] ? scaled(total) : scaled(100) + "%", panelScale > dpi ? 14 : 9,
         panelInk(15));
    int h = level * barArea.h / 65535;
    if (h > 1) {
      auto r0 = sub(b, barArea.x + 2 * w * j,
                    barArea.y + barArea.h - 1 - h, w, h + 1, panelScale);
      fillBox(r0, panelInk(colours[id][j]));
      fillBox(r0, panelInk(15), panelScale);
    }
    hotPicture(b, "plate." + key + "." + plates[id][j], key + "count" + to_string(j),
               tr("toggle"), [this, id] { counts[id] = !counts[id]; },
               false, tr("toggle") + " " + scaled(total));
  }
}

void Game::change(int i, Point p) {
  auto b = wells[i];
  auto t = triangles[i];
  int mid = t.w / 2;
  auto left = [&](int y, int h) { return mid * (h - y) / h; };
  auto right = [&](int y, int h) { return mid + (t.w - mid) * y / h; };
  // IsPointInIsoTri tests the initial press. BoundPointToTri uses one
  // fewer row while captured, including on motion outside the window.
  if (!ui.keyboard) {
    int x0 = (origin.x - b.x) / panelScale, y0 = (origin.y - b.y) / panelScale;
    if (!contains(b, origin) || x0 < left(y0, t.h) || x0 > right(y0, t.h))
      return;
  }
  int h = t.h - 1;
  int y = std::clamp((p.y - b.y) / panelScale, 0, h);
  int x = std::clamp((p.x - b.x) / panelScale, left(y, h), right(y, h));

  // GetTriLatDist. With odd widths the first row below the apex has
  // at least three pixels, so the narrow-row branch is the apex.
  int apex = std::max(0, t.h - y - 2) * 65535 / (t.h - 2);
  int w = mid * apex / 65535, row = t.w - 2 * w, lower = 65535 - apex;
  int rgt = row <= 2 ? 0 : x - w >= row - 2 ? lower
                            : x - w <= 2 ? 0 : lower * (x - w) / (row - 2);
  teach(i ? LessonGoal::focus_caste : LessonGoal::focus_behavior);
  if (i)
    apply(SetCaste{Uint16(apex), Uint16(lower - rgt), Uint16(rgt)});
  else
    apply(SetBehavior{Uint16(apex), Uint16(lower - rgt), Uint16(rgt)});
}
} // namespace frontend
