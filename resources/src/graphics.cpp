#include "reader.hpp"

#include <utility>

namespace simant::resources::detail {
namespace {
// docs/formats.md, Pictures (kind 2), cursor rasters (7/8), and display modes;
// HEXA tables. Each plane is a full row, leftmost pixel in the high bit.
Byte bit(View row, std::size_t x) {
    return static_cast<Byte>((row[x / 8] >> (7 - x % 8)) & 1);
}

Tile planes(Reader r, Word width, Word height, Byte depth, unsigned masks) {
    const std::size_t stride = (width + 7u) / 8;
    const auto row_size = stride * (depth + masks);
    r.require(width && height && r.data.size() == row_size * height,
              "complete planar raster with positive dimensions");
    Tile tile;
    tile.pixels.reserve(std::size_t{width} * height);
    for (unsigned y = 0; y < height; ++y) {
        const auto row = r.take(row_size);
        for (std::size_t x = 0; x < width; ++x) {
            if (masks) tile.replace.push_back(bit(row, x));
            if (masks == 2) tile.prefix.push_back(bit(row.subspan(stride), x));
            unsigned color = 0;
            for (unsigned p = 0; p < depth; ++p)
                color |= static_cast<unsigned>(bit(row.subspan((p + masks) * stride), x)) << p;
            tile.pixels.push_back(static_cast<Byte>(color));
        }
    }
    return tile;
}

Image image(Reader r, Word width, Word height, Byte depth, bool masked) {
    auto tile = planes(r, width, height, depth, masked ? 1u : 0u);
    if (masked) {
        for (std::size_t i = 0; i < tile.pixels.size(); ++i)
            if (!tile.replace[i]) tile.pixels[i] = 0xff;
    }
    return {width, height, depth, r.rest(), std::move(tile.pixels)};
}

Picture picture(Reader r) {
    Word type = r.le();
    Bytes expanded;
    if (type == 0xffff || type == 0x8000) {
        // GPutPacked's Q also equals the entire decoded extent in this corpus.
        const Word length = r.le();
        expanded = lzss(r, length);
        r.data = expanded;
        type = r.le();
    }
    const Byte depth = r.byte();
    r.require(type == 0 || type == 3, "opaque or masked picture");
    r.require(depth == 1 || depth == 4, "planar depth 1 or 4");
    auto unknown = r.bytes(5);
    const Word width = r.le();
    const Word height = r.le();
    return {type, std::move(unknown), image(r, width, height, depth, type == 3)};
}

// docs/formats.md, HEXA tables: tiles, sprites, sine and layout.
Value hexa(Reader r) {
    const auto& name = r.key->database;
    const auto id = r.key->id;
    if (name == "SHARED" && id == 1000) {
        Sine result;
        for (auto& sample : result.q15) sample = r.sbe();
        r.end();
        return result;
    }
    if (name == "SHARED" && id == 1001) {
        r.require(r.data.size() == 336, "336-byte opaque SHARED table");
        return OpaqueHexa{r.rest()};
    }
    r.require(name == "HCEGANT", "known HEXA database and ID");
    if (id == 0) {
        Layouts layouts;
        for (auto& row : layouts.terms)
            for (auto& term : row) term = r.sle();
        r.end();
        return layouts;
    }
    r.require(id == 9 || id == 10 || (id >= 13 && id <= 20), "known HCEGANT tile bank");
    const unsigned masks = id <= 10 ? 0u : (id <= 14 ? 2u : 1u);
    const auto stride = static_cast<Word>(128 + 32 * masks);
    const std::size_t count = masks ? 128 : 256;
    r.require(r.data.size() == stride * count, "complete tile bank");
    Tiles bank{stride, {}};
    bank.tiles.reserve(count);
    for (std::size_t i = 0; i < count; ++i)
        bank.tiles.push_back(planes(r.part(stride), 16, 16, 4, masks));
    return bank;
}

// docs/formats.md, HEXA tables, LoadMonoPats consumer prefixes only (unshipped).
Patterns patterns(Reader r) {
    auto header = r.bytes(2);
    const auto id = r.key->id;
    r.require((id == 10000 && header[0] == 0 && header[1] == 3) || id == 10010,
              "PATS 10000 prefix 00 03 or PATS 10010");
    const auto count = header[1] < 128 ? header[1] : 0u;
    auto inverted = r.bytes(count * 8);
    for (auto& b : inverted) b ^= 0xff;
    return {std::move(header), std::move(inverted), r.rest()};
}

// docs/formats.md, Hardware palettes (kind 15).
Palette palette(Reader r) {
    const Byte count = r.byte();
    const Byte type = r.byte();
    r.require(type <= 1, "RGB or EGA palette");
    const auto length = type ? 17u : 3u * (count ? count : 256u);
    return {count, type, r.bytes(length), r.rest()};
}
} // namespace

// docs/formats.md, External FONT1..FONT4. The table index, including the
// missing slot, is preserved even if an offset/width word is 0xffff.
Font font(Reader r) {
    Font f{r.sbe(), r.sbe(), r.sbe(), r.sbe(), r.sbe(), r.sbe(), r.sbe(),
           r.sbe(), r.sbe(), r.sbe(), r.sbe(), r.sbe(), r.sbe(), {}, {}, {}, {}, {}};
    r.require(f.last >= f.first && f.row_words > 0 && f.rect_height > 0, "valid font dimensions");
    const auto count = static_cast<std::size_t>(f.last - f.first + 3);
    const auto stride = static_cast<std::size_t>(f.row_words) * 2;
    const auto height = static_cast<Word>(f.rect_height - 1);
    f.image = r.bytes(stride * (height + 1u));
    for (std::size_t i = 0; i < count; ++i) {
        const Word loc = r.be();
        r.require(loc <= stride * 8 && (!i || loc >= f.locations.back()),
                  "nondecreasing glyph locations within the row");
        f.locations.push_back(loc);
    }
    for (std::size_t i = 0; i < count; ++i) f.offset_widths.push_back(r.be());
    f.tail = r.rest();
    for (std::size_t i = 1; i < count; ++i) {
        const Word left = f.locations[i - 1];
        const Word right = f.locations[i];
        Glyph g{static_cast<Word>(right - left), height, {}};
        if (g.width) {
            for (std::size_t y = 1; y <= height; ++y) {
                auto row = View(f.image).subspan(y * stride, stride);
                for (unsigned x = left; x < right; ++x) g.pixels.push_back(bit(row, x));
            }
        }
        f.glyphs.push_back(std::move(g));
    }
    return f;
}

Value graphic(Reader r) {
    const auto& k = *r.key;
    switch (k.kind) {
    case 2: return picture(r);
    case 7:
    case 8: {
        const auto w = r.le();
        const auto h = r.le();
        return Cursor{image(r, w, h, k.kind == 7 ? 1 : 4, false)};
    }
    case 9: return hexa(r);
    case 11:
        r.require(k.database == "SHARED" && k.id >= 0 && k.id <= 3, "known SHARED font");
        if (k.id >= 2) return font(r);
        r.require(!r.data.empty(), "opaque font body");
        return OpaqueFont{r.rest()};
    case 15: return palette(r);
    case 22: return patterns(r);
    default: throw Error(r.file, k, "supported resource kind");
    }
}
} // namespace simant::resources::detail
