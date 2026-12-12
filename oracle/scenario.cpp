#include "simant/oracle/scenario.hpp"
#include "simant/oracle/json.hpp"
#include "simant/oracle/snapshot.hpp"
#include <ostream>

namespace simant::oracle {
using Kind = Command::Kind;
namespace fs = std::filesystem;

Data::Data(const fs::path& path)
    : config(resources::read_config(path)), shared(resources::read_database(path, "SHARED")),
      graphics(resources::read_database(path, "HCEGANT")) {}

// initStuff / PrepareStrings (src/resources/game_strings.c). Logical IDs
// distinguish lists and their elements without storing any resource bytes.
void Data::prepare(Game& g) const {
    namespace res = simant::resources;
    if (config.mode != 8) throw Fault("logical-v2: expected VGA display mode V");
    auto& view = g.view;
    view.display_mode = i8::wrap(config.mode);
    const auto& sine = std::get<res::Sine>(shared.at(9, 1000).value).q15;
    for (std::size_t i = 0; i < sine.size(); ++i) g.sine[i] = i16::wrap(sine[i]);
    auto messages = [&](res::SignedWord id) {
        const auto& list = std::get<res::Strings>(shared.at(4, id).value).strings;
        if (list.empty() || list.size() > 255)
            throw Fault("invalid string count for SHARED " + std::to_string(id));
        return MessageList{u32::wrap(id) << 16, i16::wrap(static_cast<int>(list.size()))};
    };
    view.prompts = messages(1010);
    view.advice = messages(1020);
    auto& b = view.balloons;
    b.spider.messages = messages(1210);
    b.black.messages = messages(1220);
    b.red.messages = messages(1230);
    b.eggs.messages = messages(1240);
    b.queens.messages = messages(1250);
    b.resting.messages = messages(1260);

    const auto& edit = std::get<res::Window>(graphics.at(0, 0).value);
    const auto& rect = edit.objects.at(4).bounds;
    for (std::size_t i = 0; i < rect.size(); ++i) view.edit_rect[i] = i16::wrap(rect[i]);
    const auto& knob = std::get<res::Picture>(graphics.at(2, 1400).value).image;
    view.knob_size[0] = i16::wrap(knob.width);
    view.knob_size[1] = i16::wrap(knob.height);
}

namespace {
std::uint32_t natural(const Json& value, std::uint32_t max = UINT32_MAX) {
    auto n = value.integer();
    if (n < 0 || n > max) throw Fault("scenario integer out of range: " + std::to_string(n));
    return static_cast<std::uint32_t>(n);
}

i16 selection(const Json& value, std::initializer_list<std::string_view> names) {
    for (auto it = names.begin(); it != names.end(); ++it)
        if (*it == value.str()) return i16::wrap(it - names.begin());
    throw Fault("unknown selection: " + value.str());
}

Command command(const Json& row) {
    const auto& op = row.at("command").str();
    // logical_v2.prepare rejects extra command parameters.
    for (const auto& [key, value] : row.object()) {
        if (key == "command" || key == "after_step" || key == "idle_passes") continue;
        if ((op == "speed" || op == "plane") && key == op) continue;
        if ((op == "walk" || op == "dig") && (key == "x" || key == "y")) continue;
        if ((op == "open" || op == "close") && key == "window") continue;
        if (key == "mode" && (op == "map_mode" || (op == "open" && row.at("window").str() == "yard")))
            continue;
        throw Fault("unexpected parameter " + key + " for " + op);
    }
    if (op == "speed")
        return {Kind::speed, selection(row.at("speed"), {"slow", "normal", "fast", "ultra"})};
    if (op == "pause") return {Kind::pause};
    if (op == "silly") return {Kind::silly};
    if (op == "plane")
        return {Kind::plane, 1 + selection(row.at("plane"), {"surface", "black_nest", "red_nest"})};
    if (op == "map_mode")
        return {Kind::map_mode, 4 + selection(row.at("mode"), {"black_nest_scent", "black_trail_scent",
                                      "red_nest_scent", "red_trail_scent", "alarm_scent"})};
    if (op == "walk" || op == "dig")
        return {op == "walk" ? Kind::walk : Kind::dig, i16::wrap(natural(row.at("x"), 127)),
                i16::wrap(natural(row.at("y"), 63))};
    if (op == "open" || op == "close") {
        const auto& name = row.at("window").str();
        Window window;
        if (name == "history") window = Window::history;
        else if (name == "map") window = Window::map;
        else if (name == "yard") {
            if (auto* mode = row.find("mode"); mode && mode->str() != "yard")
                throw Fault("unsupported Yard mode: " + mode->str());
            window = Window::yard;
        } else throw Fault("unknown window: " + name);
        return {op == "open" ? Kind::open : Kind::close, 0, 0, window};
    }
    throw Fault("unsupported command: " + op);
}

}  // namespace

PassCommands read_pass_commands(const Json& rows) {
    PassCommands script;
    for (const auto& row : rows.array()) {
        const auto pass = natural(row.at("after_pass"));
        if (!script.empty() && pass < script.back().first) throw Fault("out-of-order after_pass");
        if (row.find("after_step") || row.find("idle_passes"))
            throw Fault("cannot combine after_pass with step timing");
        auto fields = row.object();
        fields.erase("after_pass");
        script.emplace_back(pass, command(Json{std::move(fields)}));
    }
    if (script.empty()) throw Fault("empty command script");
    return script;
}

Scenario read_scenario(const Json& scenario) {
    if (scenario.at("profile").str() != "logical-v2") throw Fault("expected profile logical-v2");
    const auto steps = natural(scenario.at("steps"), 999999);
    if (!steps) throw Fault("scenario requires at least one step");
    const auto& seeds = scenario.at("seeds");
    if (scenario.object().size() != 4 || seeds.object().size() != 3)
        throw Fault("unexpected logical-v2 scenario or seed fields");
    const auto& ticks = seeds.at("startup_ticks").array();
    SessionSeeds start{u16::wrap(natural(seeds.at("S"), UINT16_MAX)),
                       u32::wrap(natural(seeds.at("R"))), {}};
    if (ticks.size() != start.startup_ticks.size()) throw Fault("expected three startup ticks");
    for (std::size_t i = 0; i < ticks.size(); ++i)
        start.startup_ticks[i] = u32::wrap(natural(ticks[i]));
    const auto& commands = scenario.at("commands").array();
    if (commands.empty() || commands.front().object().size() != 2 ||
        commands.front().at("command").str() != "new_game" ||
        commands.front().at("game").str() != "quick")
        throw Fault("logical-v2 requires a fresh Quick Game");
    using Boundary = Scenario::Boundary;
    std::vector<std::pair<Boundary, Command>> script;
    for (std::size_t i = 1; i < commands.size(); ++i) {
        const auto& row = commands[i];
        const auto* delay = row.find("idle_passes");
        Boundary when{natural(row.at("after_step"), steps - 1), delay ? natural(*delay, 4096) : 0};
        if (!script.empty() && when < script.back().first)
            throw Fault("out-of-order command " + std::to_string(i));
        script.emplace_back(when, command(row));
    }
    return {start, steps, std::move(script)};
}

bool Run::pass(Game& g, std::ostream* snapshots) {
    const auto& script = scenario.commands;
    if (scenario.steps && idle > 4096) throw Fault("logical-v2: paused without a step");
    const Scenario::Boundary head{completed, idle};
    while (next < script.size()) {
        const auto& [when, cmd] = script[next];
        if (when < head) throw Fault("missed command " + std::to_string(next + 1));
        if (when != head) break;
        apply_command(g, cmd);
        // logical_v2.command_result requires a walk or dig to start.
        // processEdit may instead have centered, lifted or targeted an ant.
        if (cmd.kind == Kind::walk || cmd.kind == Kind::dig) {
            const i16 requested = cmd.kind == Kind::dig ? i16{2} : i16{0};
            if (g.player.command != requested || g.player.move != 1)
                throw Fault("processEdit did not admit command " + std::to_string(next + 1));
        }
        ++next;
    }
    if (begin_pass(g)) {
        ++completed;
        if (snapshots) {
            *snapshots << snapshot(g, completed) << '\n';
            if (!*snapshots) throw Fault("snapshot write failed");
        }
        if (scenario.steps && completed == scenario.steps) {
            if (next != script.size()) throw Fault("unapplied command " + std::to_string(next + 1));
            return true;
        }
        if (!scenario.steps && g.schedule.open(Window::end_game)) return true;
        idle = 0;
    } else ++idle;
    finish_pass(g);
    return false;
}

}  // namespace simant::oracle
