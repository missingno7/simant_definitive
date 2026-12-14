#include <simant/artwork.hpp>
#include "../src/windows_art.hpp"
#include "../../tests/check.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>

namespace {
using namespace simant::resources;

enum class Press { none, index, rgb };
struct Expectation {
    const char* name;
    char source;
    int id, window, object, stamp;
    Press press;
    int width, height, count, dx, dy, key;
    ArtSource policy;
};
constexpr Expectation table[] = {
#include "art_table.inc"
};

// Compare every pixel of the base and a bevel pair with the original bottom-up DIBs.
// Read indices independently of windows_picture and the generated palette.
void ribbons(const Artwork& art, const std::filesystem::path& windows) {
    const auto& palette = art.at("palette.world").front().pixels;
    constexpr unsigned expected[] = {15, 3, 9, 11, 6, 5, 7, 13, 12, 3, 8, 1, 6, 4, 7, 0};
    unsigned checked = 0;
    for (const auto& [key, body] : detail::windows_records(windows, "WINGANT")) {
        if (key.kind != 2 || (key.id != 14301 && key.id != 14423 && key.id != 14473)) continue;
        const auto& frame = key.id == 14301 ? art.at("ribbon.patch").front()
                                            : art.at("button.user.behavior").at(key.id == 14473);
        CHECK(body.at(2) == 132);
        const auto width = static_cast<unsigned>(frame.width), height = static_cast<unsigned>(frame.height);
        unsigned stride = ((width + 7) / 8) * 4;
        for (unsigned y = 0; y < height; ++y)
            for (unsigned x = 0; x < width; ++x) {
                unsigned packed = body.at(12 + (height - y - 1) * stride + x / 2);
                unsigned index = (packed >> (x % 2 ? 0 : 4)) & 15;
                CHECK(frame.pixels.at(y * width + x) == palette.at(expected[index]));
            }
        ++checked;
    }
    CHECK(checked == 3);
}

// Check the DOS crops against the original indexed pixels, including both
// the bevel of the tool well and the stamp drawn into it.
void buttons(const Artwork& art, const std::filesystem::path& dos) {
    auto db = read_database(dos, "HCEGANT");
    const auto& palette = art.at("palette.world").front().pixels;
    auto picture = [&](int id) -> const Image& {
        return std::get<Picture>(db.at(2, static_cast<SignedWord>(id)).value).image;
    };
    for (const auto& e : table) {
        std::string_view name = e.name;
        if (!name.starts_with("button.")) continue;
        if (name.starts_with("button.history.") && name != "button.history.help") continue;
        if (name.starts_with("button.user.") || name.starts_with("button.bookmark.")) {
            CHECK(art.source(name) == ArtSource::vga);
            continue;
        }
        CHECK(art.source(name) == ArtSource::dos);
        CHECK(e.press == Press::none || e.press == Press::index);
        const auto& frame = art.at(name).at(e.press == Press::index);
        const auto& strip = picture(e.id);
        const auto& stamp = e.stamp ? picture(e.stamp) : strip;
        for (int y = 0; y < frame.height; ++y)
            for (int x = 0; x < frame.width; ++x) {
                auto pos = (frame.dy + y) * strip.width + frame.dx + x;
                auto ink = strip.pixels.at(static_cast<std::size_t>(pos));
                if (e.stamp && x >= 3 && x < 19 && y < 16)
                    ink = stamp.pixels.at(static_cast<std::size_t>(16 * y + x - 3));
                if (e.press == Press::index) ink ^= 15;
                CHECK(frame.pixels.at(static_cast<std::size_t>(frame.width * y + x)) == palette.at(ink));
            }
    }
}

void missing(const std::filesystem::path& dos, const std::filesystem::path& windows, const char* file) {
    try {
        Artwork art(dos, windows);
        CHECK(false);
    } catch (const Error& e) {
        CHECK(e.file.filename() == file);
        CHECK(std::string_view(e.what()).find(file) != std::string_view::npos);
    }
}
} // namespace

