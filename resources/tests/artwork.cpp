#include <simant/artwork.hpp>
#include "../../tests/check.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>

namespace {
using namespace simant::resources;

struct Expectation {
    const char* name;
    char source;
    int id, window, object, inverted, width, height, count, dx, dy, key;
};
constexpr Expectation table[] = {
#include "art_table.inc"
};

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
    std::map<std::string, std::size_t> counts;
    for (const auto& e : table) {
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
