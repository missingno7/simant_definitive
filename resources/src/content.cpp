#include "simant/decode_content.hpp"
#include <algorithm>

namespace simant::resources {

std::array<std::int16_t, 64> decode_sine(const Database& shared) {
    return std::get<Sine>(shared.at(9, 1000).value).q15;
}

std::shared_ptr<const Content> decode_content(const Database& shared, const Database& graphics) {
    auto content = std::make_shared<Content>();
    std::map<int, const Style*> styles;
    std::map<int, const Card*> cards;
    std::map<int, std::size_t> resume;
    for (const auto* source : {&shared, &graphics}) {
        for (const auto& record : source->records) {
            const auto id = record.key.id;
            if (record.key.kind == 17) cards[id] = &std::get<Card>(record.value);
            if (record.key.kind == 19) {
                const auto& bytes = std::get<CardTitle>(record.value).text;
                auto& title = content->articles[id].title;
                title.assign(bytes.begin(), bytes.end());
                while (!title.empty() && title.back() == '\0') title.pop_back();
                std::replace(title.begin(), title.end(), '_', ' ');
            }
            if (record.key.kind == 21) styles[id] = &std::get<Style>(record.value);
            if (record.key.kind == 10) {
                const auto& bytes = std::get<resources::Text>(record.value).text;
                auto& text = content->paragraphs[record.key.id];
                text.assign(bytes.begin(), bytes.end());
            }
            if (record.key.kind != 4) continue;
            auto& lines = content->lists[record.key.id];
            lines.clear();
            for (const auto& line : std::get<Strings>(record.value).strings) {
                auto& text = lines.emplace_back(line.begin(), line.end());
                while (!text.empty() && text.back() == '\0') text.pop_back();
            }
        }
    }
    // DisplayCard / win_PrintStyleTextInRect (src/ui/info_cards.c).
    // Keep styled phrases before stripping controls so the run offsets
    // still address the original text. Wrapping belongs to the reader.
    for (auto& [id, text] : content->paragraphs) {
        if (const auto it = styles.find(id); it != styles.end()) {
            const auto& runs = it->second->runs;
            for (std::size_t i = 1; i < runs.size(); ++i) {
                const auto& prev = runs[i - 1];
                if (prev.face == 256 && prev.position < text.size() && runs[i].position > prev.position)
                    content->highlighted[id].push_back(text.substr(prev.position, runs[i].position - prev.position));
            }
        }
        for (auto pos = text.find('\0'); pos != text.npos; pos = text.find('\0')) {
            auto end = pos;
            while (end < text.size() && static_cast<unsigned char>(text[end]) < ' ') ++end;
            // DisplayCard reuses the card offset for the text compaction
            // cursor. Only NULs before the last four bytes affect that offset.
            if (pos + 4 < text.size()) resume[id] = std::min(end, text.size() - 4);
            text.erase(pos, end - pos);
        }
    }
    // recon: DisplayCard (src/ui/info_cards.c)
    // The shipped text scans either leave off alone or stop the chunk walk
    // (past the end or at an unknown tag). In particular 160 resumes at 301.
    for (const auto& [id, source] : cards) {
        auto& card = content->articles[id];
        std::size_t offset = 4;
        for (const auto& chunk : source->chunks) {
            if (const auto* pic = std::get_if<CardPicture>(&chunk.body)) {
                offset += 4 + 12 + 10 * pic->links.size();
                card.illustrations.push_back(pic->bitmap);
                for (const auto& link : pic->links) card.targets.push_back(link.target);
            } else {
                const auto& frames = std::get<CardText>(chunk.body).frames;
                offset += 4 + 10 + 2 * frames.size();
                auto next = offset;
                for (auto frame : frames) {
                    card.frames.push_back(static_cast<SignedWord>(frame));
                    if (auto it = resume.find(card.frames.back()); it != resume.end()) next = it->second;
                }
                if (next != offset) break;
            }
        }
    }
    return content;
}

// recon: win_PrintStyleTextInRect, ProcInfoEvent (src/ui/info_cards.c)
std::optional<int> glossary_id(std::string word) {
    struct Term { std::string_view word; int id; };
    constexpr Term terms[] = {
        {"HIGHLIGHTED",901},{"CHITIN",910},{"MAXILLAE",911},{"OCELLI",912},
        {"INFRABUCCAL",913},{"CROP",914},{"MIDGUT",915},{"TROPHALLAXIS",916},
        {"CASTE",917},{"LARVAE",918},{"PUPATE",919},{"CASTES",920},{"PUPAE",921},
        {"ECLOSE",922},{"CALLOWS",923},{"PHEROMONES",924},{"BROOD",925},
        {"HONEYDEW",926},{"APHIDS",927},{"BREEDERS",928},{"RECRUIT",929},
        {"FORAGE",963},{"FORAGING",964},{"QUEENCHAMBER",965},{"NURSERIES",966},{"EGGS",967}
    };
    word.erase(0,word.find_first_not_of(' '));
    for (auto& ch : word) if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
    for (const auto& [term,id] : terms) if (word == term) return id;
    return {};
}

// recon: DisplayCard, ProcInfoEvent and PopUpInfoWindow (src/ui/info_cards.c)
ArticleText information_card(const Content& data, int selected) {
    using K = ArticleTarget::Kind;
    auto card = [&](int id) -> const Article& {
        if (!data.articles.contains(id))
            throw std::runtime_error("Missing encyclopedia card " + std::to_string(id));
        return data.articles.at(id);
    };
    auto paragraph = [&](Topic topic, int id) -> ArticleLine {
        if (!data.paragraphs.contains(id))
            throw std::runtime_error("Missing encyclopedia text " + std::to_string(id));
        return {{topic, id}, data.paragraphs.at(id)};
    };
    const int id = selected;
    const auto& source = card(id);
    ArticleText result{{{Topic::article, id}, source.title}, {}, {}, {}};
    for (auto picture : source.illustrations)
        result.illustrations.push_back({Topic::illustration, picture});
    for (auto target : source.targets) {
        if (target == 1) result.links.push_back({K::back, 0, "Back"});
        else if (target < 0) {
            const auto definition = paragraph(Topic::definition, -target);
            result.links.push_back({K::definition, -target, definition.text, definition});
        } else if (data.articles.contains(target)) {
            result.links.push_back({K::article, target, card(target).title});
        } else {
            // The shipped cards 127 and 129 reference an absent card 2.
            // Report the broken link without preventing reading its source.
            result.links.push_back({K::article, target,
                                    "Missing encyclopedia card " + std::to_string(target)});
        }
    }
    for (auto frame : source.frames) {
        result.paragraphs.push_back(paragraph(Topic::article, frame));
        if (const auto it = data.highlighted.find(frame); it != data.highlighted.end())
            for (const auto& word : it->second)
                if (const auto term = glossary_id(word))
                    result.links.push_back({K::definition, *term, word, paragraph(Topic::definition, *term)});
    }
    return result;
}

}  // namespace simant::resources
