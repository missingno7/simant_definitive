#include "headless.hpp"
#include "simant/oracle/json.hpp"
#include "simant/oracle/scenario.hpp"
#include "simant/oracle/snapshot.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace simant;

int main(int argc, char** argv) try {
    const auto* assets = std::getenv("SIMANT_ASSETS");
    if (argc != 2 || !assets) throw Fault("expected a recording and SIMANT_ASSETS");
    const std::filesystem::path file(argv[1]);
    const oracle::Data data(assets);
    const auto script = oracle::read_scenario(oracle::read_json(file), data);
    const auto name = file.parent_path().filename();
    const bool observe = name == "quick-views" || name == "health-warnings" ||
                         name == "colony-weights" || name == "full-loss" || name == "experimental-subtypes";

    // The existing replayer is the unobserved control. Its save buffer and
    // both random streams are independent from the public driver.
    oracle::Run run{script};
    auto baseline = std::make_unique<Game>();
    data.prepare(*baseline);
    oracle::start(*baseline, script);
    std::string observed;
    auto after_step = [&](const Game& g, std::uint32_t step) {
        observed = oracle::snapshot(g, step) + '\n';
        std::cout << observed;
    };
    auto after_pass = [&](const Game& g, std::uint32_t completed) {
        std::ostringstream plain;
        const bool done = run.pass(*baseline, observe ? &plain : nullptr);
        if (completed != run.completed || done != (completed == script.steps))
            throw Fault("pass boundary differs from replay");
        if (observe && observed != plain.str()) throw Fault("snapshot changed after observation");
        observed.clear();
        if (g.sim != baseline->sim || g.runtime != baseline->runtime)
            throw Fault("RNG differs at step " + std::to_string(completed));
        auto same = [](const AudioRequest& a, const AudioRequest& b) {
            return a.api == b.api && a.args == b.args && a.count == b.count && a.music == b.music &&
                   a.effects == b.effects && a.tick == b.tick;
        };
        if (!std::ranges::equal(g.audio.requests, baseline->audio.requests, same))
            throw Fault("audio differs at step " + std::to_string(completed));
        baseline->audio.requests.clear();
    };
    headless::play(assets, script.seeds, script.game, script.commands, script.steps,
                   observe, after_step, after_pass);
    std::cout.flush();
    if (!std::cout) throw Fault("snapshot output failed");
    return 0;
} catch (const std::exception& e) {
    std::cerr << "headless: " << e.what() << '\n';
    return 1;
}
