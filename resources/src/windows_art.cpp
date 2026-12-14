#include <simant/windows_content.hpp>
#include "windows_art.hpp"

namespace simant::resources::detail {
// Win16 rgb[16] table for packed DIBs.
Inks windows_palette() {
    Inks inks;
    for (unsigned index = 0; index < inks.size(); ++index) {
        auto channel = [index](unsigned bit) -> Byte {
            if (index == 8) return 192;
            if (!(index & bit)) return 0;
            return index > 8 ? 255 : 128;
        };
        inks[index] = {channel(1), channel(2), channel(4)};
    }
    return inks;
}

namespace {
// Read the numeric resources directly. No module loading or extracted .CUR/.ICO files.
void resources_in(const std::filesystem::path& path, auto visit) {
    const auto data = load(path);
    Reader file{data, path};
    auto ne = file.from(file.from(60).le32());
    ne.from(0).tag("NE");
    auto table = ne.from(ne.from(36).le());
    const unsigned shift = table.le();
    table.require(shift < 16, "NE alignment");
    while (auto kind = table.le()) {
        auto count = table.le();
        table.take(4);
        for (int i = 0; i < count; ++i) {
            auto record = table.part(12);
            const auto offset = std::size_t{record.le()} << shift;
            const auto length = std::size_t{record.le()} << shift;
            record.take(2);
            const auto id = record.le();
            if ((kind & id & 0x8000) != 0) visit(kind & 32767, id & 32767, file.from(offset).part(length));
        }
    }
}
} // namespace

std::vector<WindowsRecord> windows_records(const std::filesystem::path& dir, const std::string& name) {
    auto index = load(dir / (name + ".NDX")), data = load(dir / (name + ".DAT"));
    Reader ndx{index, dir / (name + ".NDX")};
    int count = ndx.le();
    ndx.take(18);
    std::vector<WindowsRecord> records;
    while (count--) {
        auto offset = ndx.le32();
        auto id = ndx.sle();
        auto kind = ndx.byte(), flags = ndx.byte();
        Reader src{data, dir / (name + ".DAT"), Key{name, kind, id}};
        auto record = src.from(std::size_t{offset} + 20);
        auto size = record.le();
        record.take(2);
        record = record.part(size);
        Bytes body;
        if (size && (flags & 1)) {
            auto length = record.le();
            body = lzss(record, length);
        } else
            body = record.rest();

        records.push_back({*src.key, std::move(body)});
    }
    return records;
}

ArtFrame windows_picture(Reader image, bool mono, const Inks& inks) {
    Bytes expanded;
    if (image.from(0).le() == 0xffff) {
        image.take(2);
        auto length = image.le();
        expanded = lzss(image, length);
        image.data = expanded;
    }
    const auto type = image.from(0).le();
    const auto depth = image.from(2).byte();
    ArtFrame result;
    if (depth != 132) {
        if (mono && !depth) {
            expanded = image.rest();
            expanded.at(2) = 1;
            image.data = expanded;
        }
        auto im = std::get<Picture>(graphic(image)).image;
        result.width = im.width;
        result.height = im.height;
        for (auto ink : im.pixels) {
            if (ink == 255)
                result.pixels.push_back({0, 0, 0, 0});
            else if (im.depth == 1)
                result.pixels.push_back(inks[(ink != 0) == mono ? 15 : 0]);
            else
                result.pixels.push_back(inks.at(ink));
        }
        return result;
    }

    image.take(8);
    const unsigned w = image.le(), h = image.le();
    const unsigned stride = (w + 7) / 8 * 4;
    image.require(w && h && image.data.size() == std::size_t{h} * stride, "packed DIB scanlines");
    result.width = static_cast<int>(w);
    result.height = static_cast<int>(h);
    for (unsigned y = h; y > 0; --y)
        for (unsigned x = 0; x < w; ++x) {
            unsigned n = (image.data[(y - 1) * stride + x / 2] >> (x % 2 ? 0 : 4)) & 15;
            result.pixels.push_back(type == 3 && n == 13 ? Rgba{0, 0, 0, 0} : inks[n]);
        }
    return result;
}

std::map<int, ArtFrame> shell_images(const std::filesystem::path& directory) {
    std::map<int, ArtFrame> images;
    resources_in(directory / "SIMANTW.EXE", [&](int kind, int id, Reader r) {
        if (kind != 1 && kind != 3) return;
        auto& frame = images[id - 1];
        if (kind == 1) {
            frame.dx = -r.le();
            frame.dy = -r.le();
        }
        r.require(r.le32() == 40 && r.le32() == 32 && r.le32() == 64 && r.le() == 1, "32-square icon");
        const unsigned depth = r.le();
        r.require(depth == 1 || depth == 4, "indexed icon");
        r.take(24);
        std::array<Rgba, 16> palette{};
        for (unsigned i = 0; i < 1u << depth; ++i) {
            Byte b = r.byte(), g = r.byte(), red = r.byte();
            r.byte();
            palette[i] = {red, g, b};
        }
        const auto bits = r.take(128 * depth), mask = r.take(128);
        frame.width = frame.height = 32;
        frame.pixels.resize(1024, {0, 0, 0, 0});
        for (unsigned j = 0; j < 1024; ++j) {
            const unsigned last = (1u << depth) - 1;
            const unsigned ink = (bits[j * depth / 8] >> (8 - depth - j * depth % 8)) & last;
            const auto dest = (31 - j / 32) * 32 + j % 32;
            if (!(mask[j / 8] & (128 >> (j % 8))))
                frame.pixels[dest] = palette[ink];
            else if (ink) {
                r.require(ink == last, "inverting XOR pixel");
                frame.invert.resize(1024);
                frame.invert[dest] = 1;
            }
        }
    });
    return images;
}

std::map<int, Font> fixed_fonts(const std::filesystem::path& directory) {
    std::map<int, Font> fonts;
    resources_in(directory / "FONTRES.FON", [&](int kind, int id, Reader f) {
        if (kind != 8) return;
        auto h = f.from(88).le();
        f.require(f.from(0).le() == 0x200 && f.from(86).le() == 8 && f.from(95).byte() == 32 &&
                      f.from(96).byte() == 255 && h && h <= 16,
                  "fixed Windows font");
        auto& font = fonts[id];
        font.first = 32;
        font.last = 255;
        font.max_width = font.rect_width = 8;
        font.rect_height = static_cast<SignedWord>(h + 1);
        for (unsigned c = 32; c < 256; ++c) {
            auto p = f.from(118 + 4 * (c - 32));
            f.require(p.le() == 8, "eight pixel glyph");
            Glyph g{8, h, {}};
            auto rows = f.from(p.le());
            for (auto row : rows.take(h))
                for (int x = 7; x >= 0; --x) g.pixels.push_back((row >> x) & 1);
            font.glyphs.push_back(std::move(g));
            font.offset_widths.push_back(8);
        }
    });
    return fonts;
}

} // namespace simant::resources::detail

