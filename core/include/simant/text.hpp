#pragma once

#include <map>
#include <span>
#include <string>
#include "simant/simulation.hpp"

namespace simant {

// Prepared once per resource set. Copies of Simulation share immutable content.
// Numeric keys are internal to the loader, simulation and legacy art adapter.
struct Article {
    std::string title;
    std::vector<i16> frames, illustrations, targets;
};
struct Content {
    std::map<i16, Article> articles;
    std::map<i16, std::vector<std::string>> highlighted;
    std::map<i16, std::string> paragraphs;
    std::map<i16, std::vector<std::string>> lists;
};
std::span<const std::string> content_lines(const Simulation&, i16 list);

enum class Topic { mode, prompt, advice, speech, caste, brood, activity, load, history,
                   rating, lesson, event, illustration, article, definition };
struct ContentRef {
    Topic topic{};
    u32 key{}; // opaque stable identity for comparison and original art lookup
    bool operator==(const ContentRef&) const = default;
};
struct Text {
    ContentRef ref;
    std::string text; // original game encoding, as decoded by resources
};
Text content_block(const Simulation&, Topic, i16 list);
Text content_text(const Simulation&, Topic, i16 list, i16 index);


}  // namespace simant
