#include "check.hpp"
#include "simant/render.hpp"

using namespace simant;
using namespace simant::render;
namespace res = resources;

int main() {
    res::Database db;
    res::Palette palette{16, 0, {}, {}};
    for (res::Byte i = 0; i < 16; ++i) palette.values.insert(palette.values.end(), {i, i, i});
    db.records.push_back({{"HCEGANT", 15, 0}, 0, {}, palette});
    const res::Font font{};
    Renderer r(db, db, font, font, font, font, font);
    std::vector<Pixel> pixels(256 * 128);
    Canvas c{256, 128, pixels};
    auto at = [&](unsigned x, unsigned y) { return pixels.at(y*256+x).r; };
    c.fill(-2, -2, 4, 4, r.colour(5));
    CHECK(at(0, 0) == 5 && at(1, 1) == 5 && at(2, 2) == 0);
    c.line(30, 1, 34, 5, r.colour(15));
    CHECK(at(30, 1) == 15 && at(31, 2) == 15 && at(34, 5) == 15 && at(35, 6) == 0);
    r.invert(c, 0, 0);
    CHECK(at(0, 0) == 10);
    std::vector<Pixel> copy(pixels.size());
    Canvas dest{256, 128, copy};
    scale(dest, c, 2, -1, 0);
    CHECK(copy.at(0) == r.colour(10) && copy.at(1) == r.colour(5));
    CHECK_THROWS(scale(c, c, 0), std::logic_error);
    CHECK_THROWS(r.colour(25), std::logic_error);
    CHECK_THROWS(Canvas(1, 1, pixels), std::logic_error);
    return simant_test::result();
}
