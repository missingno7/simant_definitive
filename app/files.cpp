#include "game.hpp"
#include <fstream>
#include <cctype>

namespace frontend {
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
void Game::fileKey(const String &key) {
  if (key == "Backspace") {
    if (!filename.empty())
      filename.pop_back();
  } else if (key.size() == 1 &&
             std::isalnum(static_cast<unsigned char>(key[0])) &&
             filename.size() < 24)
    filename += key;
  fileError.clear();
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
    filename = filenames[size_t(index)];
    fileIndex = std::clamp(fileIndex, index - 6, index);
    ui.focus.clear();
    return true;
  }
  return false;
}
} // namespace frontend
