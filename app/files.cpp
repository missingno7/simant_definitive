#include "game.hpp"
#include <simant/import.hpp>
#include <fstream>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#endif

namespace frontend {
namespace fs = std::filesystem;
namespace {
String utf8(const fs::path &path) {
  auto s = path.u8string();
  return {s.begin(), s.end()};
}
fs::path filePath(const String &s) {
  return fs::path(std::u8string(s.begin(), s.end()));
}
bool same(const String &s, const String &t) {
  return SDL_strcasecmp(s.c_str(), t.c_str()) == 0;
}
}

// ProcMenu, MenuQuit and DoMenuEntry. The regular Save command reuses
// the last path. Both confirmation questions call SaveGame(0).
void Game::fileCommand(int id) {
  afterFile = 0;
  chooserLoad = false;
  if (id == 3) {
    dirty = false;
    sound.play(AudioRequest::Kind::music, 10001);
    show(Layer::scenario);
  } else if (id == 8 || (id == 4 && dirty)) {
    afterFile = id;
    show(Layer::confirm);
  } else if (id == 5 && !current.empty()) {
    filename = current;
    show(Layer::finished);
    commitFile();
  } else
    files(id != 4);
}

void Game::cancelFile() {
  if (afterFile == 4) {
    show(Layer::confirm);
    return;
  }
  afterFile = 0;
  if (chooserLoad && started)
    show(Layer::scenario);
  else
    close();
}

void Game::files(bool saving) {
  show(saving ? Layer::save : Layer::load);
  if (saves.empty())
    saves = filePath(SDL_GetBasePath()) / "Saves";
  filename.clear();
  caret = 0;
  replaceSelection = false;
#ifdef _WIN32
  // FileSelect uses the common dialog when available. Offscreen renderers
  // have no host window and always take the in-client RC path.
  if (auto window = SDL_GetRenderWindow(r)) {
    auto hwnd = SDL_GetPointerProperty(SDL_GetWindowProperties(window),
                                       SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
    if (hwnd) {
      wchar_t buffer[256]{};
      auto caption = filePath(tr(saving ? "saveTitle" : "loadTitle")).wstring();
      OPENFILENAMEW dialog{};
      dialog.lStructSize = sizeof(dialog);
      dialog.hwndOwner = static_cast<HWND>(hwnd);
      dialog.lpstrFilter = L"SimAnt Files(*.ANT)\0*.ant\0";
      dialog.nFilterIndex = 1;
      dialog.lpstrFile = buffer;
      dialog.nMaxFile = 256;
      dialog.lpstrDefExt = L"ant";
      dialog.lpstrTitle = caption.c_str();
      dialog.Flags = OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST |
                     (saving ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
      if (saving ? GetSaveFileNameW(&dialog) : GetOpenFileNameW(&dialog)) {
        auto path = fs::path(buffer);
        saves = path.parent_path();
        filename = utf8(path.filename());
        if (saving)
          show(Layer::finished);
        commitFile();
      } else if (auto code = CommDlgExtendedError())
        messageBox(tr("errorTitle"), tr("error") + " " + to_string(code),
                   [this] { cancelFile(); });
      else
        cancelFile();
      return;
    }
  }
#endif
  listFiles();
}

void Game::listFiles() {
  busy();
  fileIndex = 0;
  filenames.clear();
  std::error_code ec;
  if (saves.has_parent_path() && saves.parent_path() != saves)
    filenames.emplace_back("..");
  if (fs::exists(saves, ec)) {
    fs::directory_iterator it(saves, ec);
    for (; !ec && it != fs::directory_iterator{}; it.increment(ec)) {
      if (it->is_symlink(ec))
        continue;
      auto name = utf8(it->path().filename());
      if (it->is_directory(ec))
        filenames.push_back(name + "/");
      else if (layer == Layer::load && same(utf8(it->path().extension()), ".ant"))
        filenames.push_back(name);
    }
  }
  if (ec) {
    messageBox(tr("errorTitle"), utf8(saves) + "\n" + ec.message(),
               [this] { cancelFile(); });
    return;
  }
  std::ranges::sort(filenames);
}

void Game::commitFile() {
  busy();
  bool saving = layer != Layer::load;
  if (filename.empty()) {
    auto previousLayer = layer;
    messageBox(tr("errorTitle"), tr("emptyName"),
               [this, previousLayer] { show(previousLayer); });
    return;
  }
  auto path = (saves / filePath(filename)).lexically_normal();
  auto fail = [this](String msg) {
    messageBox(tr("errorTitle"), std::move(msg), [this] { cancelFile(); });
  };
  try {
    std::error_code ec;
    if (fs::is_directory(path, ec)) {
      saves = path;
      filename.clear();
      caret = 0;
      replaceSelection = false;
      listFiles();
      return;
    }
    if (!path.has_extension())
      path += ".ANT";
    auto name = utf8(path.filename());
    if (saving) {
      fs::create_directories(path.parent_path());
      if (fs::exists(path) && layer != Layer::finished) {
        filename = utf8(path);
        show(Layer::finished);
        return;
      }
      auto data = game.save();
      if (fs::space(path.parent_path()).available <= data.size() * 125 / 100) {
        messageBox(tr("messageTitle"), tr("noSpace"), [this] { cancelFile(); });
        return;
      }
      auto tmp = path;
      tmp += ".tmp";
      if (fs::is_symlink(path) || fs::exists(tmp) || fs::is_symlink(tmp))
        return fail(tr("createError") + "\n" + utf8(tmp));
      std::ofstream out(tmp, std::ios::binary);
      if (!out)
        return fail(tr("createError") + "\n" + utf8(path) + "\n" +
                    std::generic_category().message(errno));
      out.write(reinterpret_cast<const char *>(data.data()),
                std::streamsize(data.size()));
      out.close();
      if (out)
        fs::rename(tmp, path, ec);
      if (!out || ec) {
        auto detail = ec ? ec.message() : std::generic_category().message(errno);
        fs::remove(tmp, ec);
        current.clear();
        return fail(tr("writeError") + "\n" + utf8(path) + "\n" + detail);
      }
      dirty = false;
      current = utf8(path);
      messageBox(tr("message"), current + "\n" + tr("savedCorrectly"), [this] {
        int action = std::exchange(afterFile, 0);
        if (action == 8)
          quit = true;
        else if (action == 4)
          files(false);
      });
      return;
    }

    bool special = same(name, dialogText.at(1800).at(0));
    if (special) {
      if (randomize)
        seeds = {SDL_rand_bits(), uint16_t(SDL_rand_bits()), SDL_rand_bits()};
      game = Engine::practice_colonies(seeds.generation, seeds.simulation, assets.sine);
      speed = 1;
    } else {
      auto size = fs::file_size(path);
      if (size > 64000000)
        return fail(tr("readError"));
      std::ifstream in(path, std::ios::binary);
      if (!in)
        return fail(tr("openError") + "\n" + utf8(path) + "\n" +
                    std::generic_category().message(errno));
      std::vector<std::byte> data(static_cast<size_t>(size));
      if (!in.read(reinterpret_cast<char *>(data.data()), std::streamsize(size)))
        return fail(tr("readError"));
      auto loaded = Engine::load(data, assets.sine);
      if (auto error = std::get_if<LoadError>(&loaded); error && *error == LoadError::bad_magic)
        loaded = import_dos(data, assets.sine);
      if (auto error = std::get_if<LoadError>(&loaded))
        return fail(tr("readError") + "\n" + name + " (" + to_string(int(*error)) + ")");
      game = std::get<Engine>(std::move(loaded));
    }
    close();
    editTitle = special ? assets.lineAt(1001, 0) : name;
    current = chooserLoad ? "" : utf8(path);
    started = true;
    dirty = chooserLoad = yard = place = mini = false;
    messageTime = credit = cueTime = scent = variant = tool = 0;
    advice.clear();
    dialogs.clear();
    cursor.reset();
    sound.reset();
    propertyView = {};
    trails = false;
    resetEdit();
    for (auto &m : marks)
      m.reset();
    if (state.tutorial)
      children[0].saved = {};
    layout();
    tracking = true;
    mapScale = mapGoal = 1;
    mapX = mapY = 0;
    if (game.can(Pause{true}) == Admission::allowed)
      game.apply(Pause{true});
    refresh();
    if (actor)
      world.show(actor->cell, true);
    else if (!state.decision)
      view(Plane::surface);
  } catch (const fs::filesystem_error &e) {
    fail(tr(saving ? "createError" : "openError") + "\n" + utf8(path) + "\n" +
         e.code().message());
  }
}

void Game::filePrompt() {
  bool overwrite = layer == Layer::finished;
  int w = std::min(W - px(20), px(510)), h = cap * 5;
  auto b = overlay = Rect{(W - w) / 2, (H - h) / 2, w, h};
  box(b, silver, true);
  text({b.x + px(10), b.y, w - px(20), cap},
       tr(overwrite ? "messageTitle" : afterFile == 4 ? "confirmLoad" : "confirmQuit"),
       14, pen, -1, true);
  text({b.x + px(10), b.y + cap, w - px(20), cap * 2},
       overwrite ? tr("replaceFile") + " " + utf8(filePath(filename).filename())
                 : tr("confirmSave"), 15);
  Rect bottom{b.x + px(16), b.y + h - cap - px(14), w - px(32), cap};
  push(part(bottom, 0, 3, px(8)), "yes", tr("yes"), [this, overwrite] {
    if (overwrite)
      commitFile();
    else
      files(true);
  });
  push(part(bottom, 1, 3, px(8)), "no", tr("no"), [this, overwrite] {
    if (overwrite)
      return cancelFile();
    close();
    if (std::exchange(afterFile, 0) == 8)
      quit = true;
    else
      files(false);
  });
  push(part(bottom, 2, 3, px(8)), "cancel", tr("cancel"), [this, overwrite] {
    if (overwrite)
      cancelFile();
    else {
      afterFile = 0;
      close();
    }
  });
}

void Game::fileSelect(int index) {
  filename = filenames.at(size_t(index));
  caret = filename.size();
  replaceSelection = true;
}

void Game::fileDialog() {
  bool saving = layer == Layer::save;
  // RC OPEN and SAVEAS. Scale the dialog units with the live system font.
  int w = std::min(W - px(16), px(450)), h = cap * (saving ? 13 : 12);
  auto b = overlay = Rect{(W - w) / 2, (H - h) / 2, w, h};
  box(b, silver, true);
  auto row = [&](int n) {
    return Rect{b.x + px(14), b.y + n * cap, w - px(28), cap};
  };
  text(row(0), tr(saving ? "saveAsTitle" : "loadTitle"), 14, pen, -1, true);
  text(row(1), tr(saving ? "saveName" : "openName"), 14, pen, -1);
  control(row(2), "filename", tr(saving ? "saveName" : "openName"), [this] {
    replaceSelection = true;
    caret = filename.size();
  });
  box(row(2), white, true);
  auto edit = inset(row(2), px(4));
  if (replaceSelection && !filename.empty())
    fillBox(edit, 0xcde6fd);
  String display = filename;
  display.insert(caret, "|");
  check(SDL_SetRenderClipRect(r, &edit));
  text(edit, display, 14, pen, -1);
  check(SDL_SetRenderClipRect(r, nullptr));
  text(row(3), tr(saving ? "directory" : "files") + "  " + utf8(saves), 14, pen, -1);
  if (saving)
    text(row(4), tr("directories"), 14, pen, -1);
  int firstRow = saving ? 5 : 4;
  Rect list = row(firstRow);
  list.h = 7 * cap;
  list.w -= px(155);
  int listWidth = list.w;
  box(list, white);
  int limit = std::max(0, int(filenames.size()) - 7);
  if (limit) {
    list.w -= cap;
    int x = list.x + list.w;
    push({x, list.y, cap, cap}, "scrollUp", "\xe2\x86\x91", [this] { --fileIndex; }, false, {}, !fileIndex);
    push({x, list.y + 6 * cap, cap, cap}, "scrollDown", "\xe2\x86\x93", [this] { ++fileIndex; },
         false, {}, fileIndex == limit);
    int thumb = std::max(dpi * 4, 35 * cap / (limit + 7));
    fillBox({x, list.y + cap, cap, 5 * cap}, 0xe9e9e9);
    fillBox({x, list.y + cap + (5 * cap - thumb) * fileIndex / limit, cap, thumb}, shade);
  }
  for (int j = 0; j < 7 && j + fileIndex < int(filenames.size()); ++j) {
    int index = j + fileIndex;
    auto &name = filenames[size_t(index)];
    auto a = row(j + firstRow);
    a.w = list.w;
    a = inset(a, dpi);
    control(a, "file" + to_string(j), name, [this, index] { fileSelect(index); });
    auto &entry = ui.widgets().back();
    if (filename == name || entry.hovered || entry.focused)
      fillBox(a, filename == name ? 0xcde6fd : 0xe6f1fb);
    text(inset(a, px(4)), name, 14, pen, -1);
  }
  for (int j = 0; j < 2; j++) {
    auto a = row(firstRow + 1 + j * 2);
    a.x += listWidth + px(16);
    a.w -= listWidth + px(16);
    push(a, j ? "cancel" : "accept",
         tr(j ? "cancel" : saving ? "save" : "openFile"),
         [this, j] { j ? cancelFile() : commitFile(); }, !j);
  }
}

void Game::fileText(String value) {
  if (replaceSelection) {
    filename.clear();
    replaceSelection = false;
    caret = 0;
  }
  filename.insert(caret, value);
  caret += value.size();
  ui.focus = "filename";
}

void Game::fileKey(const String &key) {
  if (key == "Ctrl+A") {
    replaceSelection = true;
    return;
  }
  if (key == "Ctrl+V") {
    char *value = SDL_GetClipboardText();
    if (value) {
      fileText(value);
      SDL_free(value);
    }
    return;
  }
  auto next = [&](size_t i) {
    if (i < filename.size())
      ++i;
    while (i < filename.size() && (Uint8(filename[i]) & 192) == 128)
      ++i;
    return i;
  };
  size_t prev = caret ? caret - 1 : 0;
  while (prev && (Uint8(filename[prev]) & 192) == 128)
    --prev;
  if (key == "Left")
    caret = prev;
  else if (key == "Right")
    caret = next(caret);
  else if (key == "Home")
    caret = 0;
  else if (key == "End")
    caret = filename.size();
  else if (key == "Backspace" || key == "Delete") {
    if (replaceSelection)
      fileText("");
    else if (key == "Backspace") {
      filename.erase(prev, caret - prev);
      caret = prev;
    } else
      filename.erase(caret, next(caret) - caret);
  } else if (SDL_utf8strlen(key.c_str()) == 1) {
    fileText(key);
    return;
  }
  replaceSelection = false;
}

bool Game::fileSelection(Action action) {
  using A = Action;
  if ((layer == Layer::load || layer == Layer::save) && !filenames.empty() &&
      (action == A::down || action == A::up)) {
    auto found = std::ranges::find(filenames, filename);
    int index = found == filenames.end()
                    ? 0
                    : std::clamp(int(found - filenames.begin()) +
                                     (action == A::up ? -1 : 1),
                                 0, int(filenames.size()) - 1);
    fileSelect(index);
    fileIndex = std::clamp(fileIndex, index - 6, index);
    ui.focus.clear();
    return true;
  }
  return false;
}
} // namespace frontend
