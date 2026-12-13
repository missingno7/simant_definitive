#include "reader.hpp"

#include <array>
#include <fstream>
#include <iterator>
#include <limits>
#include <tuple>
#include <utility>

namespace simant::resources {
namespace fs = std::filesystem;
using detail::Reader;
using detail::load;

Error::Error(const fs::path& path, const std::optional<Key>& identity, const std::string& reason)
    : std::runtime_error(path.string() + (identity ? " kind " + std::to_string(identity->kind)
          + " id " + std::to_string(identity->id) : "") + ": expected " + reason),
      file(path), key(identity), expected(reason) {}

// docs/formats.md, LZSS. One call expands the entire logical stream, including
// matches spanning scanlines. Fresh DOS storage has a zero tail. No shipped
// stream depends on any previous call's retained 18 bytes.
Bytes detail::lzss(Reader input, Word length) {
    std::array<Byte, 4096> ring{};
    std::size_t write = 4078;
    std::fill_n(ring.begin(), write, Byte{0x20});
    Bytes result;
    result.reserve(length);
    auto emit = [&](Byte value) {
        result.push_back(value);
        ring[write] = value;
        write = (write + 1) & 4095;
    };
    while (result.size() < length) {
        const Byte flags = input.byte();
        for (int bit = 0; bit < 8 && result.size() < length; ++bit) {
            if ((flags >> bit) & 1) {
                emit(input.byte());
            } else {
                const Byte a = input.byte();
                const Byte b = input.byte();
                std::size_t source = a | ((b & 0xf0u) << 4);
                const int count = (b & 15) + 3;
                for (int i = 0; i < count && result.size() < length; ++i) {
                    emit(ring[source]);
                    source = (source + 1) & 4095;
                }
            }
        }
    }
    return result;
}

Bytes detail::load(const fs::path& file) {
    std::error_code ec;
    const auto size = fs::file_size(file, ec);
    if (ec) throw Error(file, {}, "readable file (" + ec.message() + ")");
    if (size > Bytes{}.max_size() ||
        size > static_cast<std::uintmax_t>(std::numeric_limits<std::streamsize>::max()))
        throw Error(file, {}, "readable file of representable size");
    std::ifstream stream(file, std::ios::binary);
    if (!stream) throw Error(file, {}, "readable file");
    Bytes data(static_cast<std::size_t>(size));
    if (size && !stream.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(size)))
        throw Error(file, {}, "complete file");
    return data;
}

namespace {
// docs/formats.md, Resource database container, DBRecall flags before the hook.
Value recall(Reader stored, Byte flags) {
    if (stored.data.empty()) {
        // Even when DBRecall has no bytes to interpret the kind must be known.
        constexpr Byte kinds[]{0, 2, 4, 5, 6, 7, 8, 9, 10, 11, 15, 17, 18, 19, 20, 21, 22};
        stored.require(std::ranges::find(kinds, stored.key->kind) != std::end(kinds),
                       "supported resource kind");
        return Empty{};
    }
    if (!(flags & 1)) return detail::payload(stored);
    Bytes decoded;
    if (flags & 4) {
        stored.require(stored.key->kind == 2, "deferred BITMAP");
        decoded = {0xff, 0xff};
        decoded.insert(decoded.end(), stored.data.begin(), stored.data.end());
    } else {
        const Word length = stored.le();
        stored.require(length != 0, "positive LZSS output length");
        decoded = detail::lzss(stored, length);
    }
    return detail::payload({decoded, stored.file, stored.key});
}

// docs/formats.md, Resource database container. Validate physical extents
// separately from the index's logical (kind, signed id) order.
Database database(const std::string& name, Reader index, Reader data) {
    Database db;
    db.name = name;
    db.index_header = index.bytes(20);
    db.data_header = data.bytes(14);
    const auto count = Reader{db.index_header, index.file}.le();
    Reader header{db.data_header, data.file};
    header.require(header.le32() == 0x12345678, "DAT signature 0x12345678");
    header.require(header.le() == count, "DAT count matching NDX");
    index.require(index.data.size() >= 8u * count && index.data.size() % 8 == 0,
                  "complete active index and whole inactive rows");

    std::vector<std::pair<std::size_t, std::size_t>> physical;
    for (unsigned i = 0; i < count; ++i) {
        const auto offset = index.le32();
        const auto id = index.sle();
        const auto kind = index.byte();
        const auto flags = index.byte();
        index.key = Key{name, kind, id};
        if (!db.records.empty()) {
            const Key& prev = db.records.back().key;
            index.require(std::tie(prev.kind, prev.id) < std::tie(kind, id),
                          "unique index keys in ascending (kind, signed ID) order");
        }
        physical.emplace_back(offset, i);
        db.records.push_back({*index.key, flags, {}, Empty{}});
    }
    db.inactive_rows = index.rest();
    std::sort(physical.begin(), physical.end());
    const auto area_size = data.data.size();
    for (const auto& [offset, i] : physical) {
        auto& record = db.records[i];
        data.key = record.key;
        data.require(offset == area_size - data.data.size(), "contiguous DAT record offset");
        record.header = data.bytes(10);
        Reader h{record.header, data.file, record.key};
        h.require(h.le32() == 0x12345678, "record signature 0x12345678");
        h.take(2);
        record.value = recall(data.part(h.le()), record.flags);
    }
    db.tail = data.rest();
    return db;
}
} // namespace

