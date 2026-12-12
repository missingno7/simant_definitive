#include "simant/oracle/scenario.hpp"
#include "simant/oracle/json.hpp"
#include "simant/oracle/snapshot.hpp"
#include <algorithm>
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
    // win_toggle_zoom / win_constrain_drag_rect (src/window/move_resize.c).
    // On VGA the move to (0, menu bottom) rounds to zero on both grids.
    // menu_layout_bar uses the planar 14-pixel font plus 3.
    // win_Recalc keeps object 4's insets when the frame expands.
    const i16 gx = i16::wrap(edit.grid_x), gy = i16::wrap(edit.grid_y);
    const i16 left = i16::wrap(edit.bounds[0]), top = i16::wrap(edit.bounds[1]);
    if (gx <= 0 || gy <= 0 || left < 0 || left >= gx || top <= 17 || top - 17 >= gy)
        throw Fault("logical-v2: unsupported VGA Edit zoom geometry");
    view.alternate_edit_rect = view.edit_rect;
    view.alternate_edit_rect[2] += (640 - i16::wrap(edit.bounds[2])) / gx * gx;
    view.alternate_edit_rect[3] += (480 - i16::wrap(edit.bounds[3])) / gy * gy;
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

// logical_v2.prepare and code. The only file slot belongs to this replay.
struct Script {
    i16 game;
    i16 tool{};
    SaveBytes* saved{}; // the scenario's one file, absent in pass scripts
    bool save_seen{}, load_seen{};

    Command parse(const Json& row);
};

