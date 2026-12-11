// Microsoft C 6.00AX /AL /Os /Oe. Regenerate with tools/num_oracle.py.
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

#include "simant/num.hpp"

using namespace simant;

// Each line gives the left type/value, operator, right type/value and the
// unsigned long returned by the probe. Unary rows use "- 0" on the right.
// For "to" and "cast", the right type is the destination.
static std::uint32_t bits(auto n) {
    return static_cast<std::uint32_t>(n.raw());
}

static std::uint32_t bits(bool n) {
    return n ? 1u : 0u;
}

static std::uint32_t unary(auto a, std::string_view op) {
    if (op == "+") return bits(+a);
    if (op == "-") return bits(-a);
    if (op == "~") return bits(~a);
    if (op == "!") return bits(!a);
    if (op == "++") return bits(++a);
    if (op == "--") return bits(--a);
    if (op == "post++") return bits(a++);
    if (op == "post--") return bits(a--);
    if (op == "char") return bits(i8(a));
    throw std::runtime_error("unknown unary operator");
}

static std::uint32_t binary(auto a, std::string_view op, auto b) {
    if (op == "to") {
        b = a;
        return bits(b);
    }
    if (op == "cast") return bits(static_cast<decltype(b)>(a));
#define TEST_OPERATOR(symbol)                       \
    if (op == #symbol) return bits(a symbol b);     \
    if (op == #symbol "=") {                        \
        a symbol##= b;                              \
        return bits(a);                             \
    }
    TEST_OPERATOR(+)
    TEST_OPERATOR(-)
    TEST_OPERATOR(*)
    TEST_OPERATOR(/)
    TEST_OPERATOR(%)
    TEST_OPERATOR(&)
    TEST_OPERATOR(|)
    TEST_OPERATOR(^)
    TEST_OPERATOR(<<)
    TEST_OPERATOR(>>)
#undef TEST_OPERATOR
    if (op == "==") return bits(a == b);
    if (op == "!=") return bits(a != b);
    if (op == "<") return bits(a < b);
    if (op == "<=") return bits(a <= b);
    if (op == ">") return bits(a > b);
    if (op == ">=") return bits(a >= b);
    if (op == "&&") return bits(a && b);
    if (op == "||") return bits(a || b);
    throw std::runtime_error("unknown binary operator");
}

static std::uint32_t dispatch(std::string_view type, std::int64_t value, auto evaluate) {
    if (type == "i8") return evaluate(i8::wrap(value));
    if (type == "u8") return evaluate(u8::wrap(value));
    if (type == "i16") return evaluate(i16::wrap(value));
    if (type == "u16") return evaluate(u16::wrap(value));
    if (type == "i32") return evaluate(i32::wrap(value));
    if (type == "u32") return evaluate(u32::wrap(value));
    throw std::runtime_error("unknown operand type");
}

static bool check(const char* path, int expected_rows, bool excluded) {
    std::ifstream input(path);
    if (!input) {
        std::cerr << "Cannot open " << path << '\n';
        return false;
    }
    int rows = 0;
    bool ok = true;
    for (std::string line; std::getline(input, line);) {
        ++rows;
        std::istringstream row(line);
        std::string left, right, op, reason, observation, extra;
        std::int64_t x, y;
        std::uint32_t expected = 0;
        if (!(row >> left >> x >> op >> right >> y) ||
            (excluded ? !(row >> reason >> observation) : !(row >> expected)) || row >> extra) {
            std::cerr << path << ':' << rows << ": malformed row " << line << '\n';
            return false;
        }
        // Excluded rows record a DOS result or DE (divide error).
        // The model deliberately raises Fault for all of them.
        try {
            const auto actual = dispatch(left, x, [&](auto a) {
                if (right == "-") return unary(a, op);
                return dispatch(right, y, [&](auto b) { return binary(a, op, b); });
            });
            if (!excluded && actual == expected) continue;
            std::cerr << path << ':' << rows << ": " << line << " got " << actual << '\n';
        } catch (const Fault& e) {
            if (excluded) continue;
            std::cerr << path << ':' << rows << ": " << line << " got " << e.what() << '\n';
        } catch (const std::runtime_error& e) {
            std::cerr << path << ':' << rows << ": " << line << " " << e.what() << '\n';
        }
        ok = false;
    }
    if (!input.eof() || rows != expected_rows) {
        std::cerr << path << ": read " << rows << " rows, expected " << expected_rows << '\n';
        return false;
    }
    return ok;
}

int main() {
    const bool defined = check("num_compiler.txt", 89217, false);
    const bool faults = check("num_excluded.txt", 18608, true);
    return defined && faults ? 0 : 1;
}
