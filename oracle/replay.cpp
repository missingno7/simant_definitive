#include "simant/oracle/scenario.hpp"
#include "simant/oracle/json.hpp"

#include <cstdlib>
#include <iostream>

int main(int argc, char** argv) {
    simant::oracle::Scenario scenario;
    simant::oracle::Run run{scenario};
    simant::Game g;
    try {
        if (argc != 2) throw simant::Fault("usage: replay SCENARIO.json (set SIMANT_ASSETS)");
        const auto* assets = std::getenv("SIMANT_ASSETS");
        if (!assets || !*assets) throw simant::Fault("set SIMANT_ASSETS to the original game directory");
        const simant::oracle::Data data(assets);
        data.prepare(g);
        scenario = simant::oracle::read_scenario(simant::oracle::read_json(argv[1]), data);
        simant::oracle::start(g, scenario);
        while (!run.pass(g, &std::cout)) g.audio.requests.clear();
        std::cout.flush();
        if (!std::cout) throw simant::Fault("snapshot write failed");
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "replay after " << run.completed << " steps at T=" << g.schedule.clock.tick.raw()
                  << ": " << e.what() << '\n';
        return 1;
    }
}
