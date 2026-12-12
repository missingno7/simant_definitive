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
    std::map<i16, const Card*> cards;
    std::map<i16, std::size_t> resume;
    for (const auto* source : {&shared, &graphics}) {
        for (const auto& record : source->records) {
            const auto id = i16::wrap(record.key.id);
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
                auto& text = content->paragraphs[i16::wrap(record.key.id)];
                text.assign(bytes.begin(), bytes.end());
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
                card.illustrations.push_back(i16::wrap(pic->bitmap));
                for (const auto& link : pic->links) card.targets.push_back(i16::wrap(link.target));
            } else {
                const auto& frames = std::get<CardText>(chunk.body).frames;
                offset += 4 + 10 + 2 * frames.size();
                auto next = offset;
                for (auto frame : frames) {
                    card.frames.push_back(i16::wrap(frame));
                    if (auto it = resume.find(card.frames.back()); it != resume.end()) next = it->second;
                }
                if (next != offset) break;
            }
        }
    }
    simant::prepare_session(g, std::move(content), sine);
}

void prepare_session(Game& g, const std::filesystem::path& directory) {
    prepare_session(g, read_database(directory, "SHARED"), read_database(directory, "HCEGANT"));
}

}  // namespace simant::resources
