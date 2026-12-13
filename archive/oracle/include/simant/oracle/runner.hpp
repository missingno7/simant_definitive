#pragma once

#include <set>

#include "simant/oracle/json.hpp"

namespace simant::oracle {

struct Comparison {
    std::string divergence;
    std::set<std::string> unbound;
};

bool implemented(std::string_view function);
Comparison run_case(std::string_view function, const Json& test);

}  // namespace simant::oracle