namespace simant::resources {

// ShowIntro, CustomerIDDialog and DecodeString. Read the installed data
// segment as bytes only. Never persist the registration or log its contents.
Registration read_registration(const std::filesystem::path &path) {
    auto file = path / "SIMANTW.EXE";
    auto bytes = detail::load(file);
    detail::Reader exe{bytes, file};
    const auto header = exe.from(exe.from(60).le32());
    header.from(0).tag("NE");
    auto alignment = header.from(50).le();
    header.require(alignment <= 16, "NE segment alignment");
    auto segment = header.from(header.from(34).le() + 7 * 8);
    std::size_t offset = std::size_t(segment.le()) << alignment;
    auto name = exe.from(offset).part(segment.le()).from(0x8b3e).take(46);
    std::string customer, number(8, '\0');
    for (auto v : name) {
        if (!v)
            break;
        customer += char((v << 4) | (v >> 4));
    }
    for (int i = 0; i < 256; ++i) {
        auto &c = number[std::size_t(i % 8)];
        c = char((c + std::int8_t(name[std::size_t(i % 30)]) + i) % 10 + '0');
    }
    return {customer, number};
}

WindowsContent read_windows_content(const std::filesystem::path& path) {
    WindowsContent out;
    for (const auto& [key, body] : detail::windows_records(path, "SHARED")) {
        const auto id = key.id;
        const auto kind = key.kind;
        if ((kind == 10 && (id == 802 || id == 865)) || (kind == 19 && id == 163)) {
            auto value = decode(key, body);
            out.cards[id] = kind == 19 ? std::get<CardTitle>(value).text : std::get<Text>(value).text;
        } else if (kind == 6 && id == 0) {
            out.menus = std::get<Menu>(decode(key, body));
        } else if (kind == 4 && (id == 1700 || id == 1800 || id == 1010 || (id >= 10000 && id <= 11112))) {
            out.dialogs[id] = std::get<Strings>(decode(key, body));
        } else if (kind == 10 && (id == 131 || id == 132)) {
            auto row = body;
            if (!row.empty() && row.back() == 0) row.pop_back();
            out.dialogs[id].strings.push_back(std::move(row));
        }
    }
    for (const auto& [key, body] : detail::windows_records(path, "WINGANT")) {
        if (key.kind == 0 && (key.id == 34 || key.id == 35)) {
            out.ribbons.at(std::size_t(key.id - 34)) = std::get<Window>(decode({"HCEGANT", 0, key.id}, body));
        } else if (key.kind == 9 && key.id == 8) {
            // win_LoadAllWindows: colour desktop taller than 480, WINGANT/9/8.
            // win_Recalc resolves the right and bottom relative to the origin.
            constexpr std::size_t children[] = {0, 1, 18, 19, 21, 5};
            detail::Reader rec{body, path / "WINGANT.DAT", key};
            for (std::size_t j = 0; j < out.children.size(); ++j) {
                auto entry = rec.from(children[j] * 8);
                out.children[j] = {entry.sle(), entry.sle(), entry.sle(), entry.sle()};
                entry.require(out.children[j][2] > 0 && out.children[j][3] > 0, "positive child size");
            }
        }
    }
    if (out.children[0][2] <= 0) throw std::runtime_error("Missing WINGANT/9/8 offsets");
    if (out.menus.titles.strings.size() != 5 || out.menus.items.size() != 5)
        throw std::runtime_error("Missing or incomplete Windows SHARED/6/0 menu");
    if (out.dialogs[1010].strings.size() != 27)
        throw std::runtime_error("Missing or incomplete Windows SHARED/4/1010 prompts");
    for (std::size_t j = 0; j < out.ribbons.size(); ++j)
        if (out.ribbons[j].objects.empty())
            throw std::runtime_error("Missing WINGANT/0/" + std::to_string(34 + j));
    return out;
}

} // namespace simant::resources
