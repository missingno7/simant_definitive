#include "canonical.hpp"
#include <simant/decode_content.hpp>

#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <sstream>

namespace {
using namespace simant::resources;
namespace fs = std::filesystem;

void compare(std::istream& fixture, const std::string& key, View data) {
    std::string expected;
    std::getline(fixture, expected);
    std::ostringstream actual;
    actual << key << ' ' << data.size() << ' ' << std::hex << std::setw(16)
           << std::setfill('0') << fnv1a64(data);
    if (expected != actual.str())
        throw std::runtime_error("expected " + expected + ", decoded " + actual.str());
}

void verify(const fs::path& directory) {
    std::ifstream fixture(RESOURCE_MANIFEST);
    if (!fixture) throw std::runtime_error("cannot open " RESOURCE_MANIFEST);
    std::size_t count = 0;
    for (const auto* name : {"HCEGANT", "SHARED", "SOUND"}) {
        const auto db = read_database(directory, name);
        for (const auto& record : db.records) {
            const auto& key = record.key;
            compare(fixture, key.database + " " + std::to_string(key.kind) + " " +
                    std::to_string(key.id), canonical_bytes(record.value));
            if (&db.at(key.kind, key.id) != &record)
                throw std::runtime_error("lookup disagrees with enumeration");
            ++count;
        }
    }
    if (count != 840) throw std::runtime_error("expected 840 active records");
    for (unsigned n = 1; n <= 4; ++n)
        compare(fixture, "DECODED FONT" + std::to_string(n) + " -",
                canonical_bytes(read_font(directory, n)));
    compare(fixture, "DECODED SIMANT.CFG -", canonical_bytes(read_config(directory)));

    // Include bytes outside decoded records (inactive rows, tails and ancillary
    // files). Only the integration test requires the entire locked distribution.
    for (const auto* name : {"FONT1", "FONT2", "FONT3", "FONT4", "HCEGANT.DAT", "HCEGANT.NDX",
                             "INFO.EXE", "INSTALL.EXE", "RALLOC.DMP", "READ.ME", "SHARED.DAT",
                             "SHARED.NDX", "SIMANT.CFG", "SIMANT.EXE", "SOUND.DAT", "SOUND.NDX"}) {
        std::ifstream file(directory / name, std::ios::binary);
        if (!file) throw std::runtime_error("missing file " + (directory / name).string());
        Bytes data(std::istreambuf_iterator<char>(file), {});
        compare(fixture, std::string("FILE ") + name + " -", data);
    }
    std::string extra;
    if (std::getline(fixture, extra) || !fixture.eof())
        throw std::runtime_error("expected end of resource manifest");
    std::cout << "Matched 840 records, 4 fonts, configuration and 16 file identities\n";
}
} // namespace

int main() {
    const char* assets = std::getenv("SIMANT_ASSETS");
    if (!assets) {
        std::cout << "Skipping original resource comparison. Set SIMANT_ASSETS to the original files.\n";
        return 77;
    }
    try {
        if (!*assets) throw std::runtime_error("SIMANT_ASSETS is empty");
        verify(assets);
        const auto content = decode_content(read_database(assets, "SHARED"),
                                            read_database(assets, "HCEGANT"));
        if (information_card(*content, 128).title.text != "Top Card" || content->paragraphs.empty() ||
            content->lists.at(1900).empty() || content->articles.at(160).frames.empty())
            throw std::runtime_error("incomplete game text");
        if (glossary_id("  chitin") != 910 || glossary_id("unknown"))
            throw std::runtime_error("incorrect glossary link");
        try {
            (void)information_card({}, 128);
            throw std::logic_error("accepted missing card");
        } catch (const std::runtime_error&) {}
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
