#pragma once

#include <cstring>
#include <iostream>
#include <string>
#include <type_traits>
#include "script.hpp"
#include "../../engine/src/state_fields.hpp"

namespace simant_test {
using namespace simant;

struct Difference {
    std::string path;
    std::int64_t left{}, right{};
    explicit operator bool() const { return !path.empty(); }

    void compare(bool a, bool b) {
        if (a != b) *this = {"value", a, b};
    }
    template<detail::Rep T>
    void compare(Num<T> a, Num<T> b) {
        if (a != b) *this = {"value", a.raw(), b.raw()};
    }
    void compare(const SimRng& a, const SimRng& b) { compare(a.state(), b.state()); }
    void compare(const RuntimeRng& a, const RuntimeRng& b) { compare(a.state(), b.state()); }
    template<class T>
    void compare(const std::optional<T>& a, const std::optional<T>& b) {
        compare(a.has_value(), b.has_value());
        if (!*this && a) compare(*a, *b);
    }
    template<class T, std::size_t N>
    void compare(const Array<T, N>& a, const Array<T, N>& b) {
        // Fast equality for dense integer grids only. On a mismatch descend
        // through the normal field walker to obtain the exact subscripts.
        if constexpr (std::has_unique_object_representations_v<Array<T, N>>)
            if (std::memcmp(&a, &b, sizeof(a)) == 0) return;
        for (std::size_t i = 0; i < N; ++i) {
            compare(a[i], b[i]);
            if (*this) {
                path = "[" + std::to_string(i) + "]" + suffix();
                break;
            }
        }
    }
    std::string suffix() const {
        if (path == "value") return {};
        return path.starts_with('[') ? path : "." + path;
    }
    template<class T>
    void field(const char* name, const T& a, const T& b) {
        if (*this) return;
        compare(a, b);
        if (*this) path = name + suffix();
    }
    template<class T>
    void compare(const T& a, const T& b) {
        detail::state_fields(a, b, [this](const char* name, const auto& x, const auto& y) {
            field(name, x, y);
        });
    }
};

struct Trace : DrawSink {
    std::vector<Draw> draws;
    unsigned s{}, r{};
    void attach(Simulation& g) { g.sim.trace(this); g.runtime.trace(this); }
    void record(Draw d) override {
        draws.push_back(d);
        if (d.stream == 'S') ++s;
        else ++r;
    }
    void print(std::size_t i) const {
        if (i == draws.size()) std::cout << "end";
        else {
            const auto& d = draws[i];
            std::cout << d.primitive << '(' << d.parameter << ")=" << d.result.raw();
        }
    }
};

inline bool same(const Draw& a, const Draw& b) {
    return a.stream == b.stream && a.primitive == b.primitive && a.masked == b.masked &&
           a.parameter == b.parameter && a.result == b.result;
}

// Compare the full continuation. In a one-rule intervention the configuration
// difference itself is checked by the caller before comparing its consequences.
inline bool divergence(const char* label, unsigned step, const Game& a, const Simulation& b,
                       Difference theme, const Trace& x, const Trace& y, bool intervention) {
    Difference diff;
    detail::state_fields(a, b, [&](const char* name, const auto& u, const auto& v) {
        if constexpr (std::is_same_v<std::decay_t<decltype(u)>, Rules>)
            if (intervention) return;
        diff.field(name, u, v);
    });
    if (!diff) diff = theme;
    std::size_t i = 0;
    unsigned s = 0, r = 0;
    while (i < x.draws.size() && i < y.draws.size() && same(x.draws[i], y.draws[i])) {
        if (x.draws[i].stream == 'S') ++s;
        else ++r;
        ++i;
    }
    const bool mismatch = i < x.draws.size() || i < y.draws.size();
    if (!mismatch && !diff) return false;
    std::cout << label << " step " << step << " " << diff.path << " " << diff.left << "->" << diff.right
              << " counts " << x.s << '/' << x.r << "->" << y.s << '/' << y.r
              << " states " << a.sim.state().raw() << '/' << a.runtime.state().raw() << "->"
              << b.sim.state().raw() << '/' << b.runtime.state().raw();
    if (mismatch) {
        std::cout << " after " << s << '/' << r << ' ';
        x.print(i);
        std::cout << " vs ";
        y.print(i);
    }
    std::cout << std::endl;
    return true;
}
}  // namespace simant_test
