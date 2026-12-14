#include "four.hpp"
#include <fstream>
namespace four {
void Game::menu() {
  auto at = *target;
  auto c = game.inspect(at).value();
  auto p = world.project(at);
  if (!contains(world.area, p))
    p = pointer;
  p.x += world.zoom * 9;
  p.y -= px(12);
  if (actor && actor->cell == at && !held) {
    int id = founder() ? 4502 : spider() ? 4504 : 4500;
    int win = founder() ? 8 : spider() ? 32 : 7;
    int n = founder() ? 2 : spider() ? 3 : 5;
    auto b = popup(image(id).width, image(id).height, p);
    pic(id, b, u);
    for (int j = 0; j < n; j++) {
      auto o = actions.at(size_t(!founder() && !spider() && j == 4 ? 5 : j));
      auto status = game.can(o.command);
      hotPicture(
          b, win, 1, 2 + j, o.id + "Order", o.label,
          [this, o] {
            close();
            apply(o.command);
          },
          false, reason(status), status != Admission::allowed);
      if (status != Admission::allowed) {
        auto a = crop(win, 1, 2 + j);
        fillBox(sub(b, a.x, a.y, a.w, a.h, u), silver, 0, 145);
      }
    }
    hotPicture(b, win, 1, n + 2, "askHelp", tr("help"), [this] {
      helpOn(founder()  ? "The New Queen"
             : spider() ? "The Spider"
                        : "The Yellow Ant");
    });
    return;
  }
  auto b = popup(82, 86, p);
  pic(4510, b, u);
  text(sub(b, 2, 2, 78, 13, u), name(c), 13);
  if (c.occupant) {
    auto &a = *c.occupant;
    if (a.activity)
      text(sub(b, 3, 28, 76, 19, u), tr("act" + to_string(int(*a.activity))),
           13);
    text(sub(b, 3, 64, 76, 16, u), tr(loads[int(a.load)]), 13);
  } else
    fillBox(sub(b, 2, 16, 78, 67, u), 0xc3c3c3);
  control(b, "askInfo", tr("info"), [this, c] {
    constexpr int cards[] = {130, 164, 140, 141, 143, 144, 145, 142, 150, 130};
    card = c.occupant   ? cards[int(c.occupant->caste)]
           : c.food     ? 173
           : c.entrance ? 147
                        : 128;
    close();
    raise(5);
  });
}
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
void Game::sheet() {
  ui.modal();
  if (layer == Layer::scenario) {
    title();
    return;
  }
  if (layer == Layer::orders) {
    menu();
    return;
  }
  if (layer == Layer::toolsMenu || layer == Layer::options ||
      layer == Layer::switchMode) {
    palette();
    return;
  }
  if (layer == Layer::assign) {
    auto b = popup(187, 166, origin);
    pic(7200, b, u);
    for (int j = 0; j < 16; j++)
      control(sub(b, 3 + 90 * (j / 8), 3 + 20 * (j % 8), 90, 20, u),
              "choice" + to_string(j), tr("assign"), [this, j] {
                users[yard][slot] = j;
                if (!only)
                  users[!yard][slot] = j;
                close();
              });
    return;
  }
  if (layer == Layer::load || layer == Layer::save) {
    fileDialog();
    return;
  }
  int id = layer == Layer::about        ? 3000
           : layer == Layer::status     ? 13000
           : layer == Layer::population ? 14002
                                        : 0;
  if (id) {
    auto &im = image(id);
    auto b = popup(im.width, im.height,
                   {(W - im.width * u) / 2, (H - im.height * u) / 2});
    pic(id, b, u);
    if (layer == Layer::about)
      pic(3001, sub(b, 32, 58, 254, 112, u), u);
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
    control(b, "dismiss", tr("dismiss"), [this] { close(); });
    return;
  }
  if (layer == Layer::finish &&
      state.decision->kind != Decision::Kind::payoff) {
    auto lines = wrap(ending, 320 * u, 14);
    int h = 200 * u + int(lines.size()) * px(21) + cap + px(18);
    auto b = overlay = Rect{(W - 320 * u) / 2, (H - h) / 2, 320 * u, h};
    box(b, white);
    pic(16100, sub(b, 0, 0, 320, 200, u), u);
    auto stats = game.statistics();
    text(sub(b, 49, 94, 222, 25, u), to_string(stats.score), 18);
    text(sub(b, 49, 153, 222, 27, u), assets.lineAt(1900, stats.rating_index),
         16);
    int y = b.y + 200 * u;
    for (auto &l : lines) {
      text({b.x, y, b.w, px(21)}, l, 14);
      y += px(21);
    }
    push({middle(b).x - px(50), y + px(7), px(100), cap}, "continue", tr("ok"),
         [this] {
           auto id0 = state.decision->id;
           close();
           apply(Acknowledge{id0});
           started = false;
           ending.clear();
         });
    return;
  }
  int w = std::min(W - px(20), px(layer == Layer::help ? 760 : 510));
  int h = layer == Layer::help     ? H - px(72)
          : layer == Layer::finish ? std::min(H - px(40), px(452))
                                   : cap * 5;
  auto b = overlay = Rect{(W - w) / 2, (H - h) / 2, w, h};
  box(b, white, true);
  text({b.x, b.y, w, cap},
       layer == Layer::help ? topics.at(size_t(topic)).title : tr("title"), 14);
  if (layer == Layer::help) {
    help();
    return;
  }
  Rect bottom{b.x + px(16), b.y + h - cap - px(14), w - px(32), cap};
  if (layer == Layer::confirm || layer == Layer::finished) {
    bool overwrite = layer == Layer::finished;
    text({b.x, b.y + cap, w, cap * 2},
         tr(overwrite ? "overwrite" : "confirmSave"), 15);
    push(part(bottom, 0, 3, px(8)), "yes", tr("yes"), [this, overwrite] {
      if (overwrite)
        commitFile();
      else
        files(true);
    });
    push(part(bottom, 1, 3, px(8)), "no", tr("no"), [this, overwrite] {
      if (overwrite) {
        show(Layer::save);
        return;
      }
      close();
      if (afterFile == 8)
        quit = true;
      else if (afterFile == 4)
        files(false);
      else
        show(Layer::scenario);
    });
    push(part(bottom, 2, 3, px(8)), "cancel", tr("cancel"),
         [this] { close(); });
    return;
  }
  pic(16200, {b.x, b.y + cap, w, h - 3 * cap});
  push(part(bottom, 1, 3), "continue", tr("ok"), [this] {
    auto id0 = state.decision->id;
    close();
    apply(Acknowledge{id0});
  });
}
void Game::notices() {
  if (!eventTime || eventText.empty())
    return;
  int iw = eventPic ? image(eventPic).width * u : 0;
  int w = std::min(W - px(20), px(420) + iw);
  auto lines = wrap(eventText, w - iw - px(46), 14);
  int h = std::max(eventPic ? image(eventPic).height * u : 0,
                   int(lines.size()) * px(21)) +
          px(34);
  Rect b{(W - w) / 2, (H - h) / 2, w, h};
  box(b, white, true);
  if (eventPic)
    pic(eventPic, {b.x + px(12), b.y, iw, h}, u);
  int y = middle(b).y - int(lines.size()) * px(21) / 2;
  for (auto &s : lines) {
    text({b.x + iw + px(24), y, w - iw - px(40), px(21)}, s, 14, pen, -1);
    y += px(21);
  }
  control(
      b, "event", eventText, [this] { eventTime = 0; }, false, tr("dismiss"));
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
} // namespace four

namespace four {
void Game::files(bool saving) {
  show(saving ? Layer::save : Layer::load);
  saves = std::filesystem::path(
              reinterpret_cast<const char8_t *>(SDL_GetBasePath())) /
          "Saves";
  fileError.clear();
  filename = saving ? current : "";
  fileIndex = 0;
  filenames.clear();
  std::error_code ec;
  if (std::filesystem::exists(saves, ec))
    for (auto &entry : std::filesystem::directory_iterator(saves, ec)) {
      if (entry.path().extension() == ".ant" && entry.is_regular_file() &&
          !entry.is_symlink())
        filenames.push_back(entry.path().stem().string());
    }
  if (ec)
    fileError = tr("error");
  std::ranges::sort(filenames);
}
void Game::commitFile() {
  if (filename.empty())
    return;
  bool saving = layer != Layer::load;
  auto path = saves / (filename + ".ant");
  try {
    if (saving) {
      std::filesystem::create_directories(saves);
      if (std::filesystem::exists(path) && layer != Layer::finished) {
        show(Layer::finished);
        return;
      }
      auto data = game.save();
      auto tmp = path;
      tmp += ".tmp";
      if (std::filesystem::is_symlink(tmp) || std::filesystem::is_symlink(path))
        throw std::runtime_error("link");
      std::ofstream out(tmp, std::ios::binary);
      out.exceptions(std::ios::badbit | std::ios::failbit);
      out.write(reinterpret_cast<const char *>(data.data()),
                std::streamsize(data.size()));
      out.close();
      std::filesystem::rename(tmp, path);
      close();
      current = filename;
      if (afterFile == 8)
        quit = true;
      else if (afterFile == 3)
        show(Layer::scenario);
      else if (afterFile == 4)
        files(false);
    } else {
      auto sz = std::filesystem::file_size(path);
      if (sz > 64000000)
        throw std::runtime_error("size");
      std::vector<std::byte> data(static_cast<size_t>(sz));
      std::ifstream in(path, std::ios::binary);
      in.exceptions(std::ios::failbit | std::ios::badbit);
      in.read(reinterpret_cast<char *>(data.data()),
              std::streamsize(data.size()));
      auto result = Engine::load(data, assets.sine);
      game = std::move(std::get<Engine>(result));
      current = filename;
      close();
      started = true;
      yard = place = false;
      messageTime = eventTime = cueTime = lesson = scent = variant = tool = 0;
      advice.clear();
      ending.clear();
      pendingPictures.clear();
      for (auto &m : marks)
        m.reset();
      layout();
      tracking = true;
      refresh();
      if (!actor)
        view(Plane::surface);
    }
  } catch (const std::exception &) {
    fileError = tr("error");
    show(saving ? Layer::save : Layer::load);
  }
}
void Game::fileDialog() {
  bool saving = layer == Layer::save;
  int w = std::min(W, px(420)), h = cap * 13;
  auto b = overlay = Rect{(W - w) / 2, (H - h) / 2, w, h};
  box(b, silver, true);
  auto row = [&](int n) {
    return Rect{b.x + px(14), b.y + n * cap, w - px(28), cap};
  };
  text(row(0), tr(saving ? "save" : "openFile"), 14);
  text(row(1), tr(saving ? "saveName" : "openName"), 14, pen, -1);
  control(row(2), "filename", tr(saving ? "saveName" : "openName"), [] {});
  box(row(2), white, true);
  text(inset(row(2), px(6)), filename + "|", 14, pen, -1);
  text(row(3), tr("files") + "  Saves", 14, pen, -1);
  Rect list = row(4);
  list.h = 7 * cap;
  list.w -= px(120);
  box(list, white);
  for (int j = 0; j < 7 && j + fileIndex < int(filenames.size()); j++) {
    String nameText = filenames[size_t(j + fileIndex)];
    auto a = row(j + 4);
    a.w = list.w;
    a = inset(a, dpi);
    control(a, "file" + to_string(j), nameText,
            [this, nameText] { filename = nameText; });
    auto &entry = ui.widgets().back();
    if (filename == nameText || entry.hovered || entry.focused)
      fillBox(a, filename == nameText ? 0xcde6fd : 0xe6f1fb);
    text(inset(a, px(4)), nameText, 14, pen, -1);
  }
  for (int j = 0; j < 2; j++) {
    auto a = row(5 + j * 2);
    a.x += list.w + px(12);
    a.w -= list.w + px(12);
    push(
        a, j ? "cancel" : "accept",
        tr(j        ? "cancel"
           : saving ? "save"
                    : "openFile"),
        [this, j] {
          if (j)
            close();
          else
            commitFile();
        },
        !j, {}, !j && filename.empty());
  }
  text(row(11), fileError, 14, scarlet);
}
} // namespace four
