#include "canonical.hpp"
#include <simant/resources.hpp>

#include "../check.hpp"

namespace {
using namespace simant::resources;

void rejects(auto operation, int line) {
    try {
        operation();
        simant_test::fail(__FILE__, line, "expected resources::Error");
    } catch (const Error& e) {
        CHECK(!e.file.empty());
        CHECK(!e.expected.empty());
    }
}

#define REJECT(...) rejects([&] { (void)(__VA_ARGS__); }, __LINE__)

template<class T>
T read_as(const Key& key, const Bytes& data) {
    return std::get<T>(decode(key, data));
}

void bad(const Key& key, const Bytes& data) {
    try {
        decode(key, data);
        simant_test::fail(__FILE__, __LINE__, "expected malformed record error");
    } catch (const Error& e) {
        CHECK(e.file == key.database + ".DAT");
        CHECK(e.key == key);
        CHECK(!e.expected.empty());
    }
}

// One synthetic database with arbitrary payloads, in physical insertion order.
struct Pair {
    Bytes ndx = Bytes(20);
    Bytes dat = {0x78, 0x56, 0x34, 0x12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

    void add(Byte kind, SignedWord id, Byte flags, const Bytes& data) {
        ++ndx[0];
        ++dat[4];
        const auto offset = dat.size() - 14;
        for (int shift = 0; shift < 32; shift += 8)
            ndx.push_back(static_cast<Byte>(offset >> shift));
        ndx.insert(ndx.end(), {static_cast<Byte>(id), static_cast<Byte>(id >> 8), kind, flags});
        dat.insert(dat.end(), {0x78, 0x56, 0x34, 0x12, 0, 0, static_cast<Byte>(data.size()),
                               static_cast<Byte>(data.size() >> 8), 0, 0});
        dat.insert(dat.end(), data.begin(), data.end());
    }

    Database read() const { return decode_database("SHARED", ndx, dat); }
};

void container() {
    Pair pair;
    CHECK(pair.read().records.empty());
    pair.add(4, -1, 5, {});
    pair.add(4, 0, 8, {0, 1, 1, 'a'});
    pair.ndx.resize(pair.ndx.size() + 8, 255);
    pair.dat.insert(pair.dat.end(), {9, 8});
    const auto db = pair.read();
    CHECK(db.records.size() == 2);
    CHECK(db.records.front().key.id == -1);
    CHECK(std::holds_alternative<Empty>(db.at(4, -1).value));
    CHECK(std::get<Strings>(db.at(4, 0).value).strings.front() == Bytes{'a'});
    CHECK(db.inactive_rows.size() == 8);
    CHECK(db.tail == Bytes({9, 8}));
    REJECT(db.at(4, 1));
    REJECT(db.at(5, 0));
    pair.ndx[24] = 1;
    pair.ndx[25] = 0;
    REJECT(pair.read()); // unsorted
    pair.ndx[24] = 0;
    REJECT(pair.read()); // duplicate
    pair.ndx[24] = pair.ndx[25] = 255;
    pair.ndx[28] = 9;
    REJECT(pair.read()); // overlap
    pair.ndx[28] = 10;
    pair.dat[14] = 0;
    REJECT(pair.read());
    pair.dat[14] = 0x78;
    pair.dat.resize(pair.dat.size() - 3);
    REJECT(pair.read()); // payload truncated
    REJECT(decode_database("SHARED", {}, {}));
    Pair unknown;
    unknown.add(255, 0, 0, {});
    REJECT(unknown.read());
    bad({"SOUND", 16, 0}, {1});
    REJECT(read_database("missing-assets", "SHARED"));
    REJECT(read_config("missing-assets"));
    REJECT(read_font("missing-assets", 1));
}

Bytes inflate(const Bytes& data) {
    Pair pair;
    pair.add(10, -1, 1, data);
    return std::get<Text>(pair.read().records.front().value).text;
}

void lzss() {
    CHECK(inflate({3, 0, 0, 0, 0}) == Bytes(3, ' ')); // shortest match
    CHECK(inflate({3, 0, 0, 0xee, 0xf0}) == Bytes(3, 0)); // fresh tail
    CHECK(inflate({5, 0, 1, 'A', 0xee, 0xff}) == Bytes(5, 'A')); // partial match
    CHECK(inflate({22, 0, 1, 'Z', 0xee, 0xff, 0xff, 0xf0}) == Bytes(22, 'Z')); // wrap
    CHECK(inflate({9, 0, 255, 1, 2, 3, 4, 5, 6, 7, 8, 1, 9}) ==
          Bytes({1, 2, 3, 4, 5, 6, 7, 8, 9}));
    REJECT(inflate({1}));
    REJECT(inflate({0, 0}));
    REJECT(inflate({1, 0}));
    REJECT(inflate({1, 0, 1}));
    REJECT(inflate({3, 0, 0, 1}));
    REJECT(inflate({9, 0, 255, 1, 2, 3, 4, 5, 6, 7, 8}));
    Pair deferred;
    deferred.add(2, 3, 5, {13, 0, 255, 0, 0, 1, 1, 2, 3, 4, 5, 31, 1, 0, 1, 0, 128});
    const auto db = deferred.read();
    CHECK(std::get<Picture>(db.at(2, 3).value).image.pixels == Bytes{1});
}

void graphics() {
    const Key picture{"HCEGANT", 2, 1};
    Bytes raw{3, 0, 1, 0, 0, 0, 0, 0, 9, 0, 1, 0, 0xc0, 0x80, 0x81, 0xff};
    const auto p = read_as<Picture>(picture, raw);
    CHECK(p.image.pixels == Bytes({1, 0, 255, 255, 255, 255, 255, 255, 1}));
    raw.pop_back();
    bad(picture, raw);
    bad(picture, {0xff, 0xff, 4, 0});
    bad(picture, {0, 0, 8, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0});
    bad(picture, {0, 0, 4, 0, 0, 0, 0, 0, 255, 255, 255, 255});
    const Key mask{"SHARED", 7, 0}, cursor{"HCEGANT", 8, 0};
    CHECK(read_as<Cursor>(mask, {2, 0, 1, 0, 0x80}).image.pixels == Bytes({1, 0}));
    CHECK(read_as<Cursor>(cursor, {1, 0, 1, 0, 128, 0, 0, 128}).image.pixels == Bytes{9});
    bad(mask, {1, 0, 0, 0});
    bad(cursor, {1, 0, 1, 0, 1});

    for (SignedWord id : std::array<SignedWord, 3>{9, 13, 15}) {
        const Key key{"HCEGANT", 9, id};
        const auto stride = id == 9 ? 128u : (id == 13 ? 192u : 160u);
        Bytes data(stride * (id == 9 ? 256u : 128u));
        const auto colors = stride / 16 - 8;
        data[0] = data[colors] = data[colors + 3] = 128;
        if (id == 13) data[3] = 128;
        const auto bank = read_as<Tiles>(key, data);
        const auto& t = bank.tiles.front();
        CHECK(t.pixels[0] == 1 && t.pixels[8] == 2);
        CHECK(t.replace.empty() == (id == 9));
        CHECK(t.prefix.empty() == (id != 13));
        if (id != 9) CHECK(t.replace[0] && !t.replace[8]);
        if (id == 13) CHECK(!t.prefix[0] && t.prefix[8]);
        data.pop_back();
        bad(key, data);
    }
    Bytes sine(128);
    sine[0] = 128;
    CHECK(read_as<Sine>({"SHARED", 9, 1000}, sine).q15.front() == -32768);
    Bytes layouts(320);
    layouts[1] = 128;
    CHECK(read_as<Layouts>({"HCEGANT", 9, 0}, layouts).terms.front()[0] == -32768);
    bad({"SHARED", 9, 1000}, {});
    bad({"SHARED", 9, 1001}, Bytes(335));
    bad({"HCEGANT", 9, 0}, Bytes(319));
    bad({"HCEGANT", 9, 11}, {});
    const Key pal{"HCEGANT", 15, 0};
    CHECK(read_as<Palette>(pal, Bytes(770)).values.size() == 768);
    Bytes ega(21, 1);
    ega[0] = 0;
    CHECK(read_as<Palette>(pal, ega).unknown == Bytes(2, 1));
    bad(pal, Bytes(769));
    bad(pal, {0, 2});
    const Key pats{"SHARED", 22, 10010};
    CHECK(read_as<Patterns>(pats, {0, 128, 2}).unknown == Bytes{2});
    Bytes patterns(26);
    patterns[1] = 3;
    CHECK(read_as<Patterns>({"SHARED", 22, 10000}, patterns).inverted == Bytes(24, 255));
    bad(pats, {0, 1, 2});
}

void fonts() {
    Bytes data(26);
    data[8] = 255;
    data[9] = 254;
    data[15] = 2;
    data[25] = 1;
    data.insert(data.end(), {0, 0, 1, 128, 0, 7, 0, 9, 0, 10, 255, 255, 0, 2, 0, 0, 42});
    const auto f = decode_font(data);
    CHECK(f.kern_max == -2 && f.glyphs.size() == 2);
    CHECK(f.glyphs.front().pixels == Bytes({1, 1}));
    CHECK(f.glyphs.back().pixels == Bytes{0});
    CHECK(f.offset_widths.front() == 65535 && f.tail == Bytes{42});
    CHECK(read_as<Font>({"SHARED", 11, 2}, data).image == f.image);
    CHECK(read_as<OpaqueFont>({"SHARED", 11, 1}, data).data == data);
    for (std::size_t n = 0; n < data.size() - 1; ++n) REJECT(decode_font(View(data).first(n)));
    data[35] = 17;
    REJECT(decode_font(data));
    data[35] = 8;
    REJECT(decode_font(data));
}

void windows() {
    const Key win{"HCEGANT", 0, 18};
    Bytes data(48 + 45);
    data[12] = 1;
    data[44] = 255; // ignored pointer slot
    data[48 + 33] = 5;
    data[48 + 34] = 45;
    data[48 + 39] = 63;
    data[48 + 42] = 'Z';
    data.back() = 17;
    const auto w = read_as<Window>(win, data);
    CHECK(w.objects.size() == 1);
    CHECK(w.objects.front().selected == 63);
    CHECK(w.objects.front().text == Bytes{'Z'});
    CHECK(w.objects.front().payload.back() == 17);
    for (std::size_t n = 0; n < data.size(); ++n)
        REJECT(decode(win, View(data).first(n)));
    data[48 + 43] = 1;
    bad(win, data); // no NUL in stride
    data[48 + 34] = 39;
    bad(win, data);
    data[48 + 34] = 45;
    data[48 + 43] = 0;
    data[48 + 24] = 6;
    bad(win, data);
    bad({"HCEGANT", 0, 128}, Bytes(19));
    bad({"HCEGANT", 0, 129}, Bytes(95));
    bad({"HCEGANT", 0, 131}, Bytes(39));
    CHECK(read_as<WindowCounts>({"HCEGANT", 0, 128}, Bytes(20, 255)).groups == -1);
    CHECK(read_as<WindowColors>({"HCEGANT", 0, 129}, Bytes(96, 7)).rows.back()[5] == 7);
    CHECK(read_as<PurgeFlags>({"HCEGANT", 0, 131}, Bytes(40, 1)).flags.back() == 1);
}

void text_and_cards() {
    const Key strings{"SHARED", 4, 1}, title{"SHARED", 19, 127};
    const auto list = read_as<Strings>(strings, {0, 2, 0, 2, 0, 255});
    CHECK(list.strings.front().empty() && list.strings.back() == Bytes({0, 255}));
    CHECK(read_as<Strings>(strings, {0, 0}).strings.empty());
    bad(strings, {0, 1, 2, 1});
    bad(strings, {0, 0, 0});
    bad(strings, {});
    CHECK(read_as<CardTitle>(title, {'_', 0}).text == Bytes{'_'});
    bad(title, {'X'});
    bad(title, {0, 0});
    CHECK(read_as<Text>({"SHARED", 10, 0}, {0, 13, 0}).text == Bytes({0, 13, 0}));

    const Key menu{"SHARED", 6, 0};
    Bytes raw{12, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0,
              28, 0, 0, 0, 0, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 'T', 0, 0x90, '-', 0};
    const auto m = read_as<Menu>(menu, raw);
    CHECK(m.titles.strings.front() == Bytes{'T'});
    CHECK(m.items.front().strings.front() == Bytes({0x90, '-'}));
    raw[20] = 28;
    bad(menu, raw); // alias
    raw[20] = 255;
    bad(menu, raw);
    raw[20] = 30;
    raw.pop_back();
    bad(menu, raw);
    bad(menu, {0, 0, 0, 0});

    const Key style{"SHARED", 21, 0};
    Bytes run(22);
    run[1] = run[2] = run[12] = 1;
    const auto s = read_as<Style>(style, run);
    CHECK(s.runs.front().position == 0x1000000 && s.runs.front().face == 0x100);
    run.pop_back();
    bad(style, run);
    const Key card{"SHARED", 17, 127};
    Bytes chunks{0, 1, 0, 2, 'P', 'I', 'C', 'T', 0, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
                 0, 0, 0, 0, 0, 0, 0, 0, 255, 254,
                 'T', 'E', 'X', 'T', 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 255, 255};
    const auto c = read_as<Card>(card, chunks);
    CHECK(std::get<CardPicture>(c.chunks.front().body).links.front().target == -2);
    CHECK(std::get<CardText>(c.chunks.back().body).frames.front() == 65535);
    chunks.pop_back();
    bad(card, chunks);
    chunks.resize(30);
    chunks[18] = 255;
    bad(card, chunks);
    bad(card, {0, 1, 0, 2, 'A', 0, 0, 0});
}

Bytes smf(const Bytes& track) {
    Bytes file{'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 120,
               'M', 'T', 'r', 'k', 0, 0, 0, static_cast<Byte>(track.size())};
    file.insert(file.end(), track.begin(), track.end());
    return file;
}

void sound() {
    const Key pcm{"SOUND", 5, 0}, midi{"SOUND", 20, 0}, song{"SOUND", 18, 0};
    Bytes raw(16);
    raw[1] = 128;
    raw[2] = 255;
    CHECK(read_as<Sample>(pcm, raw).samples.empty());
    raw.push_back(0x12);
    raw.push_back(0x21);
    CHECK(read_as<Sample>(pcm, raw).samples == Bytes({0, 255, 254, 126}));
    bad(pcm, Bytes(15));
    Bytes metadata(18);
    metadata[0] = 1;
    metadata[6] = 255;
    const auto info = read_as<Song>(song, metadata);
    CHECK(info.midi_id == 256 && info.transpose == -256);
    bad(song, Bytes(17));
    bad(song, Bytes(19));

    const auto file = smf({0, 0x91, 60, 120, 0xff, 0xff, 0xff, 0x7f, 64, 0,
                           0, 0xc3, 5, 0, 0xf0, 1, 0xf7, 0, 0xff, 0x2f, 0});
    const auto music = read_as<Midi>(midi, file);
    const auto& events = music.tracks.front();
    CHECK(events.size() == 5 && events[1].delta == 0xfffffff);
    CHECK(events[1].status == 0x91 && events[1].data == Bytes({64, 0}));
    CHECK(events[2].data == Bytes{5} && events[3].data == Bytes{0xf7});
    CHECK(events.back().meta == 0x2f);
    for (std::size_t n = 0; n < file.size(); ++n)
        REJECT(decode(midi, View(file).first(n)));
    bad(midi, smf({0, 0x90, 0, 1})); // missing end
    bad(midi, smf({0, 0xff, 0x2f, 0, 1}));
    bad(midi, smf({128, 128, 128, 128, 0, 255, 0x2f, 0}));
    bad(midi, smf({0, 0xc0, 3, 0, 0xf7, 0, 0, 1, 0, 0xff, 0x2f, 0})); // status cleared
    bad(midi, smf({0, 0xc0, 128, 0, 0xff, 0x2f, 0}));
    bad(midi, smf({0, 0xf1, 0, 0xff, 0x2f, 0}));
}

void configuration() {
    Bytes cfg{' ', 'a', 9, 'b', ' ', 'm', 13, 10, 'c', ' ', 'd', ' ', '9', 10};
    const auto decoded = decode_config(cfg);
    CHECK(decoded.mode == 7 && decoded.sound == 9 && decoded.unread == Bytes{10});
    cfg[5] = '?';
    cfg[12] = 'x';
    CHECK(decode_config(cfg).mode == -1 && decode_config(cfg).sound == -1);
    for (std::size_t n = 0; n < cfg.size() - 1; ++n)
        REJECT(decode_config(View(cfg).first(n)));
    cfg[5] = '2';
    REJECT(decode_config(cfg));
    cfg[5] = 'V';
    cfg.insert(cfg.begin() + 5, ' ');
    REJECT(decode_config(cfg));
}
} // namespace

int main() {
    container();
    lzss();
    graphics();
    fonts();
    windows();
    text_and_cards();
    sound();
    configuration();
    CHECK(fnv1a64(Bytes{'a'}) == 0xaf63dc4c8601ec8cull);
    return simant_test::result();
}
