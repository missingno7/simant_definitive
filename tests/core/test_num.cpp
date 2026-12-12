// The integer model against the rules of 16-bit Microsoft C.
#include <type_traits>

#include "check.hpp"
#include "simant/array.hpp"
#include "simant/num.hpp"

using namespace simant;

// Result types of the usual arithmetic conversions on the 16-bit target.
static_assert(std::is_same_v<decltype(u8{1} + u8{1}), i16>);
static_assert(std::is_same_v<decltype(i8{1} * u8{1}), i16>);
static_assert(std::is_same_v<decltype(i16{1} + u16{1}), u16>);
static_assert(std::is_same_v<decltype(u16{1} + i32{1}), i32>);
static_assert(std::is_same_v<decltype(i32{1} + u32{1}), u32>);
static_assert(std::is_same_v<decltype(i16{1} + 1), i16>);
static_assert(std::is_same_v<decltype(1 + u16{1}), u16>);
static_assert(std::is_same_v<decltype(u8{1} << 3), i16>);
static_assert(std::is_same_v<decltype(-u8{1}), i16>);
static_assert(std::is_same_v<decltype(-u16{1}), u16>);

// The whole model is usable in constant expressions.
static_assert((i16{30000} + i16{30000}).raw() == -5536);

// MSVC 19.50 omitted the store on the runtime path with an inline
// consteval constructor. The rejected version is in test_num_arms.py.
static i16 toggle(i16 mode) {
    static_assert(std::is_same_v<decltype(mode ^ 1), i16>);
    constexpr i16 zero = 0;
    struct Command { i16 value; };
    const Command command{mode < 2 ? mode ^ 1 : zero};
    return command.value;
}

static void conditional() {
    for (int i = 0; i < 4; ++i) {
        const auto mode = i16::wrap(i);
        const i16 expected = mode == 0 ? i16{1} : i16{0};
        CHECK(toggle(mode) == expected);
    }
}

static void wrapping() {
    CHECK((i16{30000} + i16{30000}).raw() == -5536);
    CHECK((i16{-32768} - 1).raw() == 32767);
    CHECK((i16{100} * 1000).raw() == -31072);
    CHECK((i32{100} * 1000).raw() == 100000);
    CHECK((-i16{-32768}).raw() == -32768);

    // unsigned char operands are promoted to a 16-bit int, which then overflows.
    CHECK((u8{255} * u8{255}).raw() == -511);
    CHECK((u8{200} + u8{100}).raw() == 300);

    CHECK((u16{1} - u16{2}).raw() == 65535);
    CHECK((u16{65535} + i32{1}).raw() == 65536);
    CHECK((u32{0} - 1).raw() == 4294967295u);
}

static void comparisons() {
    CHECK(!(i16{-1} < u16{1}));  // compared as unsigned int
    CHECK(i16{-1} < i32{1});
    CHECK(i16{-1} == u16{65535});
    CHECK(u16{65535} != i32{-1});  // 65535L against -1L
    CHECK(u16{1} - u16{2} > 0);
    CHECK(i8{-1} < u8{1});  // both promoted to int
    CHECK(5 > i16{3});
}

static void division() {
    CHECK((i16{-7} / 2).raw() == -3);
    CHECK((i16{-7} % 2).raw() == -1);
    CHECK((i16{7} / -2).raw() == -3);
    CHECK((u16{65535} / 2).raw() == 32767);
    CHECK((i16{-1} / u16{2}).raw() == 32767);  // unsigned division
    CHECK_FAULT(i16{1} / i16{0});
    CHECK_FAULT(i16{1} % i16{0});
    CHECK_FAULT(i16{-32768} / i16{-1});
    CHECK((u16{32768} / u16{65535}).raw() == 0);

    // MSC uses byte IDIV for two signed chars. Even % needs a fitting quotient.
    CHECK_FAULT(i8{-128} / i8{-1});
    CHECK_FAULT(i8{-128} % i8{-1});
    CHECK((i8{-128} / i16{-1}).raw() == 128);

    // Mixed char /= and %= use unsigned byte DIV. Plain / and % promote to int.
    i8 s{-7};
    u8 u{3};
    CHECK((s / u).raw() == -2);
    CHECK((s % u).raw() == -1);
    CHECK((s /= u).raw() == 83);
    s = -7;
    CHECK((s %= u).raw() == 0);
    CHECK((u /= i8{-1}).raw() == 0);
    u = 3;
    CHECK((u %= i8{-1}).raw() == 3);

    // The long helpers wrap this quotient and return remainder zero. Keep Fault.
    CHECK_FAULT(i32{-2147483648LL} / i32{-1});
    CHECK_FAULT(i32{-2147483648LL} % i32{-1});
}

static void shifts_and_bits() {
    CHECK((i16{1} << 15).raw() == -32768);
    CHECK((i16{-8} >> 1).raw() == -4);
    CHECK((u16{0x8000} >> 15).raw() == 1);
    CHECK((u16{0x8001} << 1).raw() == 2);
    CHECK((u32{1} << 31).raw() == 0x80000000u);
    CHECK((u8{0x80} << 1).raw() == 0x100);  // promoted before the shift
    CHECK_FAULT(i16{1} << 16);
    CHECK_FAULT(i16{1} >> i16{-1});
    CHECK((~u8{0}).raw() == -1);
    CHECK((~u16{0}).raw() == 65535);
    CHECK((i16{-1} & u16{0x00FF}).raw() == 0x00FF);
    CHECK((i16{0x0F0F} ^ 0x00FF).raw() == 0x0FF0);
}

static void conversions() {
    CHECK(i8(u8{200}).raw() == -56);
    CHECK(i16(i8{-1}).raw() == -1);
    CHECK(i16(u8{255}).raw() == 255);
    CHECK(u16(i16{-1}).raw() == 65535);
    CHECK(i32(u16{65535}).raw() == 65535);
    CHECK(i32(i16{-1}).raw() == -1);
    CHECK(u32(i16{-1}).raw() == 4294967295u);
    CHECK(u8(i16{0x1234}).raw() == 0x34);
    CHECK(i16(i32{0x12348000}).raw() == -32768);
    CHECK(i16::wrap(70000).raw() == 4464);

    i16 implicit = u8{7};  // as a C assignment
    CHECK(implicit.raw() == 7);
    u8 narrow = i16{300};
    CHECK(narrow.raw() == 44);
}

static void assignment_operators() {
    u8 small{250};
    small += 10;
    CHECK(small.raw() == 4);
    i16 word{1};
    word <<= 4;
    word |= 1;
    CHECK(word.raw() == 17);
    word -= u16{20};
    CHECK(word.raw() == -3);
    CHECK((word++).raw() == -3);
    CHECK((++word).raw() == -1);
    CHECK((--word).raw() == -2);
    i16 zero{0};
    CHECK(!zero);
    CHECK(bool(word));
}

static void arrays() {
    Array<u8, 4> table;
    table[i16{2}] = 9;
    table[3] = 1;
    CHECK(table[u8{2}].raw() == 9);
    CHECK(table.size() == 4);
    CHECK_FAULT(table[i16{4}]);
    CHECK_FAULT(table[i16{-1}]);
    CHECK_FAULT(table[u16{65535}]);
}

int main() {
    conditional();
    wrapping();
    comparisons();
    division();
    shifts_and_bits();
    conversions();
    assignment_operators();
    arrays();
    return simant_test::result();
}
