#include "../reference/src/session_internal.hpp"
#include "check.hpp"
#include "simant/oracle/scenario.hpp"
#include "simant/render.hpp"

#include <algorithm>
#include <cstdlib>

using namespace simant;
using namespace simant::render;
using namespace simant::scene;
namespace res = resources;

static void primitives() {
    res::Database db;
    res::Palette palette{16, 0, {}, {}};
    for (res::Byte i = 0; i < 16; ++i) palette.values.insert(palette.values.end(), {i, i, i});
    db.records.push_back({{"HCEGANT", 15, 0}, 0, {}, palette});
    const res::Font font{};
    Renderer r(db, db, font, font, font, font, font);
    std::vector<Pixel> pixels(256 * 128);
    Canvas c{256, 128, pixels};
    auto at = [&](unsigned x, unsigned y) { return pixels.at(y*256+x).r; };
    r.draw(c, {{Layer::terrain, {1, 1}, Colour{5}}, {Layer::terrain, {2, 1}, Colour{19}}},
           {Space::map});
    CHECK(at(3, 5) == 0 && at(4, 4) == 5 && at(7, 7) == 5);
    CHECK(at(8, 4) == 2 && at(9, 4) == 1 && at(9, 5) == 2);
    r.draw(c, {{Layer::cursor, {1, 1}, Outline{2, 2}}}, {Space::map});
    CHECK(at(4, 4) == 10 && at(5, 6) == 10 && at(6, 6) == 5 && at(11, 11) == 15);
    r.draw(c, {{Layer::line, {2, 0, -2, 1}, Line{2, 5, 15}}}, {Space::edit});
    CHECK(at(30, 1) == 15 && at(31, 2) == 15 && at(34, 5) == 15 && at(35, 6) == 0);
    r.draw(c, {{Layer::patch, {1, 1}, Patch{31, 19}},
               {Layer::bar, {0, 0, -1, 4}, Bar{9, 5, 35}}}, {Space::yard});
    CHECK(at(187, 77) == 3 && at(188, 77) == 15 && at(181, 83) == 3);
    CHECK(at(180, 83) == 0 && at(211, 77) == 0 && at(187, 84) == 0);
    CHECK(at(168, 66) == 3 && at(176, 70) == 3 && at(177, 70) == 0 && at(168, 71) == 0);
    r.draw(c, {{Layer::cursor, {1, 1}, Patch{-1, -1}}}, {Space::yard});
    CHECK(at(187, 77) == 12 && at(188, 77) == 0);
    CHECK_FAULT(scale(c, c, 0));
    CHECK_FAULT(r.draw(c, {{Layer::terrain, {}, Colour{25}}}, {Space::map}));
}

static void art(const oracle::Data& data, const Renderer& r) {
    const auto& art = data.graphics;
    const auto& rgb = std::get<res::Palette>(art.at(15, 0).value).values;
    auto decoded = [&](std::size_t n) { return Pixel{rgb.at(n*3), rgb.at(n*3+1), rgb.at(n*3+2)}; };
    const Pixel blank{1, 2, 3};
    std::vector<Pixel> pixels(64*64, blank), output(128*128);
    Canvas c{64, 64, pixels};
    r.draw(c, {{Layer::terrain, {1, 1}, Resource{"HCEGANT", 9, 10, 4}}}, {Space::edit});
    scale({128, 128, output}, c, 2);
    const auto& ground = std::get<res::Tiles>(art.at(9, 10).value).tiles.at(4);
    for (unsigned y = 0; y < 128; ++y)
        for (unsigned x = 0; x < 128; ++x) {
            Pixel want = blank;
            if (x >= 32 && x < 64 && y >= 32 && y < 64)
                want = decoded(ground.pixels.at((y/2-16)*16+x/2-16));
            CHECK(output[y*128+x] == want);
        }
    r.draw(c, {{Layer::life, {1, 1}, Resource{"HCEGANT", 9, 15, 16}}}, {Space::edit});
    const auto& life = std::get<res::Tiles>(art.at(9, 15).value).tiles.at(16);
    CHECK(std::count(life.replace.begin(), life.replace.end(), 1) > 0);
    CHECK(std::count(life.replace.begin(), life.replace.end(), 0) > 0);
    for (unsigned i = 0; i < 256; ++i)
        CHECK(pixels[(16+i/16)*64+16+i%16] ==
              decoded(life.replace[i] ? life.pixels[i] : ground.pixels[i]));

    const auto& pic = std::get<res::Picture>(art.at(2, 1000).value).image;
    c.fill(0, 0, 64, 64, blank);
    r.draw(c, {{Layer::actor, {1, 0, -3, 2}, Resource{"HCEGANT", 2, 1000}}}, {Space::edit});
    CHECK(std::count(pic.pixels.begin(), pic.pixels.end(), 255) > 0);
    for (unsigned i = 0; i < pic.pixels.size(); ++i)
        CHECK(pixels[(2+i/pic.width)*64+13+i%pic.width] ==
              (pic.pixels[i] == 255 ? blank : decoded(pic.pixels[i])));
}

