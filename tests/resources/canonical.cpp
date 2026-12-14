#include "canonical.hpp"
#include <simant/resources.hpp>

#include <utility>

namespace simant::resources {
namespace {
// Manifest encoding, shared with tools/resource_manifest.py. No host padding,
// variant tag or container metadata. All words are LE, preserving signed bits.
// Variable counts and lengths are u16 except MIDI events and event data (u32).
struct Writer {
    Bytes out;

    void byte(Byte b) { out.push_back(b); }
    void bytes(View data) { out.insert(out.end(), data.begin(), data.end()); }
    void word(Word w) {
        byte(static_cast<Byte>(w));
        byte(static_cast<Byte>(w >> 8));
    }
    void word(SignedWord w) { word(static_cast<Word>(w)); }
    void dword(std::uint32_t v) {
        word(static_cast<Word>(v));
        word(static_cast<Word>(v >> 16));
    }
    void count(std::size_t n) { word(static_cast<Word>(n)); }
    void words(const auto& values) { for (auto v : values) word(v); }

    void write(const Empty&) {}
    // WIN in layout order including slots and inline data. Text objects
    // additionally carry length + extracted bytes immediately after the body.
    void write(const Window& w) {
        words(w.bounds);
        bytes(w.unknown);
        count(w.objects.size());
        bytes(w.arguments);
        word(w.min_width);
        word(w.min_height);
        word(w.flags);
        word(w.unknown_word);
        word(w.grid_x);
        word(w.grid_y);
        words(w.zoom);
        bytes(w.pointer_slots);
        for (const auto& o : w.objects) {
            words(o.bounds);
            words(o.layout);
            words(o.operands);
            words(o.modes);
            byte(o.group);
            byte(o.type);
            word(o.stride);
            word(o.flags);
            byte(o.normal);
            byte(o.selected);
            bytes(o.payload);
            if (o.text) {
                count(o.text->size());
                bytes(*o.text);
            }
        }
    }
    void write(const WindowCounts& v) {
        word(v.windows);
        word(v.colors);
        word(v.groups);
        bytes(v.unknown);
    }
    void write(const WindowColors& v) { for (const auto& row : v.rows) bytes(row); }
    void write(const PurgeFlags& v) { bytes(v.flags); }

    // BITMAP keeps its expanded header. Cursors add depth to their dimensions.
    // Both append original raster and row-major pixels (ff = transparent).
    void write(const Picture& v) {
        word(v.type);
        byte(v.image.depth);
        bytes(v.unknown);
        word(v.image.width);
        word(v.image.height);
        bytes(v.image.raster);
        bytes(v.image.pixels);
    }
    void write(const Cursor& v) {
        word(v.image.width);
        word(v.image.height);
        byte(v.image.depth);
        bytes(v.image.raster);
        bytes(v.image.pixels);
    }
    void write(const Palette& v) {
        byte(v.count);
        byte(v.type);
        bytes(v.values);
        bytes(v.unknown);
    }
    void write(const Patterns& v) {
        bytes(v.header);
        bytes(v.inverted);
        bytes(v.unknown);
    }
    // HEXA tables in index order. Tile banks carry stride, then all channels
    // of each tile (one byte per sample, absent masks omitted).
    void write(const Layouts& v) { for (const auto& row : v.terms) words(row); }
    void write(const Sine& v) { words(v.q15); }
    void write(const OpaqueHexa& v) { bytes(v.data); }
    void write(const Tiles& v) {
        word(v.stride);
        for (const auto& tile : v.tiles) {
            bytes(tile.pixels);
            bytes(tile.replace);
            bytes(tile.prefix);
        }
    }
    // FONT header, image, two tables, glyphs through the missing slot, then tail.
    void write(const OpaqueFont& v) { bytes(v.data); }
    void write(const Font& v) {
        words(std::array{v.type, v.first, v.last, v.max_width, v.kern_max, v.n_descent,
                         v.rect_width, v.rect_height, v.ow_location, v.ascent, v.descent,
                         v.leading, v.row_words});
        bytes(v.image);
        words(v.locations);
        words(v.offset_widths);
        for (const auto& g : v.glyphs) {
            word(g.width);
            word(g.height);
            bytes(g.pixels);
        }
        bytes(v.tail);
    }

    // TEXT and CARDTITLE are just text bytes. MENU is titles then item lists.
    void write(const Text& v) { bytes(v.text); }
    void write(const CardTitle& v) { bytes(v.text); }
    void write(const Strings& v) {
        count(v.strings.size());
        for (const auto& s : v.strings) {
            count(s.size());
            bytes(s);
        }
    }
    void write(const Menu& v) {
        write(v.titles);
        for (const auto& list : v.items) write(list);
    }
    // CARD and STYLE follow layout order, changing only byte order.
    void write(const Card& v) {
        word(v.height);
        word(v.width);
        for (const auto& chunk : v.chunks) {
            bytes(chunk.tag);
            if (const auto* p = std::get_if<CardPicture>(&chunk.body)) {
                word(p->bitmap);
                words(p->rect);
                count(p->links.size());
                for (const auto& link : p->links) {
                    words(link.rect);
                    word(link.target);
                }
            } else {
                const auto& text = std::get<CardText>(chunk.body);
                words(text.rect);
                count(text.frames.size());
                words(text.frames);
            }
        }
    }
    void write(const Style& v) {
        count(v.runs.size());
        for (const auto& r : v.runs) {
            dword(r.position);
            words(std::array{r.height, r.ascent, r.font, r.face, r.size, r.red, r.green, r.blue});
        }
    }

    void write(const Sample& v) {
        bytes(v.delta_table);
        bytes(v.samples);
    }
    void write(const Song& v) {
        word(v.midi_id);
        word(v.transpose);
        words(v.unknown);
    }
    // Running status expanded. Delta is u32, meta type present only for FF.
    void write(const Midi& v) {
        word(v.format);
        word(v.division);
        count(v.tracks.size());
        for (const auto& track : v.tracks) {
            dword(static_cast<std::uint32_t>(track.size()));
            for (const auto& event : track) {
                dword(event.delta);
                byte(event.status);
                if (event.meta) byte(*event.meta);
                dword(static_cast<std::uint32_t>(event.data.size()));
                bytes(event.data);
            }
        }
    }
};
} // namespace

Bytes canonical_bytes(const Value& value) {
    Writer writer;
    std::visit([&](const auto& v) { writer.write(v); }, value);
    return std::move(writer.out);
}

Bytes canonical_bytes(const Config& cfg) {
    Writer writer;
    writer.byte(cfg.display);
    writer.byte(static_cast<Byte>(cfg.mode));
    writer.byte(static_cast<Byte>(cfg.sound));
    writer.bytes(cfg.unread);
    return std::move(writer.out);
}

std::uint64_t fnv1a64(View data) {
    std::uint64_t hash = 14695981039346656037ull;
    for (Byte b : data) hash = (hash ^ b) * 1099511628211ull;
    return hash;
}
} // namespace simant::resources
