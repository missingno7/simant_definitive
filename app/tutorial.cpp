#include "game.hpp"

namespace frontend {
void Game::teach(LessonGoal goal) {
  if (state.tutorial && game.can(LessonAction{goal}) == Admission::allowed)
    apply(LessonAction{goal});
}
void Game::coach() {
  if (!lesson)
    return;
  int w = std::min(W - px(10), px(460));
  auto lines = wrap(original(11000 + 2 * (lesson - 1) + (lesson == 56 ? 2 : 0)),
                    w - px(32), 14);
  int h = px(24 + 21 * int(lines.size()));
  Rect b{(W - w) / 2, H - h - px(10), w, h};
  box(b, white);
  int y = b.y + px(12);
  for (auto &s : lines) {
    text({b.x + px(12), y, w - px(24), px(21)}, s, 14, pen, -1);
    y += px(21);
  }
  if (lessonPic && lessonPic != 17014) {
    auto &im = image(lessonPic);
    int ix = b.x - im.width * u;
    if (ix >= 0)
      pic(lessonPic, {ix, b.y, im.width * u, h}, u);
  }
  control(b, "lesson", tr("dismiss"), [this] { lesson = 0; });
}
} // namespace frontend
