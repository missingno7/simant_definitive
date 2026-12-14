#include <simant/winhelp.hpp>

#include "windows_art.hpp"

#include <charconv>
#include <map>
#include <set>
#include <utility>

namespace simant::resources {
namespace {
using detail::Reader;
using Offset = std::uint32_t;

// WinHelp 3.0 (HC30). See docs/content.md and the reconstruction's
// evidence/semantic/content/winhelp.py for the container and phrase coding.
Reader stream(Reader file, Offset offset) {
    auto r = file.from(offset);
    const auto reserved = r.le32();
    const auto used = r.le32();
    r.byte(); // flags
    r.require(reserved >= 9 && reserved - 9 <= r.data.size() && used <= reserved - 9,
              "WinHelp stream within its allocation");
    return r.part(used);
}

// Leaf zero begins the doubly linked list. Internal pages and unused page
// tails do not contain entries.
void entries(Reader tree, auto visit) {
    tree.require(tree.le() == 0x293b, "WinHelp B-tree signature");
    tree.le();
    const auto size = tree.le();
    tree.take(24);
    const auto pages = tree.le();
    tree.le();
    auto remaining = tree.le32();
    tree.require(size >= 8 && tree.data.size() == std::size_t{pages} * size, "B-tree extent");
    Word previous = 0xffff;
    Word page = 0;
    while (page != 0xffff) {
        tree.require(page < pages, "B-tree leaf page");
        auto header = tree.from(std::size_t{page} * size);
        const auto free = header.le();
        const auto count = header.le();
        tree.require(header.le() == previous && free <= size - 8 && count && count <= remaining,
                     "B-tree leaf header and backlink");
        previous = page;
        page = header.le();
        auto leaf = header.part(size - 8u - free);
        for (unsigned i = 0; i < count; ++i) visit(leaf);
        leaf.end();
        remaining -= count;
    }
    tree.require(!remaining, "complete B-tree leaf chain");
}

struct Directory {
    Reader file;
    std::map<std::string, Reader> streams;

    explicit Directory(Reader data) : file(data) {
        data.require(data.le32() == 0x35f3f, "WinHelp signature");
        const auto root = data.le32();
        data.le32();
        data.require(data.le32() == file.data.size(), "WinHelp file length");
        entries(stream(file, root), [&](Reader& leaf) {
            const auto bytes = leaf.cstring();
            std::string name(bytes.begin(), bytes.end());
            auto contents = stream(file, leaf.le32());
            leaf.require(streams.emplace(name, contents).second, "unique WinHelp stream name");
        });
        auto system = get("|SYSTEM");
        system.require(system.le() == 0x036c && system.le() == 15 && system.le() == 1,
                       "WinHelp 3.0 |SYSTEM header");
    }

