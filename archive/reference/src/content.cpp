#include "simant/content.hpp"

namespace simant {

// Resolve a scene message without exposing string table selectors.
Text resolve(const Game& g, ContentRef ref) {
    if (ref.topic != Topic::prompt && ref.topic != Topic::advice && ref.topic != Topic::speech)
        // stop: invalid
        throw Fault("Expected a prompt, advice or speech reference");
    return content_text(g, ref.topic, i16(ref.key >> 16), i16(ref.key & 0xffff));
}

}  // namespace simant
