#pragma once

#include "simant/game.hpp"
#include "simant/oracle/json.hpp"

namespace simant::oracle {

struct Result {
    std::string_view type = "void";
    std::int64_t value = 0;
    Result() = default;
    Result(i16 n) : type("i16"), value(n.raw()) {}
    Result(i32 n) : type("i32"), value(n.raw()) {}
    Result(u32 n) : type("u32"), value(n.raw()) {}
};

// Only input arguments and platform samples cross the adapter boundary.
struct Call {
    Game& game;
    const Json::Array& args;
    std::map<std::string, i16> outputs;
    std::optional<u8> modifiers{};
    std::optional<u32> platform_count{};

    void arity(std::size_t count) const;
    i16 word(std::size_t i);
};

using Adapter = Result (*)(Call&);
Adapter lookup(std::string_view function);

}  // namespace simant::oracle
