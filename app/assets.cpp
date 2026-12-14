#include "game.hpp"
#include <simant/windows_content.hpp>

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
  const auto registration = res::read_registration(path);
  dialogText[0] = {"", registration.customer, " ", "", registration.number, " "};
  auto data = res::read_windows_content(path);
  menus = std::move(data.menus);
  for (size_t j = 0; j < data.ribbons.size(); ++j)
    ribbons[j] = std::move(data.ribbons[j]);
  for (size_t j = 0; j < data.children.size(); ++j) {
    auto [x, y, w, h] = data.children[j];
    authored[j] = {x, y, w, h};
  }
  for (const auto &[id, bytes] : data.cards)
    cardText[id].assign(bytes.begin(), bytes.end());
  for (const auto &[id, list] : data.dialogs)
    for (const auto &row : list.strings)
      dialogText[id].push_back(originalText({row.begin(), row.end()}));
  auto &titleText = cardText.at(163);
  std::erase(titleText, '\0');
  std::replace(titleText.begin(), titleText.end(), '_', ' ');
}
} // namespace frontend
