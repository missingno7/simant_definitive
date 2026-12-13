#pragma once

#include <functional>
#include <iosfwd>
#include <memory>
#include <utility>
#include "simant/resources.hpp"
#include "simant/session.hpp"

namespace simant::oracle {

// Decode once. The logical session and renderer use the same databases.
struct Data {
    std::filesystem::path directory;
    resources::Config config;
    resources::Database shared, graphics;
    explicit Data(const std::filesystem::path&);
    void prepare(Game&) const;
};

struct Scenario {
    using Boundary = std::pair<std::uint32_t, std::uint32_t>; // completed steps, idle passes
    SessionSeeds seeds{};
    std::uint32_t steps{}; // zero for live play
    i16 game{game_type::quick};
    std::vector<std::pair<Boundary, Command>> commands;
    // The one file a scenario saves and loads (A.ANT in the profile), kept in
    // memory. Save and load commands borrow it.
    std::shared_ptr<SaveBytes> slot;
};

struct Json;
Scenario read_scenario(const Json&, const Data&);
// Logical-v2 values attainable with the decoded warning bars and triangles.
std::vector<Command> control_choices(const Data&, Command::Kind);
// Includes postconditions. A caller that wants to skip rejected commands
// must dispatch on a trial state and discard it on NotAdmitted.
struct NotAdmitted : Fault { using Fault::Fault; };
void dispatch(Game&, const Command&, std::size_t index);
// Start the scenario's game from its seeds through the chooser.
void start(Game&, const Scenario&);
// Unattended application scripts may instead use absolute outer pass numbers.
using PassCommands = std::vector<std::pair<std::uint32_t, Command>>;
PassCommands read_pass_commands(const Json&);

struct Run {
    const Scenario& scenario;
    std::uint32_t completed{}, idle{};
    std::size_t next{};
    bool redrawn{};

    // True at the terminal after_step observation, before redraw.
    bool pass(Game&, std::ostream* snapshots,
              const std::function<void(const Command*)>& end_dialog = {});
};

}  // namespace simant::oracle
