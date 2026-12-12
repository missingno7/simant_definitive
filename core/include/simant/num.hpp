// Integer arithmetic of the original program.
//
// SimAnt was compiled by Microsoft C 6.0 for 16-bit DOS: `int` is 16 bits, `long` is 32,
// `char` operands are promoted to a 16-bit `int`, and results wrap. Game results depend
// on that: `255 * 255` in two `unsigned char` values is -511, and `-1 < 1u` is false.
// A modern compiler promotes the same operands to a 32-bit `int` and computes something
// else without a warning.
//
// The types below reproduce the original rules, so an expression taken from the
// reconstructed source keeps its meaning:
//
//   i8, u8     char types; promoted to i16 in every operation
//   i16, u16   int, unsigned int
//   i32, u32   long, unsigned long
//
// * Mixed operands follow the usual arithmetic conversions of the 16-bit target:
//   u32 if either is u32, else i32 if either is i32, else u16 if either is u16, else i16.
// * `+ - *` and unary `-` wrap. Conversions between the types truncate, sign-extend or
//   zero-extend as the C conversions do, and are implicit as in C.
// * `/` and `%` truncate toward zero. MSC uses byte IDIV for two signed chars and
//   unsigned byte DIV for mixed char /= and %=. Zero divisors and signed quotient
//   overflow raise Fault here, even though the long helpers wrap on overflow.
// * `>>` is arithmetic for signed operands. Counts outside the promoted width raise
//   Fault regardless of the instruction sequence (see tests/core/num_excluded.txt).
// * A plain literal must fit the type it meets (`x + 1`, `u16 mask = 0xFFFF`); anything
//   else is a compile error. Runtime values of ordinary C++ integer types enter only
//   through `wrap`, which truncates explicitly.
#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>

namespace simant {

/// A divide error or an input outside the model's defined range (signed division
/// overflow, invalid shift count or table index). Never ignored.
struct Fault : std::logic_error {
    using std::logic_error::logic_error;
};

namespace detail {

template <class T>
concept Rep = std::same_as<T, std::int8_t> || std::same_as<T, std::uint8_t> ||
              std::same_as<T, std::int16_t> || std::same_as<T, std::uint16_t> ||
              std::same_as<T, std::int32_t> || std::same_as<T, std::uint32_t>;

template <Rep A>
using Promoted = std::conditional_t<sizeof(A) == 1, std::int16_t, A>;

template <class T, class A, class B>
inline constexpr bool either = std::same_as<T, A> || std::same_as<T, B>;

template <Rep A, Rep B>
using Common = std::conditional_t<
    either<std::uint32_t, Promoted<A>, Promoted<B>>, std::uint32_t,
    std::conditional_t<either<std::int32_t, Promoted<A>, Promoted<B>>, std::int32_t,
                       std::conditional_t<either<std::uint16_t, Promoted<A>, Promoted<B>>,
                                          std::uint16_t, std::int16_t>>>;

[[noreturn]] inline void fault(const char* what) {
    // stop: invalid
    throw Fault(what);
}

}  // namespace detail

template <detail::Rep R>
class Num {
  public:
    using Raw = R;

    constexpr Num() = default;

    /// A literal. It must be representable; otherwise compilation fails.
    template <std::integral T>
        requires(!std::same_as<T, bool>)
    consteval Num(T literal) : value_(checked(literal)) {}  // NOLINT(google-explicit-constructor)

    /// The C conversion from another integer type.
    template <detail::Rep B>
        requires(!std::same_as<B, R>)
    constexpr Num(Num<B> other)  // NOLINT(google-explicit-constructor)
        : value_(static_cast<R>(other.raw())) {}

    /// A runtime value, reduced modulo the width of this type.
    static constexpr Num wrap(std::int64_t value) {
        Num result;
        result.value_ = static_cast<R>(value);
        return result;
    }

    constexpr R raw() const { return value_; }
    constexpr explicit operator bool() const { return value_ != 0; }
    constexpr bool operator!() const { return value_ == 0; }

