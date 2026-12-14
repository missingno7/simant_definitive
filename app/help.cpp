#include "game.hpp"

namespace frontend {
namespace {
namespace res = resources;
// DoEvent and data_23_ant_edit_state. Authored Help IDs are independent
// of button captions and of the command used when help mode is off.
unsigned pointerContext(const Game &app, Point p) {
  if (contains(app.ribbon, p)) {
    const auto &rw = app.ribbons[app.yard];
    unsigned base = app.yard ? 0x2300 : 0x2200;
    for (size_t j = 2; j < rw.objects.size(); ++j) {
      auto [x, y, a, b] = rw.objects[j].bounds;
      if (!contains(sub(app.ribbon, x - rw.bounds[0], y - rw.bounds[1],
                        a - x, b - y, app.u), p))
        continue;
      if (j <= 5 || j == 8 || (!app.yard && j <= 13 && j != 10))
        return base + unsigned(j);
      if (!app.yard && (j == 14 || j == 15))
        return base + unsigned(j) - 3;
      size_t start = app.yard ? 11 : 16;
      if (j >= start && j < start + 8) {
        constexpr unsigned userHelp[] = {
            0x23f, 0x23e, 0x23d, 0x23c, 0x237, 0x23a, 0x239, 0xfd32,
            0x238, 0xfd33, 0xfd36, 0xfd31, 0xfd35, 0xfd34, 0x23b, 0xfd47};
        return userHelp[app.users[app.yard][j - start]];
      }
      if (j >= start + 8 && j < start + 15)
        return 0xfd48;
      break;
    }
    return base;
  }
  int i = app.over(p);
  if (i < 0)
    return 0;
  if (i == 4) {
    if (auto w = app.ui.hit(p)) {
      if (w->id.starts_with("series"))
        return 0x1503 + unsigned(w->id.back() - '0');
      if (w->id == "histHelp")
        return 0x150d;
    }
  }
  constexpr unsigned ids[] = {4, 0x102, 0x1200, 0x1300, 0x1500, 0x500};
  return ids[i];
}

String fold(String s) {
  for (auto &ch : s)
    if (ch >= 'a' && ch <= 'z')
      ch = char(ch - 'a' + 'A');
  return s;
}
} // namespace

void Game::armHelp(bool on) {
  if (on && !questionCursor && String(SDL_GetCurrentVideoDriver()) != "dummy")
    questionCursor.reset(makeCursor(image("cursor.help")));
  helpArmed = on;
}

void Game::helpContext(unsigned id) {
  armHelp(false);
  for (size_t i = 0; i < topics.size(); ++i) {
    auto &ids = topics[i].contexts;
    if (std::ranges::find(ids, id) == ids.end())
      continue;
    topic = int(i);
    helpBack.clear();
    helpSearch = false;
    helpPopup.reset();
    show(Layer::help);
    return;
  }
  notify(tr("noHelp") + " " + to_string(id));
}

bool Game::panelInput(const Input &in) {
  using A = Action;
  auto act = in.action;
  if (layer == Layer::help) {
    if (helpPopup && (act == A::press || act == A::cancel || act == A::activate)) {
      helpPopup.reset();
      ui.down.clear();
      return true;
    }
    if (helpSearch) {
      if (act == A::cancel) {
        helpSearch = false;
        page = 0;
        return true;
      }
      if (act == A::shortcut) {
        if (in.key == "Backspace" && !helpQuery.empty())
          helpQuery.pop_back();
        else if (in.key.size() == 1)
          helpQuery += in.key;
        page = 0;
        return true;
      }
      if (act == A::activate && !ui.keyboard) {
        if (auto w = ui.find("result0"))
          activate(w->id);
        return true;
      }
    }
    return false;
  }
  if (layer == Layer::status || layer == Layer::population) {
    if (act == A::press || act == A::activate || act == A::cancel ||
        act == A::context || (act == A::release && layer == Layer::population &&
                              now / 55 - downAt / 55 >= 2) ||
        (act == A::shortcut && layer == Layer::status))
      close();
    return true;
  }
  if (!started || layer != Layer::none || state.decision)
    return false;
  if (act == A::shortcut && in.key == "F1" && !shift && highlight < 0) {
    helpContext(0x100);
    return true;
  }
  if (act == A::context || (act == A::shortcut &&
      (in.key == "Delete" || in.key == "Shift+F1" || (in.key == "F1" && shift)))) {
    armHelp(!helpArmed);
    return true;
  }
  if (helpArmed && act == A::cancel) {
    armHelp(false);
    return true;
  }
  if (helpArmed && act == A::press && in.at.y >= menuH && drop < 0) {
    if (auto id = pointerContext(*this, in.at))
      helpContext(id);
    return true;
  }
  if (!definition.empty() && (act == A::release || act == A::cancel || act == A::press)) {
    definition.clear();
    ui.down.clear();
    return true;
  }
  if ((act == A::press || (act == A::activate && ui.keyboard)) && drop < 0) {
    auto w = act == A::press ? ui.hit(in.at) : ui.find(ui.focus);
    if (act == A::press && w && w->id.starts_with("definition") && over(in.at) == 5) {
      raise(5);
      activate(w->id);
      return true;
    }
    if (w && (w->id == "pop1" || w->id == "pop2" || w->id == "population")) {
      // ButtonHeldInit counts two changes of GetTickCount()/55. A quick
      // click leaves the window up for the next press.
      downAt = now;
      show(Layer::population);
      return true;
    }
  }
  return false;
}
void Game::help() {
  using Run = res::HelpRun;
  auto picture = [&](const String &key) { return texture(assets.artwork.help(key).front()); };
  auto &t = topics.at(size_t(topic));
  auto visit = [this](int dest) {
    helpBack.push_back(topic);
    topic = dest;
    page = 0;
    helpSearch = false;
    ui.focus.clear();
  };
  Rect toolsRow{overlay.x + px(10), overlay.y + cap, overlay.w - px(20), cap};
  auto button = [&](int j, String id, String label, auto fn, bool disabled = false) {
    push(part(toolsRow, j, 6, px(3)), id, tr(label), fn, false, {}, disabled);
  };
  button(0, "contents", "contents", [visit] { visit(0); });
  button(1, "helpSearch", "helpSearch", [this] {
    helpSearch = !helpSearch;
    helpQuery.clear();
    page = 0;
  });
  button(2, "helpBack", "back", [this] {
    if (!helpSearch) {
      topic = helpBack.back();
      helpBack.pop_back();
    }
    helpSearch = false;
    page = 0;
  }, !helpSearch && helpBack.empty());
  button(3, "helpPrev", "helpPrev", [visit, prev = t.previous] {
    visit(int(*prev));
  }, !t.previous || helpSearch);
  button(4, "helpNext", "helpNext", [visit, next = t.next] {
    visit(int(*next));
  }, !t.next || helpSearch);
  button(5, "helpClose", "close", [this] { close(); });
  Rect area{overlay.x + px(16), overlay.y + cap * 2 + px(8),
            overlay.w - px(32), overlay.h - cap * 2 - px(16)};
  if (helpSearch) {
    std::vector<std::pair<String, int>> entries;
    for (size_t i = 0; i < topics.size(); ++i)
      for (auto &keyword : topics[i].keywords)
        if (fold(keyword).find(fold(helpQuery)) != String::npos)
          entries.emplace_back(keyword, int(i));
    std::ranges::sort(entries);
    Rect field{area.x, area.y, area.w, cap};
    box(field, white, true);
    text(inset(field, px(4)), tr("helpSearch") + "  " + helpQuery + "|", 14, pen, -1);
    int rows = area.h / cap - 1;
    helpLimit = std::max(0, int(entries.size()) - rows);
    page = std::min(page, helpLimit);
    if (entries.empty())
      text(area, tr("noMatches"), 14);
    for (int j = 0; j < rows && page + j < int(entries.size()); ++j) {
      auto &[word, id] = entries[size_t(page + j)];
      Rect lineBox{area.x, area.y + cap * (j + 1), area.w, cap};
      control(lineBox, "result" + to_string(j), word, [visit, id] { visit(id); });
      auto &widget = ui.widgets().back();
      if (widget.focused || widget.hovered)
        fillBox(lineBox, 0xd7ecfc);
      text(part(lineBox, 0, 2), word, 14, pen, -1);
      text(part(lineBox, 1, 2), topics[size_t(id)].title, 14, royal, -1);
    }
    return;
  }

  // Flow authored runs into shared lines. Pictures and text share the same
  // link destinations, clipping, vertical centring and keyboard navigation.
  struct Piece {
    Rect box;
    String label;
    const Run *run;
  };
  std::vector<Piece> pieces;
  int rowHeight = px(21), x = 0, y = 0, h = rowHeight;
  size_t startLine = 0;
  bool centred = false;
  auto finish = [&] {
    for (; startLine < pieces.size(); ++startLine) {
      auto &a = pieces[startLine].box;
      if (centred)
        a.x += (area.w - x) / 2;
      a.y = y + (h - a.h) / 2;
    }
    y += h;
    x = 0;
    h = rowHeight;
  };
  // The only nonzero HC30 paragraph flags in SIMANT.HLP are 0x0800
  // on H534 paragraphs 1..3. HelpParagraph retains only the runs.
  size_t paragraph = 0;
  for (auto &para : t.paragraphs) {
    centred = t.id == 534 && paragraph >= 1 && paragraph <= 3;
    ++paragraph;
    for (auto &run : para) {
      if (run.kind == Run::Kind::tab) {
        // H501 uses two stops for six-digit scores and one after a
        // seven-digit score. Measure the stop in the current face.
        int tab = width("000,000", 14) + px(4);
        x = (x / tab + 1) * tab;
        continue;
      }
      if (run.kind == Run::Kind::picture) {
        auto tex = picture(run.value);
        int scale = std::max(1, std::min(u, area.w / tex->w));
        int w = tex->w * scale, height = tex->h * scale;
        if (x + w > area.w)
          finish();
        pieces.push_back({{x, y, w, height}, run.value, &run});
        h = std::max(h, height);
        x += w;
        continue;
      }
      auto &s = run.value;
      size_t pos = 0;
      while (pos < s.size()) {
        auto end = s.find(' ', pos);
        end = end == String::npos ? s.size() : end + 1;
        String word = s.substr(pos, end - pos);
        pos = end;
        int w = width(word, 14, run.bold);
        if (x + w > area.w && x)
          finish();
        if (word != " " && pieces.size() > startLine && pieces.back().run == &run) {
          auto &lastPiece = pieces.back();
          lastPiece.label += word;
          lastPiece.box.w = width(lastPiece.label, 14, run.bold);
          x = lastPiece.box.x + lastPiece.box.w;
        } else {
          if (word != " ")
            pieces.push_back({{x, y, w, rowHeight}, word, &run});
          x += w;
        }
      }
    }
    if (para.empty())
      h = px(10);
    finish();
  }
  helpLimit = std::max(0, (y - area.h + rowHeight - 1) / rowHeight);
  page = std::min(page, helpLimit);
  check(SDL_SetRenderClipRect(r, &area));
  int n = 0;
  for (auto &piece : pieces) {
    auto &run = *piece.run;
    auto a = piece.box;
    a.x += area.x;
    a.y += area.y - page * rowHeight;
    Rect hit;
    if (run.link)
      ++n;
    if (!SDL_GetRectIntersection(&area, &a, &hit))
      continue;
    if (run.kind == Run::Kind::picture) {
      auto dst = fr(a);
      check(SDL_RenderTexture(r, picture(run.value), nullptr, &dst));
    } else {
      text(a, piece.label, 14, run.link ? 0x006600 : pen, -1, run.bold);
      if (run.link)
        fillBox({a.x, a.y + a.h - dpi, a.w, dpi}, 0x006600);
    }
    if (run.link) {
      int dest = int(run.link->target);
      control(hit, "topic" + to_string(n), topics.at(size_t(dest)).title,
              [this, visit, dest, hit, popupLink = run.link->popup] {
        if (popupLink) {
          helpPopup = dest;
          helpAnchor = middle(hit);
        } else
          visit(dest);
      });
      if (ui.widgets().back().focused || ui.widgets().back().hovered)
        fillBox(hit, royal, dpi);
    }
  }
  check(SDL_SetRenderClipRect(r, nullptr));
  if (helpLimit) {
    int len = std::max(px(12), area.h * area.h / y);
    int top = (area.h - len) * page / helpLimit;
    fillBox({area.x + area.w + px(5), area.y + top, px(6), len}, shade);
  }
  if (helpPopup) {
    // All popup links in SIMANT.HLP point to the captioned ant plates
    // (topics 455..465), each with one bitmap.
    auto &targetTopic = topics.at(size_t(*helpPopup));
    auto tex = picture(targetTopic.paragraphs.at(2).at(0).value);
    int k = std::max(1, std::min(u, (area.h - cap - px(16)) / tex->h));
    int w = std::max(tex->w * k, width(targetTopic.title, 14, true)) + px(16);
    int height = tex->h * k + cap + px(12);
    int top = helpAnchor.y + height < area.y + area.h
                  ? helpAnchor.y : helpAnchor.y - height;
    Rect note{std::clamp(helpAnchor.x - w / 2, area.x, area.x + area.w - w),
              std::max(area.y, top), w, height};
    ui.modal();
    box(note, white);
    text({note.x, note.y, note.w, cap}, targetTopic.title, 14, pen, 0, true);
    auto dst = fr({middle(note).x - tex->w * k / 2, note.y + cap, tex->w * k, tex->h * k});
    check(SDL_RenderTexture(r, tex, nullptr, &dst));
  }
}
} // namespace frontend
