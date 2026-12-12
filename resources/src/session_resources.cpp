#include "simant/session_resources.hpp"
#include "simant/content.hpp"

#include <algorithm>

namespace simant::resources {

void prepare_session(Game& g, const Database& shared, const Database& graphics) {
    const auto& words = std::get<Sine>(shared.at(9, 1000).value).q15;
    Array<i16, 64> sine;
    for (std::size_t i = 0; i < sine.size(); ++i) sine[i] = i16::wrap(words[i]);
    auto content = std::make_shared<Content>();
    std::map<i16, const Style*> styles;
    for (const auto* source : {&shared, &graphics}) {
        for (const auto& record : source->records) {
            const auto id = i16::wrap(record.key.id);
            if (record.key.kind == 17) {
                auto& card = content->articles[id];
                for (const auto& chunk : std::get<Card>(record.value).chunks) {
                    if (const auto* pic = std::get_if<CardPicture>(&chunk.body)) {
                        card.illustrations.push_back(i16::wrap(pic->bitmap));
                        for (const auto& link : pic->links) card.targets.push_back(i16::wrap(link.target));
                    } else {
                        for (auto frame : std::get<CardText>(chunk.body).frames)
                            card.frames.push_back(i16::wrap(frame));
                    }
                }
            }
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
                auto& text = content->paragraphs[i16::wrap(record.key.id)];
                text.assign(bytes.begin(), bytes.end());
                while (!text.empty() && text.back() == '\0') text.pop_back();
            }
            if (record.key.kind != 4) continue;
            auto& lines = content->lists[i16::wrap(record.key.id)];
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
            text.erase(pos, end - pos);
        }
    }
    simant::prepare_session(g, std::move(content), sine);
}

void prepare_session(Game& g, const std::filesystem::path& directory) {
    prepare_session(g, read_database(directory, "SHARED"), read_database(directory, "HCEGANT"));
}

}  // namespace simant::resources