    constexpr Num<detail::Promoted<R>> operator+() const { return promoted(); }
    constexpr Num<detail::Promoted<R>> operator-() const {
        return Num<detail::Promoted<R>>::wrap(-wide());
    }
    constexpr Num<detail::Promoted<R>> operator~() const {
        return Num<detail::Promoted<R>>::wrap(~wide());
    }

    constexpr Num& operator++() { return *this = from(*this + Num(1)); }
    constexpr Num& operator--() { return *this = from(*this - Num(1)); }
    constexpr Num operator++(int) {
        const Num before = *this;
        ++*this;
        return before;
    }
    constexpr Num operator--(int) {
        const Num before = *this;
        --*this;
        return before;
    }

// Each operator exists for two operands of this type (which also accepts a literal on
// either side) and for an operand of another integer type.
#define SIMANT_NUM_BINARY(op, expression)                    \
    friend constexpr auto operator op(Num a, Num b) {        \
        return expression;                                   \
    }                                                        \
    template <detail::Rep B>                                 \
        requires(!std::same_as<B, R>)                        \
    friend constexpr auto operator op(Num a, Num<B> b) {     \
        return expression;                                   \
    }

    SIMANT_NUM_BINARY(+, arithmetic(a, b, [](std::uint64_t x, std::uint64_t y) { return x + y; }))
    SIMANT_NUM_BINARY(-, arithmetic(a, b, [](std::uint64_t x, std::uint64_t y) { return x - y; }))
    SIMANT_NUM_BINARY(*, arithmetic(a, b, [](std::uint64_t x, std::uint64_t y) { return x * y; }))
    SIMANT_NUM_BINARY(&, arithmetic(a, b, [](std::uint64_t x, std::uint64_t y) { return x & y; }))
    SIMANT_NUM_BINARY(|, arithmetic(a, b, [](std::uint64_t x, std::uint64_t y) { return x | y; }))
    SIMANT_NUM_BINARY(^, arithmetic(a, b, [](std::uint64_t x, std::uint64_t y) { return x ^ y; }))
    SIMANT_NUM_BINARY(/, divide(a, b, false))
    SIMANT_NUM_BINARY(%, divide(a, b, true))
    SIMANT_NUM_BINARY(<<, shift(a, b, true))
    SIMANT_NUM_BINARY(>>, shift(a, b, false))
    SIMANT_NUM_BINARY(==, compare(a, b) == 0)
    SIMANT_NUM_BINARY(!=, compare(a, b) != 0)
    SIMANT_NUM_BINARY(<, compare(a, b) < 0)
    SIMANT_NUM_BINARY(<=, compare(a, b) <= 0)
    SIMANT_NUM_BINARY(>, compare(a, b) > 0)
    SIMANT_NUM_BINARY(>=, compare(a, b) >= 0)
#undef SIMANT_NUM_BINARY

#define SIMANT_NUM_ASSIGN(op, expression)                    \
    constexpr Num& operator op##=(Num other) {               \
        return *this = from(expression);                     \
    }                                                        \
    template <detail::Rep B>                                 \
        requires(!std::same_as<B, R>)                        \
    constexpr Num& operator op##=(Num<B> other) {            \
        return *this = from(expression);                     \
    }

    SIMANT_NUM_ASSIGN(+, *this + other)
    SIMANT_NUM_ASSIGN(-, *this - other)
    SIMANT_NUM_ASSIGN(*, *this * other)
    SIMANT_NUM_ASSIGN(/, divide<true>(*this, other, false))
    SIMANT_NUM_ASSIGN(%, divide<true>(*this, other, true))
    SIMANT_NUM_ASSIGN(&, *this & other)
    SIMANT_NUM_ASSIGN(|, *this | other)
    SIMANT_NUM_ASSIGN(^, *this ^ other)
    SIMANT_NUM_ASSIGN(<<, *this << other)
    SIMANT_NUM_ASSIGN(>>, *this >> other)