Command Script::parse(const Json& row) {
    const auto& op = row.at("command").str();
    auto fields = [&](std::initializer_list<std::string_view> allowed) {
        for (const auto& [key, value] : row.object()) {
            if (key == "command" || key == "after_step" || key == "idle_passes") continue;
            if (std::find(allowed.begin(), allowed.end(), key) == allowed.end())
                throw Fault("unexpected parameter " + key + " for " + op);
        }
    };
    if (op == "new_game" && row.find("on_game_over") == nullptr && !saved) {
        fields({"game"});
        game = selection(row.at("game"), {"tutorial","quick","full","experimental"});
        tool = 0;
        return {Kind::new_game,game};
    }
    if (op == "new_game") {
        fields({"game", "on_game_over"});
        if (row.at("game").str() != "quick" || !row.at("on_game_over").boolean())
            throw Fault("expected Quick at the end-game chooser");
        return {Kind::new_game, game_type::quick};
    }
    if (op == "save" || op == "load") {
        if (!saved) {
            fields({"path"});
            const auto& file = row.at("path").str();
            if (file.size() != 5 || file.substr(1) != ".ANT" || file[0] < 'A' || file[0] > 'H')
                throw Fault("expected slot A.ANT through H.ANT");
            Command c{op == "load" ? Kind::load : Kind::save, i16::wrap(file[0]-'A')};
            c.file_select = true;
            return c;
        }
        if (row.at("path").str() != "A.ANT") throw Fault("expected A.ANT");
        Command c{Kind::save};
        if (op == "save") {
            fields({"path"});
            if (save_seen) throw Fault("duplicate save");
            save_seen = true;
        } else {
            fields({"path", "discard"});
            if (!save_seen || load_seen || !row.at("discard").boolean())
                throw Fault("expected one discard-and-load after save");
            load_seen = true;
            c.kind = Kind::load;
        }
        c.buffer = saved;
        c.file_select = true;
        return c;
    }
    if (op == "speed") {
        fields({"speed"});
        return {Kind::speed, selection(row.at("speed"), {"slow", "normal", "fast", "ultra"})};
    }
    if (op == "plane") {
        fields({"plane"});
        if (row.at("plane").str() == "yard") return {Kind::yard_mode, 0};
        return {Kind::plane, 1 + selection(row.at("plane"), {"surface", "black_nest", "red_nest"})};
    }
    if (op == "map_mode") {
        fields({"mode"});
        return {Kind::map_mode, 4 + selection(row.at("mode"), {"black_nest_scent", "black_trail_scent",
                                      "red_nest_scent", "red_trail_scent", "alarm_scent"})};
    }
    if (op == "open" || op == "close") {
        const auto& name = row.at("window").str();
        if (op == "open" && name == "yard") {
            fields({"window", "mode"});
            Command c{Kind::yard_mode};
            if (auto* mode = row.find("mode"))
                c.value = selection(*mode, {"yard", "house", "strategic", "graphic"});
            return c;
        }
        fields({"window"});
        Kind kind = Kind::close;
        if (op == "open") kind = Kind::open;
        if (name == "history") return {kind, 0, 0, Window::history};
        if (name == "map") return {kind, 0, 0, Window::map};
        if (name == "yard") return {kind, 0, 0, Window::yard};
        if (op == "open") {
            if (name == "edit") return {Kind::open_view, 0, 0, Window::edit};
            if (name == "behavior") return {Kind::open_view, 0, 0, Window::behavior};
            if (name == "caste") return {Kind::open_view, 0, 0, Window::caste};
        }
        throw Fault("unsupported " + op + " window: " + name);
    }
    if (op == "behavior" || op == "caste") {
        fields({"preset"});
        const auto& value = row.at("preset");
        if (std::holds_alternative<std::string>(value.value) && value.str() == "automatic")
            return {op == "behavior" ? Kind::behavior_automatic : Kind::caste_automatic, 1};
        return {op == "behavior" ? Kind::behavior_preset : Kind::caste_preset,
                i16::wrap(natural(value, 2))};
    }
    if (op == "caste_weights") {
        fields({"weights"});
        const auto& weights = row.at("weights").array();
        if (weights.size() != 3 || natural(weights[0]) != 65535 || natural(weights[1]) || natural(weights[2]))
            throw Fault("expected reproductive apex");
        Command c{Kind::caste_weights};
        c.weights[0] = 65535;
        return c;
    }
    if (op == "recruit") {
        fields({"count"});
        const auto count = natural(row.at("count"));
        if (!saved && (count == 5 || count == 10)) return {Kind::recruit, i16::wrap(count)};
        if (count != 1000) throw Fault("expected recruit count 1000");
        return {Kind::recruit, 1000};
    }
    if (op == "tool") {
        fields({"tool"});
        if (game != game_type::experimental) throw Fault("tool requires Experimental");
        tool = 1 + selection(row.at("tool"), {"wall", "dig", "ant", "food", "scent", "kill"});
        return {Kind::experiment_select_tool, tool};
    }
    if ((op == "place_queen" || op == "transfer_patch" || op == "mating_flight" ||
         op == "queen_become_worker") && game != game_type::full)
        throw Fault(op + " requires Full Game");
    if (op == "place_queen" || op == "transfer_patch") {
        fields({"x", "y"});
        return {op == "place_queen" ? Kind::yard_place_queen : Kind::yard_transfer_patch,
                i16::wrap(natural(row.at("x"), 11)), i16::wrap(natural(row.at("y"), 15))};
    }
    auto tile = [&](Kind kind) {
        fields({"x", "y"});
        return Command{kind, i16::wrap(natural(row.at("x"), 127)), i16::wrap(natural(row.at("y"), 63))};
    };
    if (op == "experiment") {
        constexpr Kind actions[] = {Kind::experiment_wall, Kind::experiment_dig, Kind::experiment_add_ant,
                                    Kind::experiment_add_food, Kind::experiment_scent, Kind::experiment_kill};
        if (!tool) throw Fault("experiment requires a selected tool");
        return tile(actions[tool.raw() - 1]);
    }
    if (op == "walk") return tile(Kind::walk);
    if (op == "dig") return tile(Kind::dig);
    if (op == "pick_up") return tile(Kind::pick_up);
    if (op == "drop") return tile(Kind::drop);
    if (op == "attack") return tile(Kind::attack);
    if (op == "request_food") return tile(Kind::request_food);
    if (op == "exchange") return tile(Kind::exchange);
    fields({});
    if (op == "exchange_begin_or_cancel") return {Kind::exchange_begin_or_cancel};
    if (op == "queen_become_worker") return {Kind::queen_become_worker};
    if (op == "mating_flight") return {Kind::yard_mating_flight};
    if (!saved && op == "score") return {Kind::score};
    if (!saved && op == "alarm_toggle") return {Kind::alarm_toggle};
    if (!saved && op == "map_help") return {Kind::help, 0, 0, Window::map};
    if (!saved && op == "population") return {Kind::population};
    if (!saved && op == "kill_black_colony") {
        Command c{Kind::cheat};
        c.cheat = Cheat::kill_black_colony;
        return c;
    }
    if (op == "focus_player") return {Kind::focus_player};
    if (op == "pause") return {Kind::pause};
    if (op == "silly") return {Kind::silly};
    throw Fault("unsupported command: " + op);
}

