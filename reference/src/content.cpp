#include "simant/content.hpp"

namespace simant {

std::span<const std::string> content_lines(const Game& g, i16 list) {
    // stop: invalid
    if (!g.content) throw Fault("Session text missing. Prepare the session before reading content");
    const auto it = g.content->lists.find(list);
    if (it == g.content->lists.end())
        // stop: invalid
        throw Fault("Missing game text " + std::to_string(list.raw()));
    return it->second;
}

// Resolve a scene message without exposing string table selectors.
Text resolve(const Game& g, ContentRef ref) {
    if (ref.topic != Topic::prompt && ref.topic != Topic::advice && ref.topic != Topic::speech)
        // stop: invalid
        throw Fault("Expected a prompt, advice or speech reference");
    return content_text(g, ref.topic, i16(ref.key >> 16), i16(ref.key & 0xffff));
}

Text content_block(const Game& g, Topic topic, i16 list) {
    Text result{{topic, u32(list) << 16}, {}};
    bool first = true;
    for (const auto& line : content_lines(g, list)) {
        if (!first) result.text += '\n';
        result.text += line;
        first = false;
    }
    return result;
}

Text content_text(const Game& g, Topic topic, i16 list, i16 index) {
    const auto lines = content_lines(g, list);
    if (index < 0 || static_cast<std::size_t>(index.raw()) >= lines.size())
        // stop: invalid
        throw Fault("Missing game text " + std::to_string(list.raw()) + "/" + std::to_string(index.raw()));
    return {{topic, (u32(list) << 16) | u16(index)}, lines[static_cast<std::size_t>(index.raw())]};
}

}  // namespace simant
