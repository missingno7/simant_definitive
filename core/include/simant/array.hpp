// Fixed-size table indexed with the original integer types.
//
// An index outside the table raises Fault. Where the original deliberately reaches a
// neighbouring object (simant_recon/docs/data-adjacency.md lists the cases that are game
// behaviour), that relationship is modelled explicitly by the owner of both objects; it
// never happens by accident here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "simant/num.hpp"

namespace simant {

template <class T, std::size_t N>
class Array {
  public:
    constexpr Array() = default;

    template <detail::Rep I>
    constexpr T& operator[](Num<I> index) { return items_[checked(index.raw())]; }
    template <detail::Rep I>
    constexpr const T& operator[](Num<I> index) const { return items_[checked(index.raw())]; }

    constexpr T& operator[](std::size_t index) { return items_[checked(index)]; }
    constexpr const T& operator[](std::size_t index) const { return items_[checked(index)]; }

    constexpr std::size_t size() const { return N; }
    constexpr void fill(const T& value) { items_.fill(value); }

    constexpr auto begin() { return items_.begin(); }
    constexpr auto end() { return items_.end(); }
    constexpr auto begin() const { return items_.begin(); }
    constexpr auto end() const { return items_.end(); }

    friend constexpr bool operator==(const Array&, const Array&) = default;

  private:
    template <class Index>
    static constexpr std::size_t checked(Index index) {
        if (index < 0 || static_cast<std::uint64_t>(index) >= N) {
            // stop: invalid
            detail::fault("index outside the table");
        }
        return static_cast<std::size_t>(index);
    }

    std::array<T, N> items_{};
};

}  // namespace simant