// logical_observer.inc::boundary and logical_v2.command_result. A translated
// Edit selection may take a different branch or be ignored. Reject either.
void dispatch(Game& g, const Command& c, std::size_t index) {
    const auto& p = g.player;
    const auto& v = g.view;
    const auto& s = g.schedule;
    auto require = [&](bool ok) {
        if (!ok) throw Fault("logical-v2: command " + std::to_string(index) + " not admitted");
    };
    auto front = [&](Window w) { return !s.windows.empty() && s.windows.front() == w; };
    auto visible = [&](i16 x, i16 y) {
        return x >= v.origin[0] && x < v.origin[0] + v.columns &&
               y >= v.origin[1] && y < v.origin[1] + v.rows;
    };
    const i16 plane = v.plane;
    const i16 tool = g.controls.tool;
    const i16 queens = g.black.stored_queens;
    const i16 paused = g.clocks.paused;
    const i16 mode = v.mode;
    const i16 silly = g.controls.silly;
    i16 requested = -1;
    switch (c.kind) {
    case Kind::walk: requested = 0; break;
    case Kind::pick_up: case Kind::drop: requested = 1; break;
    case Kind::dig: requested = 2; break;
    case Kind::attack: requested = 3; break;
    case Kind::request_food: requested = 4; break;
    case Kind::focus_player: require(front(Window::edit)); break;
    case Kind::queen_become_worker:
        require(p.type == 0x40 && !p.nest_started && p.plane == 2 && p.y >= 3);
        [[fallthrough]];
    case Kind::exchange_begin_or_cancel: case Kind::recruit: require(!p.mode); break;
    case Kind::yard_mating_flight: require(front(Window::yard) && !g.black.fly_away); break;
    case Kind::yard_place_queen: require(front(Window::yard) && queens > 0); break;
    case Kind::yard_transfer_patch: require(front(Window::yard)); break;
    case Kind::experiment_select_tool: require(front(Window::edit)); break;
    case Kind::behavior_preset: case Kind::behavior_automatic: require(front(Window::behavior)); break;
    case Kind::caste_preset: case Kind::caste_automatic: case Kind::caste_weights:
        require(front(Window::caste)); break;
    default: break;
    }
    const bool experiment = c.kind >= Kind::experiment_wall && c.kind <= Kind::experiment_kill;
    if (requested >= 0 || experiment || c.kind == Kind::exchange) {
        require(s.open(Window::edit) && visible(c.value, c.y) &&
                plane >= (c.kind == Kind::dig ? i16{2} : i16{1}) && c.value < (plane == 1 ? i16{128} : i16{64}) &&
                tool == (c.kind == Kind::exchange ? game_tool::life_transfer : game_tool::normal) &&
                experiment == (g.type == game_type::experimental) &&
                (experiment ? front(Window::edit) : !p.mode));
    }
    apply_command(g, c);
    if (requested >= 0) {
        i16 x = c.value;
        if (plane >= 2 && c.y < 2) x = std::clamp(x, i16{1}, i16{62});
        require(p.command == requested && p.move == 1 && p.goal_plane == plane &&
                p.goal_x == x && p.goal_y == c.y);
    }
    const auto& a = g.controls;
    switch (c.kind) {
    case Kind::speed: require(g.clocks.speed == c.value); break;
    case Kind::pause: require(g.clocks.paused == (paused ^ 1)); break;
    case Kind::silly: require(a.silly == (silly ^ 1)); break;
    case Kind::plane: require(v.plane == c.value && v.mode == c.value); break;
    case Kind::map_mode: require(v.mode == (mode == c.value ? i16{1} : c.value)); break;
    case Kind::open: case Kind::open_view: require(s.open(c.window)); break;
    case Kind::close: require(!s.open(c.window)); break;
    case Kind::yard_mode:
        require(s.open(Window::yard) && !v.mode && !v.plane && v.yard_mode == c.value); break;
    case Kind::focus_player:
        require(g.type != game_type::experimental && v.plane == p.plane && visible(p.x, p.y)); break;
    case Kind::exchange_begin_or_cancel:
        require((tool == -1 && a.tool == 10) || (tool == 10 && a.tool == -1)); break;
    case Kind::exchange: require(a.tool == game_tool::normal); break;
    case Kind::queen_become_worker: require(p.nest_started && p.type == 0x10 && p.plane == 2); break;
    case Kind::experiment_select_tool: require(a.experimental_tool == c.value); break;
    case Kind::behavior_preset: require(!a.activity.automatic && a.activity.preset == c.value); break;
    case Kind::behavior_automatic: require(a.activity.automatic == 1); break;
    case Kind::caste_preset: require(!a.caste.automatic && a.caste.preset == c.value); break;
    case Kind::caste_automatic: require(a.caste.automatic == 1); break;
    case Kind::caste_weights:
        require(!a.caste.automatic && !a.ideal_caste[0] && !a.ideal_caste[1] &&
                a.ideal_caste[2] == 50 && a.ideal_caste[3] == 50); break;
    case Kind::yard_mating_flight: require(g.black.fly_away == 200); break;
    case Kind::yard_place_queen:
        require(v.yard[0] == c.value && v.yard[1] == c.y && g.black.stored_queens == queens - 1); break;
    case Kind::yard_transfer_patch: require(g.yard.patch[0] == c.value && g.yard.patch[1] == c.y); break;
    case Kind::save: require(!g.dirty && !c.buffer->empty()); break;
    case Kind::load: require(!g.dirty && g.clocks.paused == 1); break;
    default: break;
    }
}

}  // namespace

