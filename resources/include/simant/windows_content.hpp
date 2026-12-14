#pragma once

#include <simant/resources.hpp>
#include <map>

namespace simant::resources {

struct WindowsContent {
    Menu menus;
    std::array<Window, 2> ribbons;
    std::array<Quad, 6> children{};
    std::map<int, Bytes> cards;
    std::map<int, Strings> dialogs;
};

WindowsContent read_windows_content(const std::filesystem::path&);
struct Registration { std::string customer, number; };
Registration read_registration(const std::filesystem::path&);

} // namespace simant::resources
