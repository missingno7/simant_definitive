#include "../reference/src/session_internal.hpp"
#include "simant/oracle/scenario.hpp"
#include "simant/catalogue.hpp"
#include "simant/session_resources.hpp"
#include "simant/oracle/json.hpp"
#include "simant/oracle/snapshot.hpp"
#include <algorithm>
#include <ostream>

namespace simant::oracle {
using Kind = Command::Kind;
namespace fs = std::filesystem;

Data::Data(const fs::path& path)
    : directory(path), config(resources::read_config(path)), shared(resources::read_database(path, "SHARED")),
      graphics(resources::read_database(path, "HCEGANT")) {}

// initStuff / PrepareStrings (src/resources/game_strings.c). Logical IDs
// distinguish lists and their elements without storing any resource bytes.
void Data::prepare(Game& g) const {
    namespace res = simant::resources;
    if (config.mode != 8) throw Fault("logical-v2: expected VGA display mode V");
    res::prepare_session(g, shared, graphics, directory);
    const auto& view = g.view;
    const auto& edit = std::get<res::Window>(graphics.at(0, 0).value);
    const auto& rect = edit.objects.at(4).bounds;
    for (std::size_t i = 0; i < rect.size(); ++i)
        if (view.edit_rect[i] != i16::wrap(rect[i])) throw Fault("logical-v2: unexpected Edit extent");
    // win_toggle_zoom / win_constrain_drag_rect (src/window/move_resize.c).
    // On VGA the move to (0, menu bottom) rounds to zero on both grids.
    // menu_layout_bar uses the planar 14-pixel font plus 3.
    // win_Recalc keeps object 4's insets when the frame expands.
    const i16 gx = i16::wrap(edit.grid_x), gy = i16::wrap(edit.grid_y);
    const i16 left = i16::wrap(edit.bounds[0]), top = i16::wrap(edit.bounds[1]);
    if (gx <= 0 || gy <= 0 || left < 0 || left >= gx || top <= 17 || top - 17 >= gy)
        throw Fault("logical-v2: unsupported VGA Edit zoom geometry");
    auto enlarged = view.edit_rect;
    enlarged[2] += (640 - i16::wrap(edit.bounds[2])) / gx * gx;
    enlarged[3] += (480 - i16::wrap(edit.bounds[3])) / gy * gy;
    const auto& knob = std::get<res::Picture>(graphics.at(2, 1400).value).image;
    if (view.alternate_edit_rect != enlarged || view.knob_size[0] != i16::wrap(knob.width) ||
        view.knob_size[1] != i16::wrap(knob.height))
        throw Fault("logical-v2: unexpected reference control geometry");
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
    i16 tool{-1};
    SaveBytes* saved{}; // the scenario's one file, absent in pass scripts
    bool save_seen{}, load_seen{};
    std::vector<resources::SignedWord> cards{};

    Command parse(const Json& row, const Data* data = nullptr);
};

Command Script::parse(const Json& row, const Data* data) {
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
        tool = -1;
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
        if (name == "info") {
            if (op == "close") {
                cards.clear();
                return {Kind::window_close, 0, 0, Window::info};
            }
            if (cards.empty()) cards.push_back(128);
            return {Kind::open_view, 0, 0, Window::info};
        }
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
    if (op == "behavior_weights" || op == "caste_weights") {
        fields({"weights"});
        const auto& weights = row.at("weights").array();
        Command c{op == "behavior_weights" ? Kind::behavior_weights : Kind::caste_weights};
        if (weights.size() != c.weights.size()) throw Fault("expected three triangle weights");
        std::uint32_t total = 0;
        for (std::size_t i = 0; i < weights.size(); ++i) {
            auto weight = natural(weights[i], UINT16_MAX);
            total += weight;
            c.weights[i] = u16::wrap(weight);
        }
        if (total != UINT16_MAX) throw Fault("triangle weights must sum to 65535");
        return c;
    }
    if (op == "player_health_warning" || op == "colony_health_warning") {
        fields({"percent"});
        const auto percent = natural(row.at("percent"), 100);
        if (!percent) throw Fault("expected warning percent 1..100");
        return {op == "player_health_warning" ? Kind::health_warning : Kind::colony_health_warning,
                i16::wrap(percent)};
    }
    if (op == "cheat") {
        const auto id = "cheat." + row.at("name").str();
        for (const auto& mapping : command_catalogue()) {
            if (mapping.id != id) continue;
            Command c = mapping.command;
            if (c.cheat == Cheat::add_ants || c.cheat == Cheat::remove_ants) {
                fields({"name", "color"});
                c.value = selection(row.at("color"), {"red", "black"});
            } else fields({"name"});
            // No dismissal input for DrawSimPayoff or either PictureDialog.
            if (c.cheat == Cheat::payoff_animation) c.elapsed = 10 * 18;
            if (c.cheat == Cheat::money_message || c.cheat == Cheat::riddle_messages ||
                c.cheat == Cheat::mystery) c.elapsed = c.second_elapsed = 15 * 18;
            return c;
        }
        throw Fault("unknown catalogue command: " + id);
    }
    if (data && (op == "info_link" || op == "info_popup")) {
        // DisplayCard / ProcInfoEvent (src/ui/info_cards.c). Use the input
        // point to select the command. The recipe resource is a check only.
        fields({"x", "y", "resource"});
        if (cards.empty()) throw Fault("open Info before following a link");
        const int x = static_cast<int>(natural(row.at("x"), 319));
        const int y = static_cast<int>(natural(row.at("y"), 199));
        const auto expected = static_cast<int>(natural(row.at("resource"), 32767));
        const auto& card = std::get<resources::Card>(data->shared.at(17, cards.back()).value);
        for (const auto& chunk : card.chunks) {
            const auto* picture = std::get_if<resources::CardPicture>(&chunk.body);
            if (!picture) continue;
            for (const auto& link : picture->links) {
                const auto [top, left, bottom, right] = link.rect;
                if (x < left || x >= right || y < top || y >= bottom) continue;
                if (link.target == 1) {
                    if (cards.size() < 2) throw Fault("no previous Info card");
                    cards.pop_back();
                    if (op != "info_link" || cards.back() != expected) throw Fault("wrong Info back link");
                    return {Kind::info_back};
                }
                if (!link.target || (op == "info_popup" ? -expected : expected) != link.target)
                    throw Fault("wrong Info link target");
                if (link.target < 0) return {Kind::info_popup, i16::wrap(-link.target)};
                cards.push_back(link.target);
                return {Kind::info_follow_link, i16::wrap(link.target)};
            }
        }
        throw Fault("no Info picture link at selection");
    }
    if (data && (op == "quit" || op == "quit_cancel")) {
        if (op == "quit") {
            fields({"discard"});
            if (!row.at("discard").boolean()) throw Fault("quit requires discard");
            return {Kind::dialog_save_decision, 0};
        }
        fields({});
        return {Kind::dialog_save_decision, 2};
    }
    if (op == "switch_tools") {
        fields({"window", "experimental"});
        const auto window = selection(row.at("window"), {"edit", "map"});
        const bool enter = row.at("experimental").boolean();
        if (game != (enter ? game_type::quick : game_type::experimental))
            throw Fault("invalid Quick/Experimental switch");
        game = enter ? game_type::experimental : game_type::quick;
        tool = -1;
        return {enter ? Kind::experiment_enter : Kind::experiment_leave, 0, 0, window ? Window::map : Window::edit};
    }
    if (op == "edit_scent") {
        fields({"layer"});
        return {Kind::edit_scent, selection(row.at("layer"),
                {"none", "alarm", "black_nest", "black_trail", "red_nest", "red_trail"}) - 1};
    }
    if (op == "release") {
        fields({"all"});
        return {Kind::release, row.at("all").boolean() ? i16{1} : i16{0}};
    }
    if (op == "recruit") {
        fields({"count"});
        const auto count = natural(row.at("count"));
        if (!saved && (count == 5 || count == 10)) return {Kind::recruit, i16::wrap(count)};
        if (count != 1000) throw Fault("expected recruit count 1000");
        return {Kind::recruit, 1000};
    }
    if (op == "tool") {
        fields({"tool", "subtype"});
        tool = selection(row.at("tool"), {"magnify", "wall", "dig", "ant", "food", "scent", "kill"});
        Command c{Kind::experiment_select_tool, tool};
        if (const auto* sub = row.find("subtype"); sub && !sub->null()) {
            if (!tool) throw Fault("magnify has no submenu");
            c.subtype = i16::wrap(natural(*sub, tool == 5 ? 4 : 1));
        }
        return c;
    }
    const bool patch = op == "place_queen" || op == "transfer_patch" || op == "select_patch" ||
                       (saved && op == "relocate_after_death");
    if (op == "queen_placement_mode") {
        fields({"mode"});
        return {Kind::yard_queen_placement_mode, selection(row.at("mode"), {"place", "drop"})};
    }
    if (patch) {
        fields({"x", "y"});
        Kind kind = Kind::yard_select_patch;
        if (op == "place_queen") kind = Kind::yard_place_queen;
        if (op == "transfer_patch") kind = Kind::yard_transfer_patch;
        if (op == "relocate_after_death") kind = Kind::yard_relocate_after_death;
        return {kind, i16::wrap(natural(row.at("x"), 11)), i16::wrap(natural(row.at("y"), 15))};
    }
    auto tile = [&](Kind kind) {
        fields({"x", "y"});
        return Command{kind, i16::wrap(natural(row.at("x"), 127)), i16::wrap(natural(row.at("y"), 63))};
    };
    if (op == "center_tile") {
        auto c = tile(Kind::center_tile);
        c.double_click = true; // MapAreaEvent raises Edit after centering.
        return c;
    }
    if (op == "inspect") {
        if (game != game_type::experimental || tool != 0) throw Fault("inspect requires the magnifier");
        auto c = tile(Kind::experiment_inspect);
        c.elapsed = 2; // ButtonHeld countdown before release
        return c;
    }
    if (op == "experiment" || op == "experiment_alt") {
        constexpr Kind actions[] = {Kind::experiment_inspect, Kind::experiment_wall,
                                    Kind::experiment_dig, Kind::experiment_add_ant,
                                    Kind::experiment_add_food, Kind::experiment_scent, Kind::experiment_kill};
        if (tool < 0) throw Fault("experiment requires a selected tool");
        auto c = tile(actions[tool.raw()]);
        c.reverse = op == "experiment_alt";
        if (c.reverse && tool != 1 && tool != 4) throw Fault("Alt requires wall or food");
        return c;
    }
    if (op == "spider_walk") return tile(Kind::spider_walk);
    if (op == "spider_target") return tile(Kind::spider_target);
    if (op == "walk") return tile(Kind::walk);
    if (op == "dig") return tile(Kind::dig);
    if (op == "pick_up") return tile(Kind::pick_up);
    if (op == "drop") return tile(Kind::drop);
    if (op == "attack") return tile(Kind::attack);
    if (op == "request_food") return tile(Kind::request_food);
    if (op == "exchange") return tile(Kind::exchange);
    fields({});
    if (op == "spider_target_begin_or_cancel") return {Kind::spider_target_begin_or_cancel};
    if (op == "spider_hunt_toggle") return {Kind::spider_hunt_toggle};
    if (op == "spider_laser_toggle") return {Kind::spider_laser_toggle};
    if (op == "exchange_begin_or_cancel") return {Kind::exchange_begin_or_cancel};
    if (op == "queen_become_worker") return {Kind::queen_become_worker};
    if (op == "mating_flight") return {Kind::yard_mating_flight};
    if (!saved && op == "score") return {Kind::score};
    if (op == "minimap") return {Kind::minimap};
    if (op == "center") return {Kind::center};
    if (op == "switch_primary") return {Kind::switch_primary};
    if (op == "help" || op == "population") {
        // logical-v2 holds through ButtonHeldInit's two ticks. A pass
        // script can request immediate dismissal instead.
        Command c = op == "help" ? Command{Kind::help, 0, 0, Window::edit} : Command{Kind::population};
        if (data) c.elapsed = 2;
        return c;
    }
    if (op == "ant_help") {
        Command c{Kind::help, 0, 0, Window::player_help};
        c.elapsed = 1; // AntMenu selection at the first ButtonHeld poll
        return c;
    }
    if (op == "alarm_toggle") return {Kind::alarm_toggle};
    if (!saved && op == "map_help") return {Kind::help, 0, 0, Window::map};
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

}  // namespace

// logical_observer.inc::rect_event and triangle. The profile only moves
// these controls. Translation leaves their attainable rows and points intact.
std::vector<Command> control_choices(const Data& data, Kind kind) {
    std::vector<Command> choices;
    Command c{kind};
    if (c.kind == Kind::health_warning || c.kind == Kind::colony_health_warning) {
        const auto& edit = std::get<resources::Window>(data.graphics.at(0, 0).value);
        const auto& rect = edit.objects.at(c.kind == Kind::health_warning ? 17 : 18).bounds;
        const int height = rect[3] - rect[1];
        for (int row = height; row > 0; --row) {
            c.value = i16::wrap(row * 100 / height);
            if (c.value) choices.push_back(c);
        }
        if (choices.empty()) throw Fault("logical-v2: invalid Edit warning geometry");
        return choices;
    }
    if (c.kind != Kind::behavior_weights && c.kind != Kind::caste_weights)
        throw Fault("logical-v2: unknown control");
    const auto& window = std::get<resources::Window>(
        data.graphics.at(0, c.kind == Kind::behavior_weights ? 0x12 : 0x13).value);
    const auto& rect = window.objects.at(13).bounds;
    const int width = rect[2] - rect[0], height = rect[3] - rect[1];
    if (width <= 2 || width > 640 || height <= 2 || height > 480)
        throw Fault("logical-v2: invalid triangle geometry");
    // Invert GetTriLatDist over integer points accepted by IsPointInIsoTri.
    for (int y = 0; y < height; ++y) {
        const int apex = std::max(height - y - 2, 0) * 65535 / (height - 2);
        const int half = width / 2, inset = apex * half / 65535, row = width - 2 * inset;
        for (int x = half * (height - y) / height; x <= half + (width - half) * y / height; ++x) {
            int right = 0;
            if (row > 2 && x - inset >= row - 2) right = 65535 - apex;
            else if (row > 2 && x - inset > 2) right = (65535 - apex) * (x - inset) / (row - 2);
            c.weights[0] = u16::wrap(apex);
            c.weights[1] = u16::wrap(65535 - apex - right);
            c.weights[2] = u16::wrap(right);
            choices.push_back(c);
        }
    }
    return choices;
}

static void check_control_geometry(const Data& data, const Command& c) {
    const bool warning = c.kind == Kind::health_warning || c.kind == Kind::colony_health_warning;
    if (!warning && c.kind != Kind::behavior_weights && c.kind != Kind::caste_weights) return;
    for (const auto& choice : control_choices(data, c.kind))
        if (c.value == choice.value && c.weights == choice.weights) return;
    if (warning) throw Fault("logical-v2: unreachable Edit warning percent");
    throw Fault("logical-v2: unreachable triangle weights");
}

// logical_observer.inc::boundary and logical_v2.command_result. A translated
// Edit selection may take a different branch or be ignored. Reject either.
void dispatch(Game& g, const Command& c, std::size_t index) {
    const auto& p = g.player;
    const auto& v = g.view;
    const auto& s = g.schedule;
    auto require = [&](bool ok) {
        if (!ok) throw NotAdmitted("logical-v2: command " + std::to_string(index) + " not admitted");
    };
    const auto front = s.windows.empty() ? Window::other : s.windows.front();
    if (c.window != Window::other && (c.kind == Kind::experiment_enter || c.kind == Kind::experiment_leave ||
                                     c.kind == Kind::window_close)) require(front == c.window);
    const auto admission = availability(g, c);
    if (!admission.allowed())
        throw NotAdmitted("logical-v2: command " + std::to_string(index) + " not admitted: " +
                    std::string(admission.reason));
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
    const i16 game = g.type;
    const auto& spider = g.creatures.spider;
    const i16 old_command = spider.command;
    i16 requested = -1;
    switch (c.kind) {
    case Kind::walk: requested = 0; break;
    case Kind::pick_up: case Kind::drop: requested = 1; break;
    case Kind::dig: requested = 2; break;
    case Kind::attack: requested = 3; break;
    case Kind::request_food: requested = 4; break;
    default: break;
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
    case Kind::cheat: require(g.type == game); break;
    case Kind::spider_target_begin_or_cancel:
        require(p.mode == 1 &&
                ((tool == game_tool::normal && a.tool == game_tool::spider_target && g.clocks.paused == 1) ||
                 (tool == game_tool::spider_target && a.tool == game_tool::normal)));
        break;
    case Kind::spider_hunt_toggle: case Kind::spider_laser_toggle: {
        i16 command = 7;
        if (c.kind == Kind::spider_laser_toggle) command = 8;
        if (old_command == command) command = 0;
        require(p.mode == 1 && a.tool == tool && spider.command == command);
        break;
    }
    case Kind::spider_walk:
        require(a.tool == tool && spider.target == -2 && spider.target_life == -1 &&
                !spider.mode && spider.user_x == c.value && spider.user_y == c.y);
        break;
    case Kind::spider_target:
        require(a.tool == game_tool::normal && spider.mode == 2 && spider.target >= 0 &&
                spider.target_life && spider.command == 6);
        break;
    case Kind::speed: require(g.clocks.speed == c.value); break;
    case Kind::pause: require(g.clocks.paused == (paused ^ 1)); break;
    case Kind::silly: require(a.silly == (silly ^ 1)); break;
    case Kind::plane: require(v.plane == c.value && v.mode == c.value); break;
    case Kind::map_mode: require(mode == c.value ? v.mode == 1 : v.mode == c.value); break;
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
    case Kind::experiment_enter: require(g.type == game_type::experimental && p.mode == 2); break;
    case Kind::experiment_leave: require(g.type == game_type::quick && !p.mode); break;
    case Kind::experiment_inspect: if (c.elapsed) require(s.inspection.has_value()); break;
    case Kind::edit_scent: require(v.scent_layer == c.value); break;
    case Kind::window_close: if (c.window != Window::other) require(!s.open(c.window)); break;
    case Kind::center_tile: if (c.double_click) require(s.windows.front() == Window::edit && visible(c.value, c.y)); break;
    case Kind::experiment_select_tool:
        require(a.experimental_tool == c.value && (!c.subtype || a.experiment_subtypes[c.value] == *c.subtype));
        break;
    case Kind::health_warning: require(p.warn_health == c.value); break;
    case Kind::colony_health_warning: require(g.warn_black_health == c.value); break;
    case Kind::behavior_preset: require(!a.activity.automatic && a.activity.preset == c.value); break;
    case Kind::behavior_automatic: require(a.activity.automatic == c.value); break;
    case Kind::caste_preset: require(!a.caste.automatic && a.caste.preset == c.value); break;
    case Kind::caste_automatic: require(a.caste.automatic == c.value); break;
    case Kind::behavior_weights:
        require(!a.activity.automatic && a.activity.levels == c.weights); break;
    case Kind::caste_weights: {
        auto target = [](u16 weight, int scale) { return (scale * weight.raw() + 0x3fff) / 65535; };
        const int half = target(c.weights[0], 50);
        require(!a.caste.automatic && a.caste.levels == c.weights &&
                a.ideal_caste[0].raw() == target(c.weights[1], 100) &&
                a.ideal_caste[1].raw() == target(c.weights[2], 100) &&
                a.ideal_caste[2].raw() == half && a.ideal_caste[3].raw() == half);
        break;
    }
    case Kind::yard_queen_placement_mode: require(a.lay_down_queen == c.value); break;
    case Kind::yard_mating_flight: require(g.black.fly_away == 200); break;
    case Kind::yard_place_queen:
        require(g.yard.selected[0] == c.value && g.yard.selected[1] == c.y && g.black.stored_queens == queens - 1); break;
    case Kind::yard_transfer_patch:
        require(g.yard.patch[0] == c.value && g.yard.patch[1] == c.y);
        [[fallthrough]];
    case Kind::yard_select_patch: require(g.yard.selected[0] == c.value && g.yard.selected[1] == c.y); break;
    case Kind::save: require(!g.dirty && !c.buffer->empty()); break;
    case Kind::load: require(!g.dirty && g.clocks.paused == 1); break;
    default: break;
    }
}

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

Scenario read_scenario(const Json& scenario, const Data& data) {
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
        const bool quit = row.at("command").str() == "quit";
        Boundary when{natural(row.at("after_step"), quit ? steps : steps - 1), delay ? natural(*delay, 4096) : 0};
        if (quit && (i + 1 != commands.size() || when != Boundary{steps, 0}))
            throw Fault("quit must follow the final snapshot");
        if (!result.commands.empty() && when < result.commands.back().first)
            throw Fault("out-of-order command " + std::to_string(i));
        auto cmd = parser.parse(row, &data);
        check_control_geometry(data, cmd);
        if (cmd.kind == Kind::yard_relocate_after_death && i + 1 < commands.size() &&
            natural(commands[i + 1].at("after_step")) == when.first)
            throw Fault("relocation must be the last command at its step");
        if (cmd.kind == Kind::new_game && (i + 1 != commands.size() || when != Boundary{steps - 1, 0}))
            throw Fault("end-game chooser must be armed on the final pass");
        result.commands.emplace_back(when, cmd);
        if (cmd.kind == Kind::minimap || (cmd.kind == Kind::help && cmd.window == Window::player_help)) {
            Command dismiss{Kind::dialog_continue};
            if (cmd.kind == Kind::help) dismiss.elapsed = 30 * 18;
            result.commands.emplace_back(when, dismiss);
        }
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
    const Command* relocation = nullptr;
    while (next < script.size()) {
        const auto& [when, cmd] = script[next];
        if (when < head) throw Fault("missed command " + std::to_string(next + 1));
        if (when != head) break;
        if (cmd.kind == Kind::new_game) chooser = &cmd;
        else if (cmd.kind == Kind::yard_relocate_after_death) {
            queue_relocation(g, cmd);
            relocation = &cmd;
        } else {
            Command input = cmd;
            if (input.kind == Kind::center_tile) input.plane = g.view.plane;
            if (input.kind == Kind::dialog_save_decision && !confirm_changes(g, true))
                throw Fault("quit cancellation requires a dirty game");
            dispatch(g, input, next + 1);
            if (input.kind == Kind::dialog_save_decision && (!g.dirty || g.schedule.prompt))
                throw Fault("failed to cancel quit");
        }
        ++next;
    }
    if (begin_pass(g)) {
        if (relocation && (g.yard.patch[0] != relocation->value || g.yard.patch[1] != relocation->y))
            throw Fault("SpecialXfer did not reach the requested patch in this step");
        const bool ended = g.schedule.open(Window::end_game);
        if (ended && !chooser && scenario.steps) throw Fault("EndGameDialog needs a chooser answer");
        if (ended && chooser) {
            if (!g.over || g.type != scenario.game || (g.black_won != 0 && g.black_won != 1))
                throw Fault("invalid EndGameDialog outcome");
            if (g.type == game_type::full && g.black_won && (!g.yard.for_sale || g.yard.red_colonies))
                throw Fault("Full victory requires eviction and no red colonies");
        }
        if (ended && end_dialog) {
            end_dialog(chooser);
            if (g.schedule.cancelled) return true;
            if (g.schedule.end_chooser || g.schedule.open(Window::end_game))
                throw Fault("incomplete end-game choice");
            if (chooser && g.type != chooser->value) throw Fault("wrong end-game choice");
        } else if (ended && chooser) {
            Command dismiss{Kind::end_game_continue};
            dismiss.elapsed = pending_request(g).value().ticks;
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
            // MenuQuit runs at the next pass head after the ordinary redraw.
            if (next < script.size() && script[next].second.kind == Kind::dialog_save_decision) {
                redrawn = finish_pass(g);
                const auto& quit = script[next].second;
                if (quit.value || !confirm_changes(g, true)) throw Fault("expected terminal discard");
                dispatch(g, quit, next + 1);
                ++next;
                if (g.schedule.dialog_result != i16{0}) throw Fault("quit did not discard");
            }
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