PassCommands read_pass_commands(const Json& rows) {
    PassCommands script;
    Script parser{game_type::quick};
    for (const auto& row : rows.array()) {
        const auto pass = natural(row.at("after_pass"));
        if (!script.empty() && pass < script.back().first) throw Fault("out-of-order after_pass");
        if (row.find("after_step") || row.find("idle_passes"))
            throw Fault("cannot combine after_pass with step timing");
        auto fields = row.object();
        fields.erase("after_pass");
        script.emplace_back(pass, parser.parse(Json{std::move(fields)}));
    }
    if (script.empty()) throw Fault("empty command script");
    return script;
}

Scenario read_scenario(const Json& scenario) {
    if (scenario.at("profile").str() != "logical-v2") throw Fault("expected profile logical-v2");
    const auto steps = natural(scenario.at("steps"), 999999);
    if (!steps) throw Fault("scenario requires at least one step");
    const auto& seeds = scenario.at("seeds");
    const auto* description = scenario.find("description");
    if (description) (void)description->str();
    if (scenario.object().size() != (description ? 5u : 4u) || seeds.object().size() != 3)
        throw Fault("unexpected logical-v2 scenario or seed fields");
    const auto& ticks = seeds.at("startup_ticks").array();
    SessionSeeds start{u16::wrap(natural(seeds.at("S"), UINT16_MAX)),
                       u32::wrap(natural(seeds.at("R"))), {}};
    if (ticks.size() != start.startup_ticks.size()) throw Fault("expected three startup ticks");
    for (std::size_t i = 0; i < ticks.size(); ++i)
        start.startup_ticks[i] = u32::wrap(natural(ticks[i]));
    const auto& commands = scenario.at("commands").array();
    if (commands.empty() || commands.front().object().size() != 2 ||
        commands.front().at("command").str() != "new_game")
        throw Fault("logical-v2 requires a fresh game");
    Scenario result{start, steps,
                    selection(commands.front().at("game"), {"tutorial", "quick", "full", "experimental"}),
                    {}, std::make_shared<SaveBytes>()};
    Script parser{result.game};
    parser.saved = result.slot.get();
    using Boundary = Scenario::Boundary;
    for (std::size_t i = 1; i < commands.size(); ++i) {
        const auto& row = commands[i];
        const auto* delay = row.find("idle_passes");
        Boundary when{natural(row.at("after_step"), steps - 1), delay ? natural(*delay, 4096) : 0};
        if (!result.commands.empty() && when < result.commands.back().first)
            throw Fault("out-of-order command " + std::to_string(i));
        auto cmd = parser.parse(row);
        if (cmd.kind == Kind::new_game && (i + 1 != commands.size() || when != Boundary{steps - 1, 0}))
            throw Fault("end-game chooser must be armed on the final pass");
        result.commands.emplace_back(when, cmd);
    }
    return result;
}

