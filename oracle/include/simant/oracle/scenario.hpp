#pragma once

#include <iosfwd>
#include <utility>
#include "simant/resources.hpp"
#include "simant/session.hpp"

namespace simant::oracle {

// Decode once. The logical session and renderer use the same databases.
struct Data {
    resources::Config config;
    resources::Database shared, graphics;
    explicit Data(const std::filesystem::path&);
    void prepare(Game&) const;
};

struct Scenario {
    using Boundary = std::pair<std::uint32_t, std::uint32_t>; // completed steps, idle passes
    SessionSeeds seeds{};
    std::uint32_t steps{}; // zero for live play
    std::vector<std::pair<Boundary, Command>> commands;
};

struct Json;
Scenario read_scenario(const Json&);
// Unattended application scripts may instead use absolute outer pass numbers.
using PassCommands = std::vector<std::pair<std::uint32_t, Command>>;
PassCommands read_pass_commands(const Json&);

struct Run {
    const Scenario& scenario;
    std::uint32_t completed{}, idle{};
    std::size_t next{};

    // True at the terminal after_step observation, before redraw.
    bool pass(Game&, std::ostream* snapshots);
};

}  // namespace simant::oracle
