#include "game.hpp"
#include "../resources/src/windows_art.hpp"

namespace frontend {
Assets::Assets() {
    auto root = SDL_getenv("SIMANT_ASSETS");
    if (!root || !*root)
        throw std::runtime_error("Set SIMANT_ASSETS to the original SHARED and HCEGANT directory");
    auto directory = std::filesystem::path(std::u8string(root, root + SDL_strlen(root)));
    shared = resources::read_database(directory, "SHARED");
    graphics = resources::read_database(directory, "HCEGANT");
    sine = resources::decode_sine(shared);
    content = resources::decode_content(shared, graphics);
}

// The only non-ASCII Mac Roman bytes in these original message and rating lists.
// See design_kit.py's text decoder and SHARED lists 10048 and 1900.
static String originalText(const String& bytes) {
    String result;
    for (char c : bytes) {
        if (Uint8(c) < 128)
            result += c;
        else if (Uint8(c) == 0xd5)
            result += "’";
        else if (Uint8(c) == 0xaa)
            result += "™";
        else
            throw std::runtime_error("Unhandled game text byte " + std::to_string(Uint8(c)));
    }
    return result;
}

String Assets::lineAt(int key, int index) const {
    auto it = content->lists.find(key);
    if (it == content->lists.end() || size_t(index) >= it->second.size())
        throw std::runtime_error("Missing game string " + std::to_string(key) + "/" + std::to_string(index));
    return originalText(it->second[size_t(index)]);
}

void Game::ribbonArt() {
  namespace res = resources;
  auto env = SDL_getenv("SIMANT_WINDOWS_ASSETS");
  auto path =
      env && *env ? std::filesystem::path(reinterpret_cast<const char8_t *>(env))
          : dir.parent_path().parent_path() / "simantw_recon" / "assets";
  topics = res::read_winhelp(path);
  const int childIds[] = {0, 1, 18, 19, 21, 5};
  registration(path);
  for (String db : {"SHARED", "WINGANT"}) {
    for (const auto &[key, body] : res::detail::windows_records(path, db)) {
      auto [name, kind, id] = key;
      if (db == "SHARED") {
        if ((kind == 10 && (id == 802 || id == 865)) || (kind == 19 && id == 163)) {
          auto value = res::decode(key, body);
          auto &bytes = kind == 19 ? std::get<res::CardTitle>(value).text
                                   : std::get<res::Text>(value).text;
          cardText[id].assign(bytes.begin(), bytes.end());
          continue;
        }
        if (!((kind == 6 && id == 0) || (kind == 10 && (id == 131 || id == 132)) ||
              (kind == 4 && (id == 1700 || id == 1800 || id == 1010 ||
                             (id >= 10000 && id <= 11112)))))
          continue;
      } else if (!((kind == 0 && (id == 34 || id == 35)) || (kind == 9 && id == 8)))
        continue;
      res::detail::Reader rec{body, path / (db + ".DAT"), key};
      if (kind == 4) {
        auto list = std::get<res::Strings>(res::decode({db, kind, id}, rec.data));
        for (auto &row : list.strings)
          dialogText[id].push_back(originalText({row.begin(), row.end()}));
        continue;
      }
      if (kind == 10) {
        auto row = rec.rest();
        if (!row.empty() && row.back() == 0)
          row.pop_back();
        dialogText[id] = {originalText({row.begin(), row.end()})};
        continue;
      }
      if (kind == 6) {
        menus =
            std::get<res::Menu>(res::decode({"SHARED", kind, id}, rec.data));
        continue;
      }
      // win_LoadAllWindows: colour desktop taller than 480, WINGANT/9/8.
      // win_Recalc resolves the right and bottom relative to the origin.
      if (kind == 9) {
        for (int j = 0; j < 6; j++) {
          auto entry = rec.from(size_t(childIds[j]) * 8);
          authored[j] = {entry.sle(), entry.sle(), entry.sle(), entry.sle()};
        }
        continue;
      }
      if (kind == 0) {
        ribbons[id - 34] =
            std::get<res::Window>(res::decode({"HCEGANT", kind, id}, rec.data));
        continue;
      }
    }
  }
  auto &titleText = cardText.at(163);
  std::erase(titleText, '\0');
  std::replace(titleText.begin(), titleText.end(), '_', ' ');
  if (menus.titles.strings.size() != 5 || menus.items.size() != 5)
    throw std::runtime_error("Missing or incomplete Windows SHARED/6/0 menu");
  if (dialogText.at(1010).size() != 27)
    throw std::runtime_error("Missing or incomplete Windows SHARED/4/1010 prompts");
  for (int j = 0; j < 2; ++j)
    if (ribbons[j].objects.empty())
      throw std::runtime_error("Missing WINGANT/0/" + to_string(34 + j));
  for (int i = 0; i < 6; ++i)
    if (authored[i].w <= 0 || authored[i].h <= 0)
      throw std::runtime_error("Missing WINGANT/9/8 offset for child " + to_string(childIds[i]));
}
} // namespace frontend