int main() try {
    const auto* env = std::getenv("SIMANT_ASSETS");
    if (!env || !*env) return 77;
    const std::filesystem::path dos(reinterpret_cast<const char8_t*>(env));
    missing(dos / "missing-dos", dos, "HCEGANT.NDX");
    missing(dos, dos / "missing-windows", "WINGANT.NDX");
    Artwork art;
    buttons(art, dos);
    const auto* env_windows = std::getenv("SIMANT_WINDOWS_ASSETS");
    ribbons(art, env_windows && *env_windows
                     ? std::filesystem::path(reinterpret_cast<const char8_t*>(env_windows))
                     : dos.parent_path().parent_path() / "simantw_recon" / "assets");
    CHECK_THROWS(art.source("unknown"), Error);
    CHECK(art.source("button.view.surface") == ArtSource::dos);
    CHECK(art.at("button.view.surface").front().dx == 47);
    CHECK(art.at("button.patch.mini").front().width == 41);
    CHECK(art.at("button.scent.alarm").front().height == 40);
    CHECK(art.source("help.menu.worker") == ArtSource::vga);
    CHECK(art.source("cursor.inspect") == ArtSource::native);
    CHECK(art.source("panel.caste") == ArtSource::dos);
    CHECK(art.source("info.anatomy") == ArtSource::dos);
    CHECK(art.source("info.mouth") == ArtSource::native);
    CHECK(art.source("card.AntAnatomy") == ArtSource::dos);
    CHECK(art.source("card.Mouth") == ArtSource::native);
    for (auto name : {"menu.worker.five", "button.history.redFood", "assign.center"}) {
        const auto& pair = art.at(name);
        for (std::size_t i = 0; i < pair[0].pixels.size(); ++i) {
            auto up = pair[0].pixels[i], down = pair[1].pixels[i];
            CHECK(up.r + down.r == 255 && up.g + down.g == 255 && up.b + down.b == 255 && up.a == down.a);
        }
    }
    std::map<std::string, std::size_t> counts;
    for (const auto& e : table) {
        CHECK(art.source(e.name) == e.policy);
        const auto& frames = art.at(e.name);
        for (int j = 0; j < e.count; ++j) {
            const auto& frame = frames.at(counts[e.name]++);
            CHECK(frame.width == e.width);
            CHECK(frame.height == e.height);
            CHECK(frame.pixels.size() == static_cast<std::size_t>(e.width * e.height));
            CHECK(frame.invert.empty() || frame.invert.size() == frame.pixels.size());
        }
    }
    CHECK(art.entries().size() == counts.size());
    for (const auto& [key, count] : counts) CHECK(art.at(key).size() == count);
    CHECK_THROWS(art.at("unknown"), Error);
    CHECK_THROWS(art.illustration(-1), Error);
    CHECK_THROWS(art.help("bm99"), Error);
    CHECK_THROWS(art.card(126), Error);

    CHECK(art.at("actor.map.mower")[0].height == 103);
    CHECK(art.at("palette.world").front().pixels.size() == 16);
    CHECK(art.at("assign.center").front().dy == 143);
    CHECK(art.at("button.bookmark.7").size() == 4);
    CHECK(art.at("button.view.surface")[0].pixels != art.at("button.view.surface")[1].pixels);
    const auto& dog = art.at("actor.yard.dog.run.east");
    CHECK(dog[1].pixels == dog[3].pixels);
    CHECK(dog[2].dx == 1 && dog[2].dy == 1);
    CHECK(art.at("overlay.antlion")[1].dy == 52);
    CHECK(art.at("plate.caste.soldiers")[0].dx == 148);
    CHECK(&art.illustration(17005) == &art.at("lesson.yard"));
    CHECK(&art.illustration(17010) == &art.at("lesson.population"));
    CHECK(&art.illustration(17014) == &art.at("lesson.foodKey"));
    const auto& key = art.illustration(17014).front();
    const auto& inks = art.at("palette.world").front().pixels;
    CHECK(key.pixels.at(8 * std::size_t(key.width) + 2) == inks.at(1));
    CHECK(key.pixels.at(124) == inks.at(9));
    CHECK(key.pixels.at(0) == inks.at(11));
    CHECK(&art.help("bm63") == &art.at("help.menu.worker"));
    CHECK(art.font("font.large").first == 32);
    CHECK(art.font("font.game.1").glyphs.size() == 257);
    const auto& cursor = art.at("cursor.inspect").front();
    CHECK(cursor.dx == -12 && cursor.dy == -10);
    CHECK(std::ranges::count(cursor.invert, 1) > 0);
    for (int n = 127; n <= 179; ++n) CHECK(art.card(n).width == 320);
    const auto& jaws = art.illustration(212).front();
    const auto& mouth = art.card(160);
    for (int y = 0; y < jaws.height; ++y)
        for (int x = 0; x < jaws.width; ++x)
            CHECK(mouth.pixels.at(static_cast<unsigned>((8 + y) * 320 + 136 + x)) ==
                  jaws.pixels.at(static_cast<unsigned>(y * jaws.width + x)));
    return simant_test::result();
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
