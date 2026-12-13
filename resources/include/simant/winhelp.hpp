#pragma once

#include <simant/resources.hpp>

namespace simant::resources {

// All text is UTF-8. Link targets and browse neighbours index the returned
// vector, including topics without a numeric Windows Help context.
struct HelpLink {
    std::size_t target;
    bool popup;
};

struct HelpRun {
    enum class Kind { text, picture, tab };
    Kind kind;
    std::string value; // text, picture stream name, or empty for a tab
    bool bold;
    std::optional<HelpLink> link;
};

using HelpParagraph = std::vector<HelpRun>;
struct HelpTopic {
    std::uint32_t id; // identifier in the authored title
    std::string title;
    std::vector<std::uint32_t> contexts;
    std::vector<std::string> keywords;
    std::optional<std::size_t> previous, next;
    std::vector<HelpParagraph> paragraphs;
};

std::vector<HelpTopic> read_winhelp(const std::filesystem::path& windows_directory);
std::vector<HelpTopic> decode_winhelp(View data);

} // namespace simant::resources
