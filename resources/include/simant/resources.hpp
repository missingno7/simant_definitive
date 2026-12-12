#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace simant::resources {

using Byte = std::uint8_t;
using Bytes = std::vector<Byte>;
using View = std::span<const Byte>;
using Word = std::uint16_t;
using SignedWord = std::int16_t;
using Quad = std::array<SignedWord, 4>;

struct Key {
    std::string database; // HCEGANT, SHARED or SOUND
    Byte kind;
    SignedWord id;
    bool operator==(const Key&) const = default;
};

struct Error : std::runtime_error {
    std::filesystem::path file;
    std::optional<Key> key; // absent for file/header errors before an identity is known
    std::string expected;
    Error(const std::filesystem::path&, const std::optional<Key>&, const std::string&);
};

// All strings are bytes in the original font encoding, including control codes.
struct Strings { std::vector<Bytes> strings; };
struct Text { Bytes text; };
struct CardTitle { Bytes text; };
struct Menu {
    Strings titles;
    std::vector<Strings> items;
};

struct Object {
    Quad bounds, layout, operands, modes;
    Byte group, type;
    Word stride, flags;
    Byte normal, selected;
    Bytes payload; // includes any inline text, handle slots and uninterpreted tail
    std::optional<Bytes> text;
};
struct Window {
    Quad bounds;
    Bytes unknown, arguments;
    SignedWord min_width, min_height;
    Word flags, unknown_word;
    SignedWord grid_x, grid_y;
    Quad zoom;
    Bytes pointer_slots;
    std::vector<Object> objects;
};
struct WindowCounts { SignedWord windows, colors, groups; Bytes unknown; };
struct WindowColors { std::vector<std::array<Byte, 6>> rows; };
struct PurgeFlags { Bytes flags; };

struct Image {
    Word width, height;
    Byte depth;
    Bytes raster; // original scanlines, including padding
    Bytes pixels; // row-major indices, 0xff for transparent (planar pictures only)
};
struct Picture {
    Word type;
    Bytes unknown;
    Image image;
};
struct Cursor { Image image; }; // kind 7 AND mask, kind 8 XOR colors
struct Tile {
    Bytes pixels, replace, prefix; // 16x16, each absent mask is empty
};
struct Tiles { Word stride; std::vector<Tile> tiles; };
struct Layouts { std::array<Quad, 40> terms; };
struct Sine { std::array<SignedWord, 64> q15; };
struct OpaqueHexa { Bytes data; }; // SHARED 1001
struct Palette {
    Byte count, type;
    Bytes values; // RGB triples (count 0 means 256) or 16 EGA registers and border
    Bytes unknown;
};
struct Patterns { Bytes header, inverted, unknown; };

struct Glyph {
    Word width, height;
    Bytes pixels; // MSB-first source, one byte per pixel, first raster row skipped
};
struct Font {
    SignedWord type, first, last, max_width, kern_max, n_descent, rect_width, rect_height,
               ow_location, ascent, descent, leading, row_words;
    Bytes image;
    std::vector<Word> locations, offset_widths; // 0xffff marks a missing glyph
    std::vector<Glyph> glyphs; // by table index, final slot is the missing glyph
    Bytes tail;
};
struct OpaqueFont { Bytes data; }; // SHARED 0 and 1

struct Link { Quad rect; SignedWord target; };
struct CardPicture { SignedWord bitmap; Quad rect; std::vector<Link> links; };
struct CardText { Quad rect; std::vector<Word> frames; };
struct CardChunk {
    Bytes tag;
    std::variant<CardPicture, CardText> body; // rect order is top, left, bottom, right
};
struct Card { Word height, width; std::vector<CardChunk> chunks; };
struct Run {
    std::uint32_t position;
    Word height, ascent, font, face, size, red, green, blue;
};
struct Style { std::vector<Run> runs; };

struct Sample { Bytes delta_table, samples; };
struct Song {
    Word midi_id;
    SignedWord transpose;
    std::array<Word, 7> unknown;
};
struct Event {
    std::uint32_t delta;
    Byte status;
    std::optional<Byte> meta;
    Bytes data;
};
struct Midi { Word format, division; std::vector<std::vector<Event>> tracks; };
struct Config { Byte display; int mode, sound; Bytes unread; };

struct Empty {}; // zero stored length, no typed body
using Value = std::variant<Empty, Window, WindowCounts, WindowColors, PurgeFlags, Picture,
                           Strings, Sample, Menu, Cursor, Layouts, Tiles, Sine, OpaqueHexa,
                           Text, Font, OpaqueFont, Palette, Card, Song, CardTitle, Midi,
                           Style, Patterns>;

struct Record {
    Key key;
    Byte flags;
    Bytes header;
    Value value;
};
struct Database {
    std::string name;
    Bytes index_header, inactive_rows, data_header, tail;
    std::vector<Record> records; // ascending (kind, signed ID)
    const Record& at(Byte kind, SignedWord id) const;
};

Database read_database(const std::filesystem::path& directory, const std::string& name);
Font read_bios_font(const std::filesystem::path& directory);
Font read_font(const std::filesystem::path& directory, unsigned number);
Config read_config(const std::filesystem::path& directory);

// In-memory equivalents. decode() accepts DBRecall output (including any deferred
// picture marker). An empty stored record is handled at the container boundary.
Database decode_database(const std::string& name, View ndx, View dat);
Value decode(const Key&, View payload);
Font decode_font(View);
Config decode_config(View);

// Stable decoded representation shared with tools/resource_manifest.py.
// See canonical.cpp for the field order and framing of each kind.
Bytes canonical_bytes(const Value&);
Bytes canonical_bytes(const Config&);
std::uint64_t fnv1a64(View);

} // namespace simant::resources
