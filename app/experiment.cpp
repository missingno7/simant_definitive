#include "game.hpp"

namespace frontend {
void Game::palette() {
  auto row = [&](int img, int win, int n, auto action) {
    auto b = popup(image(img).width, image(img).height, {origin.x, origin.y});
    pic(img, b, u);
    for (int j = 0; j < n; j++) {
      String id = win == 9    ? (j == 7 ? "returnAnt" : tools[j])
                  : win == 10 ? "experimentMode"
                              : variants().at(size_t(j));
      hotPicture(b, win, 1, j + 2, win == 13 ? "paint" + id : id, tr(id),
                 [action, j] { action(j); });
    }
  };
  if (layer == Layer::switchMode) {
    if (game.can(EnterExperiment{}) == Admission::allowed)
      row(5010, 10, 1, [this](int) {
        close();
        if (apply(EnterExperiment{})) {
          tool = variant = 0;
          tracking = false;
          show(Layer::toolsMenu);
        }
      });
    else {
      auto b = popup(image(5011).width, image(5011).height, origin);
      pic(5011, b, u);
      control(b, "dismiss", tr("dismiss"), [this] { close(); });
    }
  } else if (layer == Layer::toolsMenu) {
    row(5000, 9, 8, [this](int j) {
      close();
      if (j == 7) {
        if (apply(LeaveExperiment{}))
          focusPlayer();
        return;
      }
      subtool = tool;
      tool = j;
      if (!j)
        variant = 0;
      else
        show(Layer::options);
    });
  } else {
    int wins[] = {0, 12, 15, 16, 17, 13, 14};
    row(5000 + tool, wins[tool], tool == 5 ? 5 : 2, [this](int j) {
      variant = j;
      subtool = tool;
      close();
    });
  }
}
std::vector<String> Game::variants() const {
  static const std::vector<String> choices[] = {
      {},
      {"wall", "rocks"},
      {"dig", "fill"},
      {"black", "red"},
      {"one", "scatter"},
      {"blackHome", "blackTrail", "redHome", "redTrail", "alarm"},
      {"spray", "stream"}};
  return choices[tool];
}
void Game::paintStroke() {
  if (stroke.empty())
    return;
  landing = stroke.back();
  feedback = 450;
  switch (tool) {
  case 1:
    apply(PaintWall{stroke, ctrl ? Barrier::erase : Barrier(variant)});
    break;
  case 2:
    apply(Excavate{stroke, variant == 1});
    break;
  case 3:
    apply(PlaceAnt{stroke, Side(variant)});
    break;
  case 4:
    apply(PaintFood{stroke, bool(variant % 2), ctrl});
    break;
  case 5:
    apply(PaintScent{stroke, Scent((variant + 1) % 5), ctrl});
    break;
  case 6:
    apply(Kill{stroke, variant == 0});
    break;
  }
  stroke.clear();
}
void Game::extendStroke(Input in, std::optional<Location> at) {
  auto p = in.at;
  if (at && contains(world.area, p) && stroke.back() != *at) {
    auto from = stroke.back();
    int dx = at->x - from.x, dy = at->y - from.y,
        n = std::max(std::abs(dx), std::abs(dy));
    for (int i = 1; i <= n; ++i)
      stroke.push_back(
          {from.plane, from.x + dx * i / n, from.y + dy * i / n});
  }
  if (in.action == Action::release) {
    paintStroke();
    pressed = false;
  }
}
} // namespace frontend
