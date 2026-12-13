#include "simant/text.hpp"

namespace simant {

std::span<const std::string> content_lines(const Simulation& g, i16 list) {
    // stop: invalid
    if (!g.content) throw Fault("Missing simulation text. Supply decoded content before reading text");
    const auto it = g.content->lists.find(list);
    if (it == g.content->lists.end())
        // stop: invalid
        throw Fault("Missing game text " + std::to_string(list.raw()));
    return it->second;
}

Text content_block(const Simulation& g, Topic topic, i16 list) {
    Text result{{topic, u32(list) << 16}, {}};
    bool first = true;
    for (const auto& line : content_lines(g, list)) {
        if (!first) result.text += '\n';
        result.text += line;
        first = false;
    }
    return result;
}

Text content_text(const Simulation& g, Topic topic, i16 list, i16 index) {
    const auto lines = content_lines(g, list);
    if (index < 0 || static_cast<std::size_t>(index.raw()) >= lines.size())
        // stop: invalid
        throw Fault("Missing game text " + std::to_string(list.raw()) + "/" + std::to_string(index.raw()));
    return {{topic, (u32(list) << 16) | u16(index)}, lines[static_cast<std::size_t>(index.raw())]};
}

}  // namespace simant
