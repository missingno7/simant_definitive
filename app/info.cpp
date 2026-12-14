#include "game.hpp"

namespace frontend {
namespace {
namespace res = resources;
struct Fragment {
  String word;
  int x, y, width, target;
  bool bold;
};

// win_PrintStyleTextInRect. Record links by resource span before wrapping.
// The Windows and DOS 17 and 21 records agree byte for byte on these fields.
struct CardLine {
  String word;
  bool bold;
  int target;
};

std::vector<CardLine> words(String bytes, std::vector<res::Run> styles) {
  // DisplayCard compacts embedded controls and shifts later style offsets.
  for (auto pos = bytes.find('\0'); pos != String::npos; pos = bytes.find('\0')) {
    size_t end = pos;
    while (end < bytes.size() && Uint8(bytes[end]) < 32)
      ++end;
    for (auto &run : styles)
      if (run.position >= end)
        run.position -= unsigned(end - pos);
    bytes.erase(pos, end - pos);
  }
  std::vector<CardLine> result;
  size_t i = 0;
  while (i < bytes.size()) {
    auto next = std::ranges::upper_bound(styles, i, {}, &res::Run::position);
    bool bold = next != styles.begin() && (next - 1)->face == 0x100;
    size_t stop = next == styles.end() ? bytes.size()
                                        : std::min(size_t(next->position), bytes.size());
    auto span = bytes.substr(i, stop - i);
    int target = bold ? res::glossary_id(span).value_or(0) : 0;
    while (i < stop) {
      String word;
      do {
        auto ch = Uint8(bytes[i++]);
        if (ch == 0xd1)
          word += "\xe2\x80\x94";
        else if (ch == '\t')
          word += "  ";
        else if (ch < 128)
          word += char(ch);
        else
          throw std::runtime_error("Unknown Info character " + to_string(ch));
        if (String(" \r\n\t!),-.?]}").find(char(ch)) != String::npos)
          break;
      } while (i < stop && String(" \r\n\t([{").find(bytes[i]) == String::npos);
      result.push_back({std::move(word), bold, target});
    }
  }
  return result;
}
} // namespace

String Game::cardTitle() {
  if (card == 163)
    return cardText.at(163);
  return assets.content->articles.at(card).title;
}

void Game::book(Rect b) {
  const auto &data = std::get<res::Card>(shared.at(17, int16_t(card)).value);
  int k = std::max(1, std::min(client.w / data.width, client.h / data.height));
  if (manualScale && children[5].saved.w)
    k = std::min(k, u);
  fillBox(client, white);
  Rect body{middle(b).x - data.width * k / 2, middle(b).y - data.height * k / 2,
            data.width * k, data.height * k};
  Rect clip;
  if (!SDL_GetRectIntersection(&client, &body, &clip))
    return;
  check(SDL_SetRenderClipRect(r, &clip));
  auto rect = [&](res::Quad q) {
    return sub(body, q[1], q[0], q[3] - q[1], q[2] - q[0], k);
  };
  if (back.empty()) {
    back.resize(16);
    cardIndex = 0;
    back[0] = card;
  }
  int j = 0;
  auto link = [&](Rect t, int next, String label) {
    String key = next < 0 ? "definition" : "article";
    control(t, key + to_string(j++), label, [this, next, t] {
      if (next == 1) {
        if (int prev = back[(cardIndex - 1) & 15]) {
          card = prev;
          --cardIndex;
        }
      } else if (next < 0) {
        definition = to_string(-next);
        definitionAnchor = t;
      } else if (assets.content->articles.contains(next)) {
        back[++cardIndex & 15] = card = next;
        back[(cardIndex + 1) & 15] = 0;
      } else {
        notify("Missing encyclopedia card " + to_string(next));
      }
    });
    if (ui.widgets().back().focused || ui.widgets().back().hovered)
      fillBox(t, royal, dpi);
  };
  auto paragraph = [&](int id, Rect a, bool note) {
    auto &source = std::get<res::Text>(shared.at(10, int16_t(id)).value).text;
    String bytes = id == 802 || id == 865 ? cardText.at(id)
                                         : String(source.begin(), source.end());
    std::vector<res::Run> styles;
    if (id != 865)
      styles = std::get<res::Style>(shared.at(21, int16_t(id)).value).runs;
    auto tokens = words(std::move(bytes), std::move(styles));
    int size = 9 * k, h = 0, y = 0;
    std::vector<Fragment> fragments;
    for (; size > 0; --size) {
      int x = k;
      y = 4 * k;
      h = std::max(ui.fonts.measure("Ag", size, false).y,
                   ui.fonts.measure("Ag", size, true).y);
      fragments.clear();
      for (auto &token : tokens) {
        auto &s = token.word;
        if (s == "\r" || s == "\n") {
          x = k;
          y += h;
          continue;
        }
        int w = ui.fonts.measure(s, size, token.bold).x;
        if (x + w >= a.w && x > k) {
          x = k;
          y += h;
          if (s == " ")
            continue;
        }
        if (!fragments.empty() && fragments.back().y == y &&
            fragments.back().bold == token.bold && fragments.back().target == token.target) {
          fragments.back().word += s;
          fragments.back().width += w;
        } else
          fragments.push_back({s, x, y, w, token.target, token.bold});
        x += w;
      }
      if (y + h <= a.h || size == 1)
        break;
    }
    if (note) {
      // PopUpInfoWindow: centre on link, prefer below, flip above near bottom.
      a.h = y + h + 5 * k;
      a.x = middle(definitionAnchor).x - a.w / 2;
      if (a.x < body.x + 4 * k) {
        a.x = body.x + 4 * k;
        a.w += 8 * k;
      } else if (a.x + a.w > body.x + body.w - 4 * k) {
        a.w += 8 * k;
        a.x = body.x + body.w - 4 * k - a.w;
      }
      a.y = definitionAnchor.y + definitionAnchor.h + 4 * k;
      if (a.y + a.h > body.y + body.h - 10 * k)
        a.y = definitionAnchor.y - 4 * k - a.h;
      int border = 4 * k + dpi;
      a.y = std::clamp(a.y, body.y + border, body.y + body.h - a.h - border);
      box(inset(a, -border), white);
    }
    for (auto &f : fragments) {
      Point at{a.x + f.x, a.y + f.y};
      if (f.word.find_first_not_of(' ') != String::npos)
        ui.fonts.draw(f.word, size, f.bold, at, {0, 0, 0, 255});
      if (f.target && !note)
        link({at.x, at.y, f.width, h}, -f.target, f.word);
    }
  };
  auto &layerImage = assets.artwork.card(card);
  pic(layerImage, sub(body, 0, 0, layerImage.width, layerImage.height, k), k);
  for (auto &chunk : data.chunks) {
    if (auto p = std::get_if<res::CardPicture>(&chunk.body)) {
      for (auto &hot : p->links) {
        auto it = assets.content->articles.find(hot.target);
        link(rect(hot.rect), hot.target, it != assets.content->articles.end()
                 ? it->second.title : tr(hot.target == 1 ? "back" : "info"));
      }
    } else {
      auto &partText = std::get<res::CardText>(chunk.body);
      for (auto frame : partText.frames)
        paragraph(frame, rect(partText.rect), false);
    }
  }
  if (!definition.empty())
    paragraph(std::stoi(definition),
              {0, 0, body.w / 2, body.h - 13 * k - 2 * dpi}, true);
  check(SDL_SetRenderClipRect(r, nullptr));
}
} // namespace frontend
