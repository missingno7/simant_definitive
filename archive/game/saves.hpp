#pragma once

#include "draw.hpp"
#include "simant/persistence.hpp"

namespace play {

struct SaveEntry {
    std::filesystem::path file;
    std::string name, description, score, date;
    std::optional<Image> thumbnail{};
};

struct Archive {
    std::filesystem::path directory;
    std::vector<SaveEntry> entries;
    void refresh();
    void store(SaveEntry, const simant::SaveBytes&);
    simant::SaveBytes read(int index) const;
};
} // namespace play
