#include "game.hpp"
#include "../resources/src/reader.hpp"

namespace frontend {
Assets::Assets() {
    auto root = SDL_getenv("SIMANT_ASSETS");
    if (!root || !*root)
        throw std::runtime_error("Set SIMANT_ASSETS to the original SHARED and HCEGANT directory");
    auto directory = std::filesystem::path(std::u8string(root, root + SDL_strlen(root)));
    auto shared = resources::read_database(directory, "SHARED");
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

// WINGANT type 132 packed DIB. Same database and LZSS reader as
// tools/art_catalogue.cpp.
void Game::ribbonArt() {
  namespace res = resources;
  auto env = SDL_getenv("SIMANT_WINDOWS_ASSETS");
  auto path =
      env ? std::filesystem::path(reinterpret_cast<const char8_t *>(env))
          : dir.parent_path().parent_path() / "simantw_recon" / "assets";
  windowsAssets = path;
  topics = res::read_winhelp(path);
  const int childIds[] = {0, 1, 18, 19, 21, 5};
  registration(path);
  for (String db : {"SHARED", "WINGANT", "MWINNT"}) {
    auto index = res::detail::load(path / (db + ".NDX")),
         bytes = res::detail::load(path / (db + ".DAT"));
    res::detail::Reader ndx{index, path / (db + ".NDX")};
    int count = ndx.le();
    ndx.take(18);
    while (count--) {
      auto offset = ndx.le32();
      auto id = ndx.sle();
      auto kind = ndx.byte();
      auto flags = ndx.byte();
      if (db == "MWINNT" ? !(kind == 2 && id == 17014)
          : db == "SHARED"
              ? !((kind == 6 && id == 0) || (kind == 10 && (id == 131 || id == 132)) ||
                  (kind == 4 && (id == 1700 || id == 1800 || id == 1010 ||
                                 (id >= 10000 && id <= 11112))))
              : !((kind == 2 && (id == 7010 || id == 7200 || (id >= 14300 && id <= 14563))) ||
                  (kind == 0 && id >= 34 && id <= 36) || (kind == 9 && id == 8)))
        continue;
      res::detail::Reader data{bytes, path / (db + ".DAT"),
                               res::Key{db, kind, id}};
      auto rec = data.from(size_t(offset) + 20);
      auto length = rec.le();
      rec.take(2);
      rec = rec.part(length);
      res::Bytes payload;
      if (flags & 1) {
        auto size = rec.le();
        payload = res::detail::lzss(rec, size);
        rec.data = payload;
      }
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
      if (db == "MWINNT") {
        // Only this Windows bank contains the lesson 11 legend (17014).
        auto bytes1 = rec.rest();
        if (bytes1.at(2) == 0)
          bytes1[2] = 1;
        auto &im = icons[id] =
            std::get<res::Picture>(res::decode({"HCEGANT", 2, id}, bytes1)).image;
        for (auto &v : im.pixels)
          v = v ? 15 : 0;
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
      if (id == 7200) {
        icons[id] =
            std::get<res::Picture>(res::decode({"HCEGANT", 2, id}, rec.data))
                .image;
        continue;
      }
      rec.take(2);
      rec.require(rec.byte() == 132, "Windows colour button");
      rec.take(5);
      auto &im = icons[id == 7010 ? yardStrip : id];
      im.width = rec.le();
      im.height = rec.le();
      size_t stride = (size_t(im.width) + 7) / 8 * 4;
      rec.require(rec.data.size() == stride * im.height,
                  "packed DIB scanlines");
      for (int y = im.height - 1; y >= 0; --y)
        for (size_t x = 0; x < im.width; ++x)
          im.pixels.push_back(Uint8(
              (rec.data[size_t(y) * stride + x / 2] >> (x % 2 ? 0 : 4)) & 15));
    }
  }
  if (menus.titles.strings.size() != 5 || menus.items.size() != 5)
    throw std::runtime_error("Missing or incomplete Windows SHARED/6/0 menu");
  if (dialogText.at(1010).size() != 27)
    throw std::runtime_error("Missing or incomplete Windows SHARED/4/1010 prompts");
  for (int j = 0; j < 3; ++j)
    if (ribbons[j].objects.empty())
      throw std::runtime_error("Missing WINGANT/0/" + to_string(34 + j));
  for (int i = 0; i < 6; ++i)
    if (authored[i].w <= 0 || authored[i].h <= 0)
      throw std::runtime_error("Missing WINGANT/9/8 offset for child " + to_string(childIds[i]));
}
} // namespace frontend
