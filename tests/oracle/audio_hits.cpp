#include "simant/oracle/json.hpp"
#include "simant/presentation.hpp"
#include "simant/oracle/scenario.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>

using namespace simant;

int main() try {
    const auto* assets = std::getenv("SIMANT_ASSETS");
    const auto* captures = std::getenv("SIMANT_SCENARIOS");
    if (!assets || !captures) return 77;
    const std::filesystem::path root(captures);
    const auto results = oracle::read_json(root / "results.json");
    const oracle::Data data(assets);
    int failures = 0;
    std::size_t hits = 0;
    for (const auto& [name, entry] : results.at("cases").object()) {
        const auto dir = root / name;
        const auto scenario = oracle::read_scenario(oracle::read_json(dir / "scenario.json"), data);
        Game g;
        data.prepare(g);
        AudioTrace trace;
        g.audio_trace = &trace;
        oracle::start(g, scenario);
        oracle::Run run{scenario};
        std::map<std::string, std::uint32_t> actual, expected;
        for (;;) {
            const auto before = run.completed;
            const bool last = run.pass(g, nullptr);
            for (const auto& request : trace.calls)
                actual.try_emplace(std::string(request.api), before);
            trace.calls.clear();
            g.audio.clear();
            if (last) break;
        }
        // logical_observer.inc records only the first entry, numbered by
        // completed DoAntSim returns. logical.log contains no audio dispatches.
        std::ifstream log(dir / "logical-hits.log");
        if (!log) throw Fault("missing logical-hits.log for " + name);
        std::string probe;
        std::uint32_t step;
        while (log >> step >> probe) {
            if (!probe.starts_with("fn:")) continue;
            const auto api = probe.substr(3);
            if (api.starts_with("snd_") || api.starts_with("myBeginSound") ||
                api == "myBeginSong" || api == "StopSong" || api == "mySoundIsDone" ||
                api == "mySongIsDone" || api == "TryAntTheme" || api == "MakeBark" ||
                api == "myServiceSong" || api == "MusicInit")
                expected.emplace(api, step);
        }
        if (!log.eof()) throw Fault("invalid logical-hits.log for " + name);
        if (expected != actual) {
            ++failures;
            for (const auto& [api, n] : expected)
                if (!actual.contains(api) || actual.at(api) != n)
                    std::cerr << name << " expected " << api << " at " << n << '\n';
            for (const auto& [api, n] : actual)
                if (!expected.contains(api) || expected.at(api) != n)
                    std::cerr << name << " actual " << api << " at " << n << '\n';
        }
        hits += expected.size();
    }
    std::cout << hits << " first hits, " << failures << " divergent scenarios\n";
    return failures;
} catch (const std::exception& e) {
    std::cerr << "audio hits: " << e.what() << '\n';
    return 1;
}
