#include "game.hpp"

namespace frontend {
void Game::triangle(Rect b, int id) {
  int imageId = id ? 4620 : 4600;
  pic(imageId, b, u);
  auto group = AllocationKind(id);
  auto &v = id ? state.settings.caste : state.settings.behavior;
  String key = id ? "caste" : "behavior";
  auto tri = wells[id] = sub(b, 48, 38, 110, 96, u);
  control(
      tri, key, tr(key), [this, id] { change(id, middle(wells[id])); }, false,
      tr("knob"));
  if (ui.widgets().back().focused)
    fillBox(tri, royal, dpi);
  int x = tri.x + int((2LL * v.shares[2] + v.shares[0]) * tri.w / 131070);
  int y = tri.y + int((65535 - v.shares[0]) * tri.h / 65535);
  pic(1400, {x - 7 * u, y - 7 * u, 14 * u, 14 * u}, u);
  for (int j = 0; j < 5; j++) {
    String slotName = j < 2 ? (j ? "manual" : "automatic") : to_string(j - 1);
    String titleText = j < 2 ? tr(slotName) : tr("set") + " " + slotName;
    Rect a = sub(b, 4, 4 + j * 16 + (j > 1 ? 2 : 0), 45, 15, u);
    push(
        a, key + slotName, titleText,
        [this, group, j] {
          if (j < 2)
            apply(SetAutomatic{group, j == 0});
          else
            apply(SetPreset{group, j - 2});
        },
        j < 2 ? v.automatic == (j == 0) : !v.automatic && v.preset == j - 2,
        j < 2 ? tr("knob") : tr("preset"));
  }
  hotPicture(b, 18 + id, 2, 3, key + "Help", tr("help"), [this, id] {
    helpOn(id ? "Caste Control Window" : "Behavior Control Window");
  });
  int total = std::accumulate(v.counts.begin(), v.counts.end(), 0);
  Ink inks[] = {id ? 0xff55ffu : 0x00aa00u, id ? 0x0000aau : 0xaa5500u,
                id ? 0xff5555u : 0x5555ffu};
  for (int j = 0; j < 3; j++) {
    size_t ix = size_t(j);
    auto boxAt = crop(18 + id, 2, 9 + j);
    auto a = sub(b, boxAt.x, boxAt.y, boxAt.w, boxAt.h, u);
    String number =
        counts[id] ? to_string(v.counts[ix])
                   : to_string((int(v.shares[ix]) * 100 + 32767) / 65535) + "%";
    text(a, number, u > dpi ? 14 : 10);
    int ht = v.counts[ix] * 71 / std::max(total, 1);
    fillBox(sub(b, 167 + 10 * j, 80 - ht, 7, ht, u), inks[j]);
    hotPicture(
        b, 18 + id, 2, 15 + j, key + "count" + to_string(j), tr("toggle"),
        [this, id] { counts[id] = !counts[id]; }, false,
        tr("toggle") + " " + to_string(v.counts[ix]));
  }
}
void Game::change(int i, Point p) {
  auto b = wells[i];
  int lower = std::clamp((p.y - b.y) * 65535 / b.h, 0, 65535);
  int right =
      std::clamp(lower / 2 + (p.x - middle(b).x) * 65535 / b.w, 0, lower);
  auto a = Uint16(65535 - lower), d = Uint16(lower - right), s = Uint16(right);
  teach(i ? LessonGoal::focus_caste : LessonGoal::focus_behavior);
  if (i)
    apply(SetCaste{a, d, s});
  else
    apply(SetBehavior{a, d, s});
}
} // namespace frontend