void start(Game& g, const Scenario& scenario) {
    Command fresh{Kind::new_game, scenario.game};
    fresh.startup = scenario.seeds;
    apply_command(g, fresh);
    if (g.type != scenario.game) throw Fault("wrong initial game type");
}

bool Run::pass(Game& g, std::ostream* snapshots,
               const std::function<void(const Command*)>& end_dialog) {
    redrawn = false;
    const auto& script = scenario.commands;
    if (scenario.steps && idle > 4096) throw Fault("logical-v2: paused without a step");
    const Scenario::Boundary head{completed, idle};
    const Command* chooser = nullptr;
    while (next < script.size()) {
        const auto& [when, cmd] = script[next];
        if (when < head) throw Fault("missed command " + std::to_string(next + 1));
        if (when != head) break;
        if (cmd.kind == Kind::new_game) chooser = &cmd;
        else dispatch(g, cmd, next + 1);
        ++next;
    }
    if (begin_pass(g)) {
        const bool ended = g.schedule.open(Window::end_game);
        if (ended && !chooser && scenario.steps) throw Fault("EndGameDialog needs a chooser answer");
        if (ended && end_dialog) {
            end_dialog(chooser);
            if (g.schedule.cancelled) return true;
            if (g.schedule.end_chooser || g.schedule.open(Window::end_game))
                throw Fault("incomplete end-game choice");
            if (chooser && g.type != chooser->value) throw Fault("wrong end-game choice");
        } else if (ended && chooser) {
            Command dismiss{Kind::end_game_continue};
            dismiss.elapsed = 100 * 18; // DialogWaitInit(100), no input
            apply_command(g, dismiss);
            apply_command(g, *chooser);
            if (g.type != chooser->value) throw Fault("wrong end-game choice");
        } else if (chooser) throw Fault("expected EndGameDialog");
        redrawn = ended; // NewGame performs its own Edit redraw.
        ++completed;
        if (snapshots) {
            *snapshots << snapshot(g, completed) << '\n';
            if (!*snapshots) throw Fault("snapshot write failed");
        }
        if (scenario.steps && completed == scenario.steps) {
            if (next != script.size()) throw Fault("unapplied command " + std::to_string(next + 1));
            return true;
        }
        if (ended && !chooser && !end_dialog) return true;
        idle = 0;
    } else {
        if (chooser) throw Fault("end-game chooser on idle pass");
        ++idle;
    }
    redrawn = finish_pass(g) || redrawn;
    return false;
}

}  // namespace simant::oracle
