#include "state_fields.hpp"
#include "simant/engine.hpp"

namespace simant {
namespace {

// FNV-1a over logical values, little endian. Avoid object padding, pointers,
// optional storage, allocator state and already emitted audio.
struct Hash {
    std::uint64_t value = 14695981039346656037ull;

    void byte(std::uint8_t b) {
        value ^= b;
        value *= 1099511628211ull;
    }
    void add(bool b) { byte(b); }
    void add(std::uint64_t v) {
        for (unsigned i = 0; i < 8; ++i, v >>= 8) byte(static_cast<std::uint8_t>(v));
    }
    template<class T> requires std::is_enum_v<T>
    void add(const T& v) { add(static_cast<std::uint64_t>(v)); }
    void add(const Location& p) { fields(p.plane, i32::wrap(p.x), i32::wrap(p.y)); }
    void add(const Individual& a) {
        add(a.id);
        if (a.id != IndividualId{})
            fields(a.kind, a.colony, a.caste, a.cell, a.direction, a.load, a.activity,
                   a.form, a.carrier, a.controlled);
    }
    void add(const identity::Tag& tag) { fields(tag.body, tag.brood, tag.parent); }
    void add(const identity::Table& ids) {
        fields(ids.enabled, ids.next, ids.patch, ids.pending, ids.reason);
        for (const auto& row : ids.rows) {
            add(static_cast<std::uint64_t>(row.size()));
            for (const auto& tag : row) add(tag);
        }
        add(static_cast<std::uint64_t>(ids.tiles.size()));
        for (const auto& tile : ids.tiles) fields(tile.tag, tile.stamp);
    }
    template<detail::Rep T>
    void add(Num<T> n) {
        auto bits = static_cast<std::uint32_t>(n.raw());
        for (std::size_t i = 0; i < sizeof(T); ++i) {
            byte(static_cast<std::uint8_t>(bits));
            bits >>= 8;
        }
    }
    template<class T, std::size_t N>
    void add(const Array<T, N>& a) {
        for (const auto& item : a) add(item);
    }
    template<class T>
    void add(const std::optional<T>& item) {
        add(item.has_value());
        if (item) add(*item);
    }
    void add(const SimRng& s) { add(s.state()); }
    void add(const RuntimeRng& r) { add(r.state()); }
    template<class... T>
    void fields(const T&... items) { (add(items), ...); }

    template<class T>
    void add(const T& item) {
        detail::state_fields(item, item, [this](const char*, const auto& field, const auto&) {
            add(field);
        });
    }
};
}  // namespace

std::uint64_t detail::continuation_hash(const Simulation& game, i32 stamp, i16 theme, u32 remainder) {
    Hash digest;
    digest.fields(game, stamp, theme, remainder, game.identities);
    return digest.value;
}

std::uint64_t Engine::state_hash() const {
    return detail::continuation_hash(game_, game_.theme_time, game_.theme, u32::wrap(remainder_));
}

}  // namespace simant