    Reader get(const std::string& name) const {
        auto it = streams.find(name);
        if (it == streams.end() || it->second.data.empty())
            throw Error(file.file, {}, "WinHelp stream " + name);
        return it->second;
    }
};

std::string utf8(Reader input) {
    // Windows-1252 differs from Latin-1 in the C1 range. Zero marks an
    // undefined byte. Formatting instructions are never part of a string.
    constexpr Word c1[] = {
        0x20ac,0,0x201a,0x0192,0x201e,0x2026,0x2020,0x2021,
        0x02c6,0x2030,0x0160,0x2039,0x0152,0,0x017d,0,
        0,0x2018,0x2019,0x201c,0x201d,0x2022,0x2013,0x2014,
        0x02dc,0x2122,0x0161,0x203a,0x0153,0,0x017e,0x0178
    };
    std::string out;
    for (Byte b : input.data) {
        const unsigned c = b >= 0x80 && b < 0xa0 ? c1[b - 0x80] : b;
        input.require(c >= 32 && c != 127, "printable Windows-1252 text");
        if (c < 128) {
            out += static_cast<char>(c);
        } else {
            if (c >= 0x800) {
                out += static_cast<char>(0xe0 | (c >> 12));
                out += static_cast<char>(0x80 | ((c >> 6) & 63));
            } else {
                out += static_cast<char>(0xc0 | (c >> 6));
            }
            out += static_cast<char>(0x80 | (c & 63));
        }
    }
    return out;
}

std::vector<View> phrases(Reader table) {
    const auto count = table.le();
    table.require(table.le() == 256, "WinHelp phrase base");
    const auto size = table.data.size();
    auto offsets = table.part(2u * (count + 1u));
    auto start = offsets.le();
    table.require(start == 2u * (count + 1u), "first phrase offset");
    std::vector<View> result;
    for (unsigned i = 0; i < count; ++i) {
        const auto end = offsets.le();
        table.require(end > start && end <= size, "ascending phrase offsets within |Phrases");
        result.push_back(table.take(end - std::size_t{start}));
        start = end;
    }
    table.end();
    return result;
}

Bytes expand(Reader text, Offset length, const std::vector<View>& dictionary) {
    if (text.data.size() == length) return text.rest();
    text.require(text.data.size() < length, "compressed WinHelp text length");
    Bytes out;
    while (!text.data.empty()) {
        const auto b = text.byte();
        if (b >= 1 && b <= 15) {
            const auto code = (b - 1u) * 256 + text.byte();
            text.require(code / 2 < dictionary.size(), "valid phrase reference");
            auto phrase = dictionary[code / 2];
            out.insert(out.end(), phrase.begin(), phrase.end());
            if (code & 1) out.push_back(' ');
        } else {
            out.push_back(b);
        }
        text.require(out.size() <= length, "WinHelp expansion within declared length");
    }
    text.require(out.size() == length, "complete WinHelp phrase expansion");
    return out;
}

// Title offsets, numeric contexts and topic numbers are different namespaces.
// Use the title tree's order as a dense index for both forward and back links.
struct Index {
    Reader numbers;
    std::map<Offset, std::size_t> offsets;
    std::vector<Bytes> titles;

    explicit Index(const Directory& dir) : numbers(dir.get("|TOMAP")) {
        numbers.require(numbers.data.size() % 4 == 0, "whole |TOMAP offsets");
        entries(dir.get("|TTLBTREE"), [&](Reader& leaf) {
            auto offset = leaf.le32();
            leaf.require(offsets.emplace(offset, titles.size()).second, "unique title offset");
            titles.push_back(leaf.cstring());
        });
    }

    std::size_t at(Offset offset) const {
        auto it = offsets.find(offset);
        numbers.require(it != offsets.end(), "target offset with a titled topic");
        return it->second;
    }

    std::size_t target(Offset number) const {
        numbers.require(number < numbers.data.size() / 4, "topic number in |TOMAP");
        return at(numbers.from(std::size_t{number} * 4).le32());
    }

