#pragma once

#include "simant/resources.hpp"
#include <map>
#include <memory>

namespace simant::resources {
struct Article {
    std::string title;
    std::vector<int> frames, illustrations, targets;
};
struct Content {
    std::map<int, Article> articles;
    std::map<int, std::vector<std::string>> highlighted;
    std::map<int, std::string> paragraphs;
    std::map<int, std::vector<std::string>> lists;
};
enum class Topic { illustration, article, definition };
struct ContentRef {
    Topic topic;
    int key;
    bool operator==(const ContentRef&) const = default;
};
struct ArticleLine {
    ContentRef ref;
    std::string text;
};
struct ArticleTarget {
    enum class Kind { back, article, definition } kind;
    int id;
    std::string label;
    std::optional<ArticleLine> definition{};
};
struct ArticleText {
    ArticleLine title;
    std::vector<ArticleLine> paragraphs;
    std::vector<ContentRef> illustrations;
    std::vector<ArticleTarget> links;
};
std::optional<int> glossary_id(std::string word);
ArticleText information_card(const Content&, int id);

std::array<std::int16_t, 64> decode_sine(const Database& shared);
// The graphics database supplies six of the tutorial texts.
std::shared_ptr<const Content> decode_content(const Database& shared, const Database& graphics);
}  // namespace simant::resources