const Record& Database::at(Byte kind, SignedWord id) const {
    const auto key = std::tie(kind, id);
    const auto it = std::lower_bound(records.begin(), records.end(), key,
        [](const Record& r, auto k) { return std::tie(r.key.kind, r.key.id) < k; });
    if (it == records.end() || std::tie(it->key.kind, it->key.id) != key)
        throw Error(name + ".NDX", Key{name, kind, id}, "active record");
    return *it;
}

Database decode_database(const std::string& name, View ndx, View dat) {
    return database(name, {ndx, name + ".NDX"}, {dat, name + ".DAT"});
}

Database read_database(const fs::path& directory, const std::string& name) {
    const auto index = directory / (name + ".NDX");
    const auto data = directory / (name + ".DAT");
    const auto ndx = load(index);
    const auto dat = load(data);
    return database(name, {ndx, index}, {dat, data});
}

Value decode(const Key& key, View data) {
    return detail::payload({data, key.database + ".DAT", key});
}

Font decode_font(View data) { return detail::font({data, "FONT"}); }
Config decode_config(View data) { return detail::config({data, "SIMANT.CFG"}); }

// gfx_planar_select_big_font (src/platform/video/planar_raster.asm).
// INT 10h, AX=1130h BH=2. The reference launch has a US 8x14 bank.
Font read_bios_font(const fs::path& directory) {
    auto path = directory / "font-8x14.bin";
    const auto reference = directory / "../portable/runtime/bios-reference/font-8x14.bin";
    if (!fs::exists(path) && fs::exists(reference)) path = reference;
    const auto bank = load(path);
    if (bank.size() != 256*14) throw Error(path, {}, "256 VGA glyphs of 14 bytes each");
    Font f{};
    f.last = 255;
    f.rect_height = 15; // Renderer uses fRectHeight - 1
    f.max_width = f.rect_width = 8;
    f.offset_widths.assign(256,8);
    for (std::size_t base = 0; base < bank.size(); base += 14) {
        Glyph glyph{8,14,{}};
        for (std::size_t y = 0; y < 14; ++y)
            for (int mask = 128; mask; mask >>= 1)
                glyph.pixels.push_back((bank[base+y] & mask) != 0);
        f.glyphs.push_back(std::move(glyph));
    }
    return f;
}

Font read_font(const fs::path& directory, unsigned number) {
    const auto file = directory / ("FONT" + std::to_string(number));
    return detail::font({load(file), file});
}

Config read_config(const fs::path& directory) {
    const auto file = directory / "SIMANT.CFG";
    return detail::config({load(file), file});
}

} // namespace simant::resources