#undef SIMANT_NUM_ASSIGN

  private:
    template <detail::Rep>
    friend class Num;

    template <std::integral T>
    static consteval R checked(T literal) {
        const bool fits =
            std::is_signed_v<T>
                ? static_cast<long long>(literal) >=
                          static_cast<long long>(std::numeric_limits<R>::min()) &&
                      static_cast<long long>(literal) <=
                          static_cast<long long>(std::numeric_limits<R>::max())
                : static_cast<unsigned long long>(literal) <=
                      static_cast<unsigned long long>(std::numeric_limits<R>::max());
        if (!fits) {
            throw "literal does not fit this integer type";
        }
        return static_cast<R>(literal);
    }

    template <detail::Rep B>
    static constexpr Num from(Num<B> other) {
        return wrap(other.raw());
    }

    constexpr Num<detail::Promoted<R>> promoted() const {
        return Num<detail::Promoted<R>>::wrap(value_);
    }

    /// The value converted to its promoted type, sign- or zero-extended to 64 bits.
    constexpr std::int64_t wide() const {
        return static_cast<detail::Promoted<R>>(value_);
    }

    template <detail::Rep C>
    constexpr std::int64_t as(std::type_identity<C>) const {
        return static_cast<C>(value_);
    }

    template <detail::Rep B, class Operation>
    static constexpr auto arithmetic(Num a, Num<B> b, Operation operation) {
        using C = detail::Common<R, B>;
        const auto x = static_cast<std::uint64_t>(a.as(std::type_identity<C>{}));
        const auto y = static_cast<std::uint64_t>(b.as(std::type_identity<C>{}));
        return Num<C>::wrap(static_cast<std::int64_t>(operation(x, y)));
    }

    template <bool Compound = false, detail::Rep B>
    static constexpr auto divide(Num a, Num<B> b, bool remainder) {
        using C = detail::Common<R, B>;
        // The quotient register can be narrower than the promoted result.
        // MSC emits byte DIV for mixed chars only in compound assignments.
        constexpr bool bytes = sizeof(R) == 1 && sizeof(B) == 1;
        using Q = std::conditional_t<bytes && std::same_as<R, B>, R,
                                     std::conditional_t<bytes && Compound, std::uint8_t, C>>;
        const std::int64_t x = a.as(std::type_identity<Q>{});
        const std::int64_t y = b.as(std::type_identity<Q>{});
        if (y == 0) {
            // stop: invalid
            detail::fault("division by zero");
        }
        if (std::is_signed_v<Q> && y == -1 && x == std::numeric_limits<Q>::min()) {
            // stop: invalid
            detail::fault("signed division overflow");
        }
        return Num<C>::wrap(remainder ? x % y : x / y);
    }

    template <detail::Rep B>
    static constexpr auto shift(Num a, Num<B> count, bool left) {
        using P = detail::Promoted<R>;
        const std::int64_t n = count.raw();
        if (n < 0 || n >= static_cast<std::int64_t>(sizeof(P) * 8)) {
            // stop: invalid
            detail::fault("shift count outside the operand width");
        }
        const std::int64_t x = a.wide();
        return Num<P>::wrap(left ? static_cast<std::int64_t>(static_cast<std::uint64_t>(x) << n)
                                 : x >> n);
    }

    template <detail::Rep B>
    static constexpr int compare(Num a, Num<B> b) {
        using C = detail::Common<R, B>;
        const std::int64_t x = a.as(std::type_identity<C>{});
        const std::int64_t y = b.as(std::type_identity<C>{});
        return x < y ? -1 : (x > y ? 1 : 0);
    }

    R value_{};
};

using i8 = Num<std::int8_t>;
using u8 = Num<std::uint8_t>;
using i16 = Num<std::int16_t>;
using u16 = Num<std::uint16_t>;
using i32 = Num<std::int32_t>;
using u32 = Num<std::uint32_t>;

}  // namespace simant
