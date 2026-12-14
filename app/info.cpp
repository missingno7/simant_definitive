#include "game.hpp"

namespace frontend {
void Game::book(Rect b) {
  auto item = resources::information_card(*assets.content, card);
  const auto &data =
      std::get<resources::Card>(shared.at(17, int16_t(card)).value);
  int k = std::max(1, std::min(b.w / 320, b.h / 200));
  fillBox(client, white);
  check(SDL_SetRenderClipRect(r, &client));
  Rect body{middle(b).x - 160 * k, middle(b).y - 100 * k, 320 * k, 200 * k};
  auto rect = [&](auto q) {
    return sub(body, q[1], q[0], q[3] - q[1], q[2] - q[0], k);
  };
  size_t j = 0, drawn = 0;
  for (auto &chunk : data.chunks) {
    if (auto p = std::get_if<resources::CardPicture>(&chunk.body)) {
      if (drawn++ == item.illustrations.size())
        break;
      auto a = rect(p->rect);
      // Documented absent DOS card references (docs/design/original-art.md).
      int bitmap = p->bitmap;
      if (bitmap != 151 && !(bitmap >= 161 && bitmap <= 169) && bitmap != 171 &&
          bitmap != 211 && bitmap != 430 && bitmap != 570 && bitmap != 860 &&
          bitmap != 875 && bitmap != 877) {
        auto &im = image(p->bitmap);
        pic(p->bitmap, {a.x, a.y, im.width * k, im.height * k}, k);
      }
      for (auto &link : p->links) {
        int next = link.target;
        auto t = rect(link.rect);
        control(t, "article" + to_string(j++), tr("info"), [this, next] {
          if (next == 1) {
            if (!back.empty()) {
              card = back.back();
              back.pop_back();
            }
          } else if (next < 0)
            definition = assets.content->paragraphs.at(-next);
          else if (assets.content->articles.contains(next)) {
            back.push_back(card);
            card = next;
          }
        });
        if (ui.widgets().back().focused || ui.widgets().back().hovered)
          fillBox(t, royal, dpi);
      }
    } else {
      auto &partText = std::get<resources::CardText>(chunk.body);
      auto a = inset(rect(partText.rect), dpi);
      String content;
      for (auto frame : partText.frames)
        content += assets.content->paragraphs.at(frame) + " ";
      int size = 16;
      auto lines = wrap(content, a.w, size);
      while (size > 7 && int(lines.size()) * px(size + 4) > a.h)
        lines = wrap(content, a.w, --size);
      int y = a.y;
      for (auto &v : lines) {
        text({a.x, y, a.w, px(size + 4)}, v, size, pen, -1);
        y += px(size + 4);
      }
    }
  }
  if (!definition.empty()) {
    auto lines = wrap(definition, b.w - px(32), 14);
    int h = px(20 + int(lines.size()) * 22);
    Rect note{b.x, middle(b).y - h / 2, b.w, h};
    box(note, white);
    int y = note.y + px(10);
    for (auto &v : lines) {
      text({note.x, y, note.w, px(22)}, v, 14);
      y += px(22);
    }
    control(note, "definition", tr("back"), [this] { definition.clear(); });
  }
  check(SDL_SetRenderClipRect(r, nullptr));
}
} // namespace frontend
