#include "reader.hpp"

#include <utility>

namespace simant::resources::detail {
namespace {
// docs/formats.md, Windows and objects (kind 0).
Quad quad(Reader& r) { return {r.sle(), r.sle(), r.sle(), r.sle()}; }

Object object(Reader& window) {
    const Word stride = window.from(34).le();
    window.require(stride >= 40, "object stride of at least 40");
    auto r = window.part(stride);
    Object o{quad(r), quad(r), quad(r), quad(r), r.byte(), r.byte(), r.le(), r.le(),
             r.byte(), r.byte(), {}, {}};
    for (auto mode : o.modes) r.require(mode >= 0 && mode <= 5, "object layout mode 0..5");
    auto body = r;
    switch (o.type) {
    case 0: case 2: case 15: case 19: case 20: case 21: case 22:
        body.take(1);
        break;
    case 1: case 3: case 10: case 11: case 14:
        // The size helper alone does not establish a payload layout.
        body.take(body.data.size());
        break;
    case 4: body.take(16); break;
    case 6: case 7: case 8: body.take(2); break;
    case 13: body.take(4); break;
    case 5: case 9: case 12: case 16: case 17: case 18:
        body.take(o.type >= 16 ? 6 : 2);
        o.text = body.cstring();
        body.take(body.data.size()); // uninterpreted bytes after NUL are part of the stride
        break;
    default: throw Error(r.file, r.key, "known object type");
    }
    body.end();
    o.payload = r.rest();
    return o;
}

Value window(Reader r) {
    const auto id = r.key->id;
    if (id == 128) {
        WindowCounts counts{r.sle(), r.sle(), r.sle(), r.bytes(14)};
        r.end();
        return counts;
    }
    if (id == 129) {
        WindowColors result;
        r.require(r.data.size() == 16 * 6, "16 six-byte UI color rows");
        while (!r.data.empty()) {
            auto& row = result.rows.emplace_back();
            const auto bytes = r.take(row.size());
            std::copy(bytes.begin(), bytes.end(), row.begin());
        }
        return result;
    }
    if (id == 131) {
        r.require(r.data.size() == 40, "40 purge flags");
        return PurgeFlags{r.rest()};
    }
    r.require(id >= 0 && id < 128, "known window ID");
    Window w;
    w.bounds = quad(r);
    w.unknown = r.bytes(4);
    const Word count = r.le();
    w.arguments = r.bytes(10);
    w.min_width = r.sle();
    w.min_height = r.sle();
    w.flags = r.le();
    w.unknown_word = r.le();
    w.grid_x = r.sle();
    w.grid_y = r.sle();
    w.zoom = quad(r);
    w.pointer_slots = r.bytes(4u * count);
    for (unsigned i = 0; i < count; ++i) w.objects.push_back(object(r));
    r.end();
    return w;
}

// docs/formats.md, Strings, menus, cards and styles (4, 6, 10, 17, 19, 21).
Strings strings(Reader r) {
    Strings result;
    const auto count = r.be();
    for (unsigned i = 0; i < count; ++i) result.strings.push_back(r.bytes(r.byte()));
    r.end();
    return result;
}

Menu menu(const Reader& input) {
    // Claim ranges as they are visited. A repeated pointer must fail before
    // it can cause repeated expansion of a whole subtree.
    Bytes used(input.data.size());
    auto claim = [&](std::size_t start, const Reader& after) {
        const auto stop = used.size() - after.data.size();
        for (auto i = start; i < stop; ++i) {
            input.require(!used[i], "nonoverlapping menu tables and strings");
            used[i] = 1;
        }
    };
    auto offsets = [&](std::size_t start) {
        auto r = input.from(start);
        std::vector<std::uint32_t> pointers;
        while (const auto offset = r.le32()) pointers.push_back(offset);
        claim(start, r);
        return pointers;
    };
    const auto outer = offsets(0);
    input.require(!outer.empty(), "menu title table");
    Menu result;
    for (auto table : outer) {
        Strings list;
        for (auto p : offsets(table)) {
            auto leaf = input.from(p);
            list.strings.push_back(leaf.cstring());
            claim(p, leaf);
        }
        if (table == outer.front()) result.titles = std::move(list);
        else result.items.push_back(std::move(list));
    }
    input.require(result.items.size() == result.titles.strings.size(), "one list per title");
    input.require(std::find(used.begin(), used.end(), 0) == used.end(), "fully occupied menu");
    return result;
}

Quad rect(Reader& r) { return {r.sbe(), r.sbe(), r.sbe(), r.sbe()}; }

Card card(Reader r) {
    Card result{r.be(), r.be(), {}};
    while (!r.data.empty()) {
        auto tag = r.bytes(4);
        if (tag.front() == 'P') {
            CardPicture picture{r.sbe(), rect(r), {}};
            const auto count = r.sbe();
            r.require(count >= 0, "nonnegative link count");
            for (int i = 0; i < count; ++i) picture.links.push_back({rect(r), r.sbe()});
            result.chunks.push_back({std::move(tag), std::move(picture)});
        } else if (tag.front() == 'T') {
            CardText text{rect(r), {}};
            const auto count = r.sbe();
            r.require(count >= 0, "nonnegative frame count");
            for (int i = 0; i < count; ++i) text.frames.push_back(r.be());
            result.chunks.push_back({std::move(tag), std::move(text)});
        } else {
            throw Error(r.file, r.key, "CARD tag beginning P or T");
        }
    }
    return result;
}

Style style(Reader r) {
    Style result;
    const Word count = r.be();
    for (unsigned i = 0; i < count; ++i)
        result.runs.push_back({r.be32(), r.be(), r.be(), r.be(), r.be(),
                               r.be(), r.be(), r.be(), r.be()});
    r.end();
    return result;
}

// docs/formats.md, Sound (5, 18, 20). No INST records ship.
Sample sample(Reader r) {
    Sample result{r.bytes(16), {}};
    Byte acc = 128;
    while (!r.data.empty()) {
        const auto b = r.byte();
        for (auto index : {b >> 4, b & 15}) {
            acc = static_cast<Byte>(acc + result.delta_table[static_cast<std::size_t>(index)]);
            result.samples.push_back(acc);
        }
    }
    return result;
}

Song song(Reader r) {
    Song result{};
    result.midi_id = r.be();
    for (std::size_t i = 0; i < result.unknown.size(); ++i) {
        if (i == 2) result.transpose = r.sbe();
        result.unknown[i] = r.be();
    }
    r.end();
    return result;
}

std::uint32_t vlq(Reader& r) {
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
        const auto b = r.byte();
        value = (value << 7) | (b & 127u);
        if (b < 128) return value;
    }
    throw Error(r.file, r.key, "MIDI VLQ of at most four bytes");
}

std::vector<Event> track(Reader r) {
    std::vector<Event> events;
    Byte running = 0;
    while (!r.data.empty()) {
        const auto delta = vlq(r);
        const Byte status = r.peek() >= 128 ? r.byte() : running;
        Event event{delta, status, {}, {}};
        if (status < 0xf0) {
            r.require(status >= 0x80, "explicit or running MIDI channel status");
            running = status;
            const auto type = status >> 4;
            event.data = r.bytes(type == 12 || type == 13 ? 1u : 2u);
            for (auto byte : event.data) r.require(byte < 128, "MIDI data byte below 128");
        } else {
            r.require(status == 0xff || status == 0xf0 || status == 0xf7,
                      "MIDI meta event or sysex");
            running = 0;
            if (status == 0xff) event.meta = r.byte();
            event.data = r.bytes(vlq(r));
        }
        events.push_back(std::move(event));
        if (events.back().meta == 0x2f) {
            r.require(events.back().data.empty() && r.data.empty(), "final empty end-of-track");
            return events;
        }
    }
    throw Error(r.file, r.key, "MIDI end-of-track");
}

Midi midi(Reader r) {
    r.tag("MThd");
    r.require(r.be32() == 6, "six-byte SMF header");
    const auto format = r.be();
    const auto count = r.be();
    Midi result{format, r.be(), {}};
    r.require(format <= 2 && count && (format || count == 1), "SMF format and track count");
    for (unsigned i = 0; i < count; ++i) {
        r.tag("MTrk");
        result.tracks.push_back(track(r.part(r.be32())));
    }
    r.end();
    return result;
}
} // namespace

