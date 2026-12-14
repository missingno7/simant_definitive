#include "canonical.hpp"
#include <simant/winhelp.hpp>

#include "../../tests/check.hpp"
#include "../src/reader.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <set>

namespace {
using namespace simant::resources;
namespace fs = std::filesystem;

void rejects(auto operation) {
    try {
        operation();
        simant_test::fail(__FILE__, __LINE__, "expected resources::Error");
    } catch (const Error& e) {
        CHECK(e.file.filename() == "SIMANT.HLP");
        CHECK(!e.expected.empty());
    }
}

void verify(const std::vector<HelpTopic>& topics) {
    CHECK(topics.size() == 339);
    std::set<std::uint32_t> contexts;
    std::set<std::string> pictures, keywords;
    unsigned mapped = 0, references = 0, paragraphs = 0, bold = 0, tabs = 0;
    unsigned jumps = 0, popups = 0, images = 0, browse = 0;
    std::vector<std::size_t> terms;
    Bytes decoded;
    auto append = [&](const std::string& text) {
        CHECK(!text.empty());
        for (char c : text) {
            const auto byte = static_cast<Byte>(c);
            CHECK(byte >= 32 && byte != 127);
            CHECK(decoded.empty() || decoded.back() != 0xc2 || byte >= 0xa0);
            decoded.push_back(byte);
        }
    };
    for (const auto& topic : topics) {
        if (!topic.contexts.empty()) ++mapped;
        for (auto context : topic.contexts) {
            CHECK(context == topic.id);
            CHECK(contexts.insert(context).second);
        }
        if (topic.next) {
            CHECK(*topic.next < topics.size());
            ++browse;
        }
        if (topic.previous) CHECK(*topic.previous < topics.size());
        append(topic.title);
        decoded.push_back(0);
        for (const auto& keyword : topic.keywords) {
            keywords.insert(keyword);
            ++references;
            append(keyword);
            decoded.push_back(0);
        }
        decoded.push_back(0);
        CHECK(!topic.paragraphs.empty());
        for (const auto& paragraph : topic.paragraphs) {
            ++paragraphs;
            for (const auto& run : paragraph) {
                if (run.link) {
                    CHECK(run.link->target < topics.size());
                    if (run.link->popup) {
                        ++popups;
                        CHECK(run.kind == HelpRun::Kind::picture);
                    } else {
                        ++jumps;
                        if (topic.id == 0x317) terms.push_back(run.link->target);
                    }
                }
                switch (run.kind) {
                case HelpRun::Kind::text:
                    append(run.value);
                    if (run.bold) ++bold;
                    break;
                case HelpRun::Kind::picture:
                    CHECK(run.value.starts_with("bm"));
                    pictures.insert(run.value);
                    ++images;
                    break;
                case HelpRun::Kind::tab:
                    CHECK(run.value.empty());
                    decoded.push_back('\t');
                    ++tabs;
                    break;
                }
            }
            decoded.push_back('\n');
        }
    }
    CHECK(mapped == 337 && contexts.size() == 337);
    CHECK(keywords.size() == 128 && references == 196);
    CHECK(jumps == 369 && popups == 11 && browse == 212);
    CHECK(images == 65 && pictures.size() == 63);
    CHECK(paragraphs == 1636 && bold == 341 && tabs == 16);

    // Check both the authored index order and the independent browse chain.
    CHECK(terms.size() == 58);
    for (std::size_t i = 0; i < terms.size(); ++i) {
        if (terms[i] >= topics.size()) continue; // already reported above
        const auto& term = topics[terms[i]];
        CHECK(term.contexts.size() == 1 && term.contexts.front() == 0x103 + i);
        if (i) CHECK(term.previous == terms[i-1]);
        else CHECK(!term.previous);
        if (i+1 < terms.size()) CHECK(term.next == terms[i+1]);
        else CHECK(!term.next);
    }
    // Independently computed from winhelp.py's expanded records and keyword
    // leaves. NUL after each title, keyword and keyword list, LF per paragraph.
    CHECK(fnv1a64(decoded) == 0xabf8fdf1260ea5a9ull);
}

// Locate a directory entry in this edition to corrupt one field at a time.
std::size_t stream_position(View data, std::string name) {
    name.push_back(0);
    auto it = std::search(data.begin(), data.end(), name.begin(), name.end());
    if (it == data.end()) throw std::runtime_error("missing test stream " + name);
    auto offset = static_cast<std::size_t>(it - data.begin()) + name.size();
    return detail::Reader{data, "SIMANT.HLP"}.from(offset).le32() + 9u;
}

void malformed(const fs::path& file) {
    auto bytes = detail::load(file);
    auto damage = [&](std::size_t offset) {
        auto& byte = bytes.at(offset);
        byte ^= 0x80;
        rejects([&] { decode_winhelp(bytes); });
        byte ^= 0x80;
    };
    damage(stream_position(bytes, "|TOPIC") + 12 + 16); // title text offset
    damage(stream_position(bytes, "|Phrases") + 4);
    damage(stream_position(bytes, "|TOMAP") + 18 * 4); // first glossary target
    damage(stream_position(bytes, "|KWDATA"));
    damage(stream_position(bytes, "|CTXOMAP") + 2);
    bytes.pop_back();
    rejects([&] { decode_winhelp(bytes); });
}
} // namespace

int main(int argc, char** argv) {
    try {
        rejects([] { decode_winhelp({}); });
        const char* assets = std::getenv("SIMANT_WINDOWS_ASSETS");
        const fs::path directory = assets ? assets : (argc > 1 ? argv[1] : "assets/windows");
        const auto file = directory / "SIMANT.HLP";
        if (!fs::exists(file)) {
            rejects([&] { read_winhelp(directory); });
            std::cout << "Skipping Windows Help comparison. Missing " << file
                      << ". Set SIMANT_WINDOWS_ASSETS to its directory.\n";
            return simant_test::failures ? 1 : 77;
        }
        verify(read_winhelp(directory));
        malformed(file);
        return simant_test::result();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
