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
  topics = res::read_winhelp(path);
  for (String db : {"SHARED", "WINGANT"}) {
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
      if (db == "SHARED"
              ? !(kind == 6 && id == 0)
              : !((kind == 2 && (id == 7010 || id == 7200 || (id >= 14300 && id <= 14563))) ||
                  (kind == 0 && (id == 34 || id == 35))))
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
      if (kind == 6) {
        menus =
            std::get<res::Menu>(res::decode({"SHARED", kind, id}, rec.data));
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
}
} // namespace frontend
