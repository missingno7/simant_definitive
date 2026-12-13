#pragma once

#include "simant/text.hpp"
#include "simant/game.hpp"

namespace simant {

void prepare_session(Game&, std::shared_ptr<const Content>, const Array<i16, 64>& sine);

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
}  // namespace simant
