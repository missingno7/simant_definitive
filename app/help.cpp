#include "game.hpp"

namespace frontend {
void Game::helpOn(const String &nameText) {
  command(0x18);
  for (size_t i = 0; i < topics.size(); ++i)
    if (topics[i].title == nameText)
      topic = int(i);
}
void Game::help() {
  auto &t = topics.at(size_t(topic));
  auto b = overlay;
  int y = b.y + cap;
  push({b.x + px(12), y, px(105), cap}, "contents", tr("contents"),
       [this] { topic = page = 0; });
  push(
      {b.x + px(120), y, px(95), cap}, "helpBack", tr("back"),
      [this] {
        topic = helpBack.back();
        helpBack.pop_back();
        page = 0;
      },
      false, {}, helpBack.empty());
  push({b.x + b.w - px(102), y, px(90), cap}, "helpClose", tr("close"),
       [this] { close(); });
  y += cap + px(8);
  int n = 0;
  for (auto &para : t.paragraphs)
    for (auto &run : para) {
      if (run.kind != resources::HelpRun::Kind::text)
        continue;
      for (auto &lineText : wrap(run.value, b.w - px(40), 14)) {
        if (n++ < page)
          continue;
        if (y + cap > b.y + b.h)
          continue;
        Rect a{b.x + px(16), y, b.w - px(32), cap};
        text(a, lineText, 14, run.link ? royal : pen, -1, run.bold);
        if (run.link) {
          control(a, "topic" + to_string(n), lineText,
                  [this, to = int(run.link->target)] {
                    helpBack.push_back(topic);
                    topic = to;
                    page = 0;
                  });
          if (ui.widgets().back().focused || ui.widgets().back().hovered)
            fillBox(a, royal, dpi);
        }
        y += cap;
      }
    }
  helpLimit = std::max(0, n - (b.h - 2 * cap - px(8)) / cap);
}
} // namespace frontend
