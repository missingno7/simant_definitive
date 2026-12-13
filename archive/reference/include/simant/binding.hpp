#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace simant {

struct Game;

enum class ElementType { I8, U8, I16, U16, I32, U32 };

// Flatten in C storage order. Byte owners retain their byte view even when
// the game reads them as words. Points and triples use their component type.
// The sine pointer exposes its 64 input words. The anonymous CRT RNG state
// uses the snapshot schema's runtime_lcg name.
struct Binding {
    std::string_view name;
    ElementType type;
    std::size_t count;
    std::int64_t (*read)(const Game&, std::size_t);
    void (*write)(Game&, std::size_t, std::int64_t);

    // Each named leaf occupies one element of the flattened record.
    std::span<const std::string_view> fields{};
    bool (*present)(const Game&, std::size_t) = nullptr;

    std::int64_t get(const Game& game, std::size_t index) const;
    void set(Game& game, std::size_t index, std::int64_t value) const;
};

// Disjoint vector owners. Lookup also accepts the RedInitOn alias and
// snapshot device samples software_tick and bios_tick.
std::span<const Binding> bindings();
const Binding& binding(std::string_view name);

}  // namespace simant
