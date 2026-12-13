#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace simant::oracle {

struct Json {
    using Array = std::vector<Json>;
    using Object = std::map<std::string, Json, std::less<>>;
    std::variant<std::nullptr_t, bool, std::int64_t, double, std::string, Array, Object> value;

    bool operator==(const Json&) const = default;
    bool null() const { return std::holds_alternative<std::nullptr_t>(value); }
    bool boolean() const;
    std::int64_t integer() const;
    const std::string& str() const;
    const Array& array() const;
    const Object& object() const;
    const Json* find(std::string_view key) const;
    const Json& at(std::string_view key) const;
};

Json parse(std::string_view text, std::string_view file);
Json read_json(const std::filesystem::path& file);

}  // namespace simant::oracle