    std::optional<std::size_t> browse(Offset number) const {
        if (number == 0xffffffff || number == 0xffff) return {};
        return target(number);
    }
};

void metadata(const Directory& dir, const Index& index, std::vector<HelpTopic>& topics) {
    auto mapping = dir.get("|CTXOMAP");
    std::set<Offset> contexts;
    for (unsigned n = mapping.le(); n; --n) {
        const auto context = mapping.le32();
        auto& topic = topics[index.at(mapping.le32())];
        mapping.require(contexts.insert(context).second && context == topic.id,
                        "unique numeric context matching title ID");
        topic.contexts.push_back(context);
    }
    mapping.end();

    const auto data = dir.get("|KWDATA");
    std::set<Offset> used;
    entries(dir.get("|KWBTREE"), [&](Reader& leaf) {
        const auto bytes = leaf.cstring();
        const auto keyword = utf8({bytes, leaf.file});
        const auto count = leaf.le();
        auto start = leaf.le32();
        leaf.require(!keyword.empty() && count && start % 4 == 0, "keyword and aligned references");
        auto refs = data.from(start);
        for (unsigned i = 0; i < count; ++i, start += 4) {
            refs.require(used.insert(start).second, "non-overlapping keyword references");
            topics[index.at(refs.le32())].keywords.push_back(keyword);
        }
    });
    data.require(used.size() * 4 == data.data.size(), "complete |KWDATA coverage");
}

std::vector<bool> font_weights(Reader fonts) {
    const auto faces = fonts.le();
    const auto count = fonts.le();
    const auto names = fonts.le();
    const auto offset = fonts.le();
    fonts.require(names == 8 && offset == names + 20u * faces, "WinHelp font name table");
    auto descriptors = fonts.from(offset - 8u);
    fonts.require(descriptors.data.size() == 11u * count,
                  "WinHelp 3.0 font descriptors");
    std::vector<bool> bold;
    for (unsigned i = 0; i < count; ++i) {
        const auto flags = descriptors.byte();
        descriptors.take(2);
        fonts.require(flags <= 1 && descriptors.le() < faces, "regular or bold WinHelp font");
        bold.push_back(flags == 1);
        descriptors.take(6);
    }
    return bold;
}

void body(Reader format, Reader text, const Directory& dir, const Index& index,
          const std::vector<bool>& fonts, HelpTopic& topic) {
    // The short form of the biased length counts bytes after the length.
    const auto length = format.le();
    format.require(length == 0x8000 + 2 * format.data.size() && format.le32() == 0x08ca8000,
                   "WinHelp display record header");
    const auto flags = format.le();
    format.require(flags == 0 || flags == 0x0800, "plain or centred paragraph format");

    HelpParagraph paragraph;
    std::optional<HelpLink> link;
    bool bold = false;
    bool linked_run = false;
    auto emit = [&](HelpRun::Kind kind, std::string value) {
        paragraph.push_back({kind, std::move(value), bold, link});
        if (link) linked_run = true;
    };
    for (;;) {
        // Each NUL in expanded text consumes one command, even when the
        // text between consecutive commands is empty.
        const auto bytes = text.cstring();
        if (!bytes.empty()) emit(HelpRun::Kind::text, utf8({bytes, text.file}));
        const auto op = format.byte();
        switch (op) {
        case 0x80: {
            auto font = format.le();
            format.require(font < fonts.size(), "font index in |FONT");
            bold = fonts[font];
            break;
        }
        case 0x82:
            format.require(!link, "closed link before paragraph end");
            topic.paragraphs.push_back(std::move(paragraph));
            paragraph.clear();
            break;
        case 0x83:
            emit(HelpRun::Kind::tab, {});
            break;
        case 0x86: case 0x87: {
            format.require(format.byte() == 3 && format.le() == 0x8008 && format.le() == 0,
                           "four-byte WinHelp picture reference");
            auto name = "bm" + std::to_string(format.le());
            dir.get(name);
            emit(HelpRun::Kind::picture, name);
            break;
        }
        case 0x89:
            format.require(link && linked_run, "open link with content");
            link.reset();
            break;
        case 0xe0: case 0xe1:
            format.require(!link, "non-nested WinHelp link");
            link = HelpLink{index.target(format.le32()), op == 0xe0};
            linked_run = false;
            break;
        case 0xff:
            format.require(!link && paragraph.empty(), "complete WinHelp paragraph");
            format.end();
            text.end();
            return;
        default:
            throw Error(format.file, {}, "supported WinHelp formatting command, found " +
                        std::to_string(op));
        }
    }
}

HelpTopic heading(Reader format, Reader text, const Index& index) {
    HelpTopic topic{};
    topic.title = utf8(text);
    const auto marker = topic.title.rfind(" (id=0x");
    text.require(marker != std::string::npos && marker > 0 && topic.title.back() == ')',
                 "title with hexadecimal identifier");
    const char* end = topic.title.data() + topic.title.size() - 1;
    const auto parsed = std::from_chars(topic.title.data() + marker + 7, end, topic.id, 16);
    text.require(parsed.ec == std::errc{} && parsed.ptr == end, "hexadecimal title identifier");
    topic.title.resize(marker);
    topic.previous = index.browse(format.le32());
    topic.next = index.browse(format.le32());
    format.end();
    return topic;
}

std::vector<HelpTopic> winhelp(Reader file) {
    const Directory dir(file);
    const Index index(dir);
    const auto dictionary = phrases(dir.get("|Phrases"));
    const auto fonts = font_weights(dir.get("|FONT"));
    auto data = dir.get("|TOPIC");
    std::vector<HelpTopic> topics;
    std::set<Offset> ids;
    constexpr unsigned block = 2048, header = 12;
    Offset position = header, previous = 0;
    data.take(header);
    bool titled = false;
    while (!data.data.empty()) {
        // HC30 links count physical distances, including padding and block
        // headers. The record size counts only the bytes of this record.
        auto r = data;
        const auto size = r.le32();
        const auto length = r.le32();
        const auto back = r.le32();
        const auto step = r.le32();
        const auto skip = r.le32();
        const auto kind = r.byte();
        const auto room = block - position % block;
        r.require(back == previous && room >= 21 && 21 <= skip && skip <= size && size <= step,
                  "WinHelp record links and text offset");
        auto physical = data.part(step);
        auto bytes = physical.bytes(std::min(room, size));
        if (size > room) {
            physical.take(header);
            r.require(size - room <= block - header, "record spanning at most two topic blocks");
            auto tail = physical.take(size - room);
            bytes.insert(bytes.end(), tail.begin(), tail.end());
        } else if (size != step) {
            r.require(step == room + header && room - size < 24, "padding before topic block");
            physical.take(step - size);
        }
        physical.end();
        Reader record{bytes, file.file};
        record.take(21);
        auto format = record.part(skip - 21);
        const auto expanded = expand(record, length, dictionary);
        Reader text{expanded, file.file};
        if (kind == 2) {
            r.require(format.data.size() == 12, "WinHelp 3.0 topic header");
            format.le32(); // topic span, navigation uses the record links
            titled = !expanded.empty();
            if (titled) {
                const auto i = index.at(position);
                r.require(i == topics.size() && index.titles[i] == expanded,
                          "topic title in |TTLBTREE order");
                topics.push_back(heading(format, text, index));
                r.require(ids.insert(topics.back().id).second, "unique title identifier");
            }
        } else {
            r.require(kind == 1 && titled, "display record following a titled topic");
            body(format, text, dir, index, fonts, topics.back());
        }
        position += step;
        previous = step;
    }
    file.require(topics.size() == index.titles.size(), "all |TTLBTREE titles in |TOPIC");
    for (std::size_t i = 0; i < topics.size(); ++i) {
        const auto& topic = topics[i];
        file.require(!topic.paragraphs.empty(), "body for each WinHelp topic");
        if (topic.next) file.require(topics[*topic.next].previous == i, "browse backlink");
        if (topic.previous) file.require(topics[*topic.previous].next == i, "browse forward link");
    }
    metadata(dir, index, topics);
    return topics;
}
} // namespace

std::map<int, ArtFrame> detail::help_images(const std::filesystem::path& dir) {
    auto raw = detail::load(dir / "SIMANT.HLP");
    Directory directory({raw, dir / "SIMANT.HLP"});
    std::map<int, ArtFrame> pictures;
    for (auto [key, s] : directory.streams)
        if (key.starts_with("bm")) {
            int id = std::stoi(key.substr(2));
            s.key = Key{"SIMANT.HLP", 6, short(id)};
            s.require(s.le() == 0x706c && s.le() == 1 && s.le32() == 8, "one SHG bitmap");
            s.require(s.le() == 0x106 && s.le32() == 0x00c000c0 && s.le() == 0x802, "RLE4 96 dpi");
            const unsigned w = s.le() / 2, h = s.le() / 2;
            s.require(s.le32() == 32, "16 colour table");
            const unsigned bytes = s.le() / 2;
            s.require(s.le() == 0 && s.le32() == 92 && s.le32() == 0, "DIB offset");
            std::array<Rgba, 16> colours{};
            for (auto &p : colours) {
                auto b = s.byte(), g = s.byte(), r = s.byte();
                s.byte();
                p = {r, g, b};
            }
            Bytes data;
            auto rle = s.part(bytes);
            while (!rle.data.empty()) {
                unsigned n = rle.byte();
                if (n & 128) {
                    auto src = rle.take(n & 127);
                    data.insert(data.end(), src.begin(), src.end());
                } else
                    data.insert(data.end(), n, rle.byte());
            }
            const unsigned stride = (w + 7u) / 8 * 4;
            s.require(w && h && data.size() == h * stride, "SHG scanlines");
            auto& image = pictures[id];
            image.width = static_cast<int>(w);
            image.height = static_cast<int>(h);
            for (unsigned y = h; y > 0; --y)
                for (unsigned x = 0; x < w; ++x)
                    image.pixels.push_back(colours[(data[(y-1)*stride+x/2] >> (x%2 ? 0 : 4)) & 15]);
        }
    return pictures;
}

std::vector<HelpTopic> read_winhelp(const std::filesystem::path& windows_directory) {
    const auto file = windows_directory / "SIMANT.HLP";
    const auto data = detail::load(file);
    return winhelp({data, file});
}

std::vector<HelpTopic> decode_winhelp(View data) {
    return winhelp({data, "SIMANT.HLP"});
}

} // namespace simant::resources
