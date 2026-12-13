#pragma once

#include <map>
#include <span>
#include <string>
#include "simant/game.hpp"

namespace simant {

// Prepared once per resource set. Copies of Game share immutable content.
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
void prepare_session(Game&, std::shared_ptr<const Content>, const Array<i16, 64>& sine);
std::span<const std::string> content_lines(const Game&, i16 list);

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
// A posted message is a value. A frontend can keep it after expiry.
// Coordinates are world cells, patch indices for yard, or the human's
// logical yard position. The human can also be followed by identity.
struct Anchor {
    enum class Kind { player, spider, ant, cell, black_colony, yard, human };
    Kind kind;
    i16 plane, x, y;
};
struct Notification {
    Text content;
    Anchor anchor;
    u32 tick;
};
// For scene messages (speech, prompt and advice references).
Text resolve(const Game&, ContentRef);
Text content_block(const Game&, Topic, i16 list);
Text content_text(const Game&, Topic, i16 list, i16 index);

}  // namespace simant