static void messages(const oracle::Data& data, const res::Font& font, const Renderer& r) {
    const auto& bytes = std::get<res::Strings>(data.shared.at(4, 1010).value).strings.front();
    int w = 0;
    for (auto ch : bytes) w += (font.offset_widths.at(ch) & 255) + (font.kern_max < 0);
    CHECK(w == r.width(std::string(bytes.begin(), bytes.end())));
    CHECK(r.height() == font.rect_height - 1);
    const Pixel blank{2, 3, 4};
    std::vector<Pixel> pixels(256*128, blank);
    Canvas c{256, 128, pixels};
    r.draw(c, {{Layer::ribbon, {8, 0, 0, 4}, Resource{"SHARED", 4, 1010}}}, {Space::edit});
    const auto& row = std::get<res::WindowColors>(data.graphics.at(0, 129).value).rows.at(3);
    const auto& glyph = font.glyphs.at(bytes.front());
    const unsigned left = static_cast<unsigned>((256-w)/2);
    CHECK(pixels[4*256+left-1] == blank);
    for (unsigned i = 0; i < glyph.pixels.size(); ++i)
        CHECK(pixels[(4+i/glyph.width)*256+left+i%glyph.width] ==
              r.colour(row[glyph.pixels[i] ? 0u : 2u]));
    r.draw(c, {{Layer::balloon, {1, 5}, Resource{"SHARED", 4, 1220}}}, {Space::edit});
    const unsigned top = 80-4-15-2*static_cast<unsigned>(r.height());
    CHECK(pixels[(top+4)*256+24] == r.colour(15));
    CHECK(pixels[(top+6)*256+24] == r.colour(0));
    CHECK(pixels[(top+4)*256+23] == blank);
}

int main(int argc, char**) {
    if (argc == 1) {
        primitives();
        return simant_test::result();
    }
    const auto* assets = std::getenv("SIMANT_ASSETS");
    if (!assets || !*assets) return 77;
    const oracle::Data data(assets);
    const auto font = res::read_font(assets, 1);
    const auto font2 = res::read_font(assets, 2);
    const auto font3 = res::read_font(assets, 3);
    const auto font4 = res::read_font(assets, 4);
    const auto bios = res::read_bios_font(assets);
    const Renderer r(data.graphics, data.shared, font, font2, font3, font4, bios);
    art(data, r);
    messages(data, font, r);
    Game g;
    data.prepare(g);
    SessionSeeds seeds{12345, 305419896, {}};
    seeds.startup_ticks[0] = 2;
    seeds.startup_ticks[1] = 3;
    seeds.startup_ticks[2] = 4;
    start_quick(g, seeds);
    for (i16 plane = 1; plane <= 3; ++plane) {
        apply_command(g, {Command::Kind::plane, plane});
        const Rect cells{g.view.origin[0], g.view.origin[1], g.view.columns, g.view.rows};
        const int w = 16*cells.columns.raw(), h = 16*cells.rows.raw();
        const Placement pos{Space::edit, -16*cells.x.raw(), -16*cells.y.raw()};
        std::vector<Pixel> a(static_cast<std::size_t>(w*h)), b(a.size(), Pixel{1,2,3});
        r.draw({w,h,a}, edit(g, plane, cells), pos);
        r.draw({w,h,b}, edit(g, plane, cells), pos);
        CHECK(a == b);
    }
    return simant_test::result();
}