Value payload(Reader r) {
    switch (r.key->kind) {
    case 0: return window(r);
    case 4: return strings(r);
    case 5: return sample(r);
    case 6: return menu(r);
    case 10: return Text{r.rest()};
    case 17: return card(r);
    case 18: return song(r);
    case 19: {
        CardTitle title{r.cstring()};
        r.end();
        return title;
    }
    case 20: return midi(r);
    case 21: return style(r);
    default: return graphic(r);
    }
}

// docs/formats.md, Configuration and other filesystem traffic.
Config config(Reader r) {
    auto space = [](Byte b) { return b == ' ' || (b >= 9 && b <= 13); };
    auto selector = [&] {
        for (int i = 0; i < 2; ++i) {
            while (space(r.peek())) r.byte();
            while (!space(r.byte())) {} // consumes exactly one delimiter
        }
        return r.byte();
    };
    const auto display = selector();
    int mode;
    switch (display) {
    case '?': mode = -1; break;
    case 'E': mode = 0; break;
    case 'T': mode = 2; break;
    case 'H': mode = 3; break;
    case 'e': mode = 4; break;
    case 'M': mode = 5; break;
    case 'm': mode = 7; break;
    case 'V': mode = 8; break;
    default: throw Error(r.file, r.key, "configuration display selector");
    }
    const auto sound = selector();
    return {display, mode, sound >= '0' && sound <= '9' ? sound - '0' : -1, r.rest()};
}
} // namespace simant::resources::detail
