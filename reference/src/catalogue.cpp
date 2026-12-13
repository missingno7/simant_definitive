#include "simant/catalogue.hpp"

namespace simant {
namespace {
using Kind = Command::Kind;
using Param = CommandParameter;

// The semantic catalogue is wider than the logical-v2 replay vocabulary.
// Preserve even the unbounded integer schemas (for example Edit coordinates).
constexpr Param integer(std::string_view name) {
    return {name, R"({"type":"integer"})", {}, "not_uniformly_bounded"};
}

constexpr Param flag(std::string_view name) {
    return {name, R"({"type":"boolean"})", {}, "semantic_projection"};
}

constexpr Param game[] = {
    {"game", R"({"type":"string","enum":["tutorial","quick","full","experimental"]})", "game-type"}};
constexpr Param path{"path", R"({"type":"string","minLength":1})", {}, "caller_set", "overapproximation"};
constexpr Param load_file[] = {path};
constexpr Param save_file[] = {path, flag("reuse_last")};
constexpr Param decision[] = {
    {"decision", R"({"type":"string","enum":["discard","save","cancel"]})", "save-prompt-result"}};
constexpr Param choice_result[] = {
    {"result", R"({"type":"integer","minimum":0,"maximum":2})", "choice-result", "caller_bounded", "overapproximation"}};
constexpr Param speed[] = {
    {"speed", R"({"type":"string","enum":["slow","normal","fast","ultra"]})", "speed"}};
constexpr Param option[] = {
    {"option", R"({"type":"string","enum":["autotrack","music","sound_effects","events","messages","silly"]})",
     "option-index"}};
constexpr Param plane{"plane", R"({"type":"string","enum":["surface","black_nest","red_nest"]})", "map-plane"};
constexpr Param local[] = {plane};
constexpr Param mode[] = {
    {"mode", R"({"type":"string","enum":["yard","house","strategic","graphic"]})", "yard-mode"}};
constexpr auto scents = R"({"type":"string","enum":["black_nest","black_trail","red_nest","red_trail","alarm"]})";
constexpr Param map_scent[] = {{"scent", scents, "map-mode"}};
constexpr Param edit_scent[] = {
    {"scent", R"({"type":"string","enum":["none","alarm","black_nest","black_trail","red_nest","red_trail"]})",
     "edit-scent"}};
constexpr Param tile[] = {plane, integer("x"), integer("y")};
constexpr Param scroll[] = {integer("dx"), integer("dy")};
constexpr Param help[] = {
    {"view", R"({"type":"string","enum":["edit","map","yard","history","caste","behavior","player"]})",
     {}, "semantic_projection"}};
constexpr Param automatic[] = {flag("automatic")};
constexpr Param preset[] = {{"preset", R"({"type":"integer","minimum":0,"maximum":2})"}};
constexpr Param weights[] = {
    {"weights", R"({"type":"array","items":{"type":"integer","minimum":0,"maximum":65535},"minItems":3,"maxItems":3})",
     {}, "implicit_predicate", "overapproximation"}};
constexpr Param series[] = {{"series", R"({"type":"integer","minimum":0,"maximum":9})"}};
constexpr Param link[] = {
    {"card", R"({"type":"integer","minimum":2,"maximum":32767})", {}, "caller_set", "overapproximation"}};
constexpr Param popup[] = {integer("card")};
constexpr Param drop[] = {plane, integer("x"), integer("y"), flag("retain_load")};
constexpr Param recruit[] = {{"count", R"({"type":"integer","enum":[5,10,1000]})"}};
constexpr Param release[] = {flag("all")};
constexpr Param percent[] = {integer("percent")};
constexpr Param surface[] = {integer("x"), integer("y")};
constexpr Param patch[] = {{"x", R"({"type":"integer","minimum":0,"maximum":11})"},
                           {"y", R"({"type":"integer","minimum":0,"maximum":15})"}};
constexpr Param placement[] = {
    {"mode", R"({"type":"string","enum":["drop","place"]})", {}, "semantic_projection"}};

constexpr SubmenuDomain subtypes[] = {
    {"wall", "experiment-wall", 12}, {"dig", "experiment-dig", 15},
    {"ant", "experiment-ant", 16}, {"food", "experiment-food", 17},
    {"scent", "experiment-scent", 13}, {"kill", "experiment-kill", 14}};
constexpr Param tool[] = {
    {"tool", R"({"type":"string","enum":["magnify","wall","dig","ant","food","scent","kill"]})", "experiment-tool"},
    {"subtype", R"({"type":["integer","null"],"minimum":0,"maximum":4})", {}, "caller_set", "contextual", subtypes}};
constexpr auto submenu = R"([
    {"if":{"properties":{"tool":{"const":"magnify"}}},"then":{"properties":{"subtype":{"const":null}}}},
    {"if":{"properties":{"tool":{"enum":["wall","dig","ant","food","kill"]}}},
     "then":{"properties":{"subtype":{"enum":[null,0,1]}}}}
])";
constexpr auto nest_limit = R"([
    {"if":{"properties":{"plane":{"enum":["black_nest","red_nest"]}}},"then":{"properties":{"x":{"maximum":63}}}}
])";
constexpr Param surface_only{"plane", R"({"type":"string","enum":["surface"]})", "map-plane"};
constexpr Param cell_x{"x", R"({"type":"integer","minimum":0,"maximum":127})", {}, "handler_checked"};
constexpr Param cell_y{"y", R"({"type":"integer","minimum":0,"maximum":63})", {}, "handler_checked"};
constexpr Param wall[] = {surface_only, cell_x, cell_y, integer("from_x"), integer("from_y"),
    {"style", R"({"type":"string","enum":["connected","pebbles"]})", "experiment-wall"}, flag("remove")};
constexpr Param dig[] = {plane, cell_x, cell_y, integer("from_x"), integer("from_y"),
    {"operation", R"({"type":"string","enum":["open","fill"]})", "experiment-dig"}};
constexpr auto colors = R"({"type":"string","enum":["black","red"]})";
constexpr auto distribution = R"({"type":"string","enum":["single","scatter"]})";
constexpr Param ant[] = {plane, cell_x, cell_y, {"color", colors, "experiment-ant"}};
constexpr Param food[] = {plane, cell_x, cell_y, {"distribution", distribution, "experiment-food"}};
constexpr Param scent[] = {surface_only, cell_x, cell_y, {"scent", scents, "experiment-scent"}, flag("decrease")};
constexpr Param kill[] = {plane, cell_x, cell_y, {"distribution", distribution, "experiment-kill"}};
constexpr Param color[] = {{"color", colors, {}, "semantic_projection"}};
constexpr Param direction[] = {
    {"direction", R"({"type":"string","enum":["next","previous"]})", {}, "semantic_projection"}};

constexpr CommandMapping commands[] = {
    {"session.new_game", {Kind::new_game}, game},
    {"session.cancel_new_game", {Kind::cancel_new_game}},
    {"session.load", {Kind::load}, load_file},
    {"session.save", {Kind::save}, save_file},
    {"dialog.save_decision", {Kind::dialog_save_decision}, decision},
    {"dialog.choose", {Kind::dialog_choose}, choice_result},
    {"dialog.continue", {Kind::dialog_continue}},
    {"dialog.end_game_continue", {Kind::end_game_continue}},
    {"dialog.cancel_popup", {Kind::cancel_popup}},
    {"simulation.speed", {Kind::speed}, speed},
    {"simulation.pause_toggle", {Kind::pause}},
    {"options.toggle", {Kind::option_toggle}, option},
    {"view.open_edit", {Kind::open_view, 0, 0, Window::edit}},
    {"view.open_map", {Kind::open_view, 0, 0, Window::map}},
    {"view.open_behavior", {Kind::open_view, 0, 0, Window::behavior}},
    {"view.open_caste", {Kind::open_view, 0, 0, Window::caste}},
    {"view.open_history", {Kind::open_view, 0, 0, Window::history}},
    {"view.open_info", {Kind::open_view, 0, 0, Window::info}},
    {"view.score", {Kind::score}},
    {"view.population", {Kind::population}},
    {"view.about", {Kind::about}},
    {"view.switch_primary", {Kind::switch_primary}},
    {"view.plane", {Kind::plane}, local},
    {"view.yard_mode", {Kind::yard_mode}, mode},
    {"view.return_patch", {Kind::return_patch}},
    {"view.map_scent", {Kind::map_mode}, map_scent},
    {"view.edit_scent", {Kind::edit_scent}, edit_scent},
    {"view.center_tile", {Kind::center_tile}, tile},
    {"view.scroll", {Kind::scroll}, scroll},
    {"view.focus_player", {Kind::focus_player}},
    {"view.focus_spider", {Kind::focus_spider}},
    {"view.focus_black_queen", {Kind::focus_black_queen}},
    {"view.focus_red_queen", {Kind::focus_red_queen}},
    {"view.minimap", {Kind::minimap}},
    {"view.help", {Kind::help}, help},
    {"view.map_traces_toggle", {Kind::map_traces_toggle}},
    {"behavior.automatic", {Kind::behavior_automatic}, automatic},
    {"behavior.preset", {Kind::behavior_preset}, preset},
    {"behavior.weights", {Kind::behavior_weights}, weights},
    {"behavior.display_toggle", {Kind::behavior_display_toggle}},
    {"caste.automatic", {Kind::caste_automatic}, automatic},
    {"caste.preset", {Kind::caste_preset}, preset},
    {"caste.weights", {Kind::caste_weights}, weights},
    {"caste.display_toggle", {Kind::caste_display_toggle}},
    {"history.toggle_series", {Kind::history_toggle_series}, series},
    {"history.inspect", {Kind::history_inspect}},
    {"info.follow_link", {Kind::info_follow_link}, link},
    {"info.back", {Kind::info_back}},
    {"info.popup", {Kind::info_popup}, popup},
    {"player.walk", {Kind::walk}, tile},
    {"player.dig", {Kind::dig}, tile},
    {"player.pick_up", {Kind::pick_up}, tile},
    {"player.drop", {Kind::drop}, drop},
    {"player.attack", {Kind::attack}, tile},
    {"player.request_food", {Kind::request_food}, tile},
    {"player.stop", {Kind::stop}},
    {"player.center", {Kind::center}},
    {"player.recruit", {Kind::recruit}, recruit},
    {"player.release", {Kind::release}, release},
    {"player.alarm_toggle", {Kind::alarm_toggle}},
    {"player.exchange_begin_or_cancel", {Kind::exchange_begin_or_cancel}},
    {"player.exchange", {Kind::exchange}, tile},
    {"player.queen_drop_or_lift", {Kind::queen_drop_or_lift}},
    {"player.queen_become_worker", {Kind::queen_become_worker}},
    {"player.health_warning", {Kind::health_warning}, percent},
    {"colony.health_warning", {Kind::colony_health_warning}, percent},
    {"spider.walk", {Kind::spider_walk}, surface},
    {"spider.target_begin_or_cancel", {Kind::spider_target_begin_or_cancel}},
    {"spider.target", {Kind::spider_target}, surface},
    {"spider.hunt_toggle", {Kind::spider_hunt_toggle}},
    {"spider.laser_toggle", {Kind::spider_laser_toggle}},
    {"yard.select_patch", {Kind::yard_select_patch}, patch},
    {"yard.transfer_patch", {Kind::yard_transfer_patch}, patch},
    {"yard.relocate_after_death", {Kind::yard_relocate_after_death}, patch},
    {"yard.mating_flight", {Kind::yard_mating_flight}},
    {"yard.queen_placement_mode", {Kind::yard_queen_placement_mode}, placement},
    {"yard.place_queen", {Kind::yard_place_queen}, patch},
    {"experiment.enter", {Kind::experiment_enter}},
    {"experiment.leave", {Kind::experiment_leave}},
    {"experiment.select_tool", {Kind::experiment_select_tool}, tool, submenu},
    {"experiment.inspect", {Kind::experiment_inspect}, tile},
    {"experiment.wall", {Kind::experiment_wall}, wall},
    {"experiment.dig", {Kind::experiment_dig}, dig, nest_limit},
    {"experiment.add_ant", {Kind::experiment_add_ant}, ant, nest_limit},
    {"experiment.add_food", {Kind::experiment_add_food}, food, nest_limit},
    {"experiment.scent", {Kind::experiment_scent}, scent},
    {"experiment.kill", {Kind::experiment_kill}, kill, nest_limit},
    {"cheat.add_ants", {.kind = Kind::cheat, .cheat = Cheat::add_ants}, color},
    {"cheat.remove_ants", {.kind = Kind::cheat, .cheat = Cheat::remove_ants}, color},
    {"cheat.add_food", {.kind = Kind::cheat, .cheat = Cheat::add_food}},
    {"cheat.remove_food", {.kind = Kind::cheat, .cheat = Cheat::remove_food}},
    {"cheat.mystery", {.kind = Kind::cheat, .cheat = Cheat::mystery}},
    {"cheat.red_queen_stock", {.kind = Kind::cheat, .cheat = Cheat::red_queen_stock}},
    {"cheat.restore_player_health", {.kind = Kind::cheat, .cheat = Cheat::restore_player_health}},
    {"cheat.reduce_player_health", {.kind = Kind::cheat, .cheat = Cheat::reduce_player_health}},
    {"cheat.money_message", {.kind = Kind::cheat, .cheat = Cheat::money_message}},
    {"cheat.riddle_messages", {.kind = Kind::cheat, .cheat = Cheat::riddle_messages}},
    {"cheat.open_black_nest", {.kind = Kind::cheat, .cheat = Cheat::open_black_nest}},
    {"cheat.open_red_nest", {.kind = Kind::cheat, .cheat = Cheat::open_red_nest}},
    {"cheat.create_black_queen", {.kind = Kind::cheat, .cheat = Cheat::create_black_queen}},
    {"cheat.create_red_queen", {.kind = Kind::cheat, .cheat = Cheat::create_red_queen}},
    {"cheat.black_eggs", {.kind = Kind::cheat, .cheat = Cheat::black_eggs}},
    {"cheat.red_eggs", {.kind = Kind::cheat, .cheat = Cheat::red_eggs}},
    {"cheat.restore_black_health", {.kind = Kind::cheat, .cheat = Cheat::restore_black_health}},
    {"cheat.restore_red_health", {.kind = Kind::cheat, .cheat = Cheat::restore_red_health}},
    {"cheat.kill_red_colony", {.kind = Kind::cheat, .cheat = Cheat::kill_red_colony}},
    {"cheat.kill_black_colony", {.kind = Kind::cheat, .cheat = Cheat::kill_black_colony}},
    {"cheat.black_queen_stock", {.kind = Kind::cheat, .cheat = Cheat::black_queen_stock}},
    {"cheat.invincible_toggle", {.kind = Kind::cheat, .cheat = Cheat::invincible_toggle}},
    {"cheat.reverse_spider_toggle", {.kind = Kind::cheat, .cheat = Cheat::reverse_spider_toggle}},
    {"cheat.black_yard_population", {.kind = Kind::cheat, .cheat = Cheat::black_yard_population}},
    {"cheat.mixed_yard_population", {.kind = Kind::cheat, .cheat = Cheat::mixed_yard_population}},
    {"cheat.payoff_animation", {.kind = Kind::cheat, .cheat = Cheat::payoff_animation}},
    {"cheat.hunger_toggle", {.kind = Kind::cheat, .cheat = Cheat::hunger_toggle}},
    {"cheat.colony_health_toggle", {.kind = Kind::cheat, .cheat = Cheat::colony_health_toggle}},
    {"window.move", {Kind::window_move}},
    {"window.resize", {Kind::window_resize}},
    {"window.zoom", {Kind::window_zoom}},
    {"window.close", {Kind::window_close}},
    {"window.lower", {Kind::window_lower}},
    {"window.focus_step", {Kind::window_focus_step}, direction},
    {"window.focus_or_dismiss", {Kind::window_focus_or_dismiss}},
};

constexpr ExcludedCommand excluded[] = {
    {"session.quit", "Process shutdown belongs to the host application."},
    {"file.select", "The host selects an entry before supplying a save buffer."},
    {"file.navigate", "The core has no drives or working directory."},
    {"file.name", "The host owns save filenames."},
    {"file.accept", "The host passes the accepted buffer to session.load or session.save."},
    {"file.cancel", "Cancelling the file picker produces no buffer transfer."},
    {"debug.memory_statistics", "DOS memory statistics have no native game state."},
    {"debug.flush_cache", "The DOS discardable memory cache is absent."},
    {"debug.heap_report", "The DOS heap diagnostic has no native equivalent."},
    {"debug.version", "The DOS executable version is a host diagnostic."},
};
}  // namespace

std::string_view CommandMapping::arguments() const {
    switch (command.kind) {
    case Kind::new_game: return "value = game_type, startup seeds only on a fresh game";
    case Kind::load: case Kind::save: return "buffer = host slot, file_select for a new selection";
    case Kind::speed: return "value = slow, normal, fast, ultra (0..3)";
    case Kind::option_toggle: return "value = option (0..5 in listed order)";
    case Kind::plane: return "value = surface, black nest, red nest (1..3)";
    case Kind::yard_mode: return "value = yard, house, presence, population (0..3)";
    case Kind::map_mode: return "value = scent (4..8 in listed order)";
    case Kind::edit_scent: return "value = scent (-1..4 in listed order)";
    case Kind::help: return "window = logical view or player_help";
    case Kind::window_focus_or_dismiss: return "window = open logical view";
    case Kind::window_focus_step: return "value = next (+1) or previous (-1)";
    case Kind::window_zoom: return "toggle the reference local extent";
    case Kind::window_move: case Kind::window_resize: return "logical exposure only, no physical size or position";
    case Kind::info_follow_link: case Kind::info_popup: return "use the link command returned by information";
    case Kind::history_toggle_series: return "value = Series (0..9 in history order)";
    case Kind::behavior_preset: case Kind::caste_preset: return "value = preset (0..2)";
    case Kind::scroll: return "value, y = horizontal and vertical displacement in cells";
    case Kind::behavior_weights: return "weights = forage, dig, nest shares (sum 65535)";
    case Kind::caste_weights: return "weights = reproductive, worker, soldier shares (sum 65535)";
    case Kind::health_warning: case Kind::colony_health_warning: return "value = percent (1..100)";
    case Kind::yard_queen_placement_mode: return "value = place (0) or drop (1)";
    case Kind::yard_place_queen: case Kind::yard_select_patch:
    case Kind::yard_transfer_patch: case Kind::yard_relocate_after_death:
        return "value, y = patch column 0..11 and row 0..15";
    case Kind::experiment_select_tool:
        return "value = tool 0..6, subtype absent to retain or 0..1 (scent 0..4, magnify none)";
    case Kind::cheat: return parameters.empty() ? "" : "value = red (0) or black (1)";
    case Kind::dialog_save_decision: return "value = discard, save, cancel (0..2)";
    case Kind::dialog_choose: return "value = offered choice (0..1 or 0..2)";
    case Kind::recruit: return "value = 5, 10 or 1000 (all, including the spider shortcut)";
    case Kind::release: return "value = some (0) or all (1)";
    case Kind::center_tile: case Kind::walk: case Kind::dig: case Kind::pick_up: case Kind::drop:
    case Kind::attack: case Kind::request_food: case Kind::exchange: case Kind::spider_walk:
    case Kind::spider_target: case Kind::experiment_inspect: case Kind::experiment_wall:
    case Kind::experiment_dig: case Kind::experiment_add_ant: case Kind::experiment_add_food:
    case Kind::experiment_scent: case Kind::experiment_kill:
        return "Current plane, value = column 0..127 (nest 0..63), y = row 0..63. "
               "Ordinary Edit also accepts Yard (0) as surface. Inspect is a held click outside Experimental. "
               "Tools use the selected subtype, reverse and held_tiles. Drop can retain_load.";
    default: return parameters.empty() ? "" : "value = first parameter, true = 1";
    }
}

std::span<const CommandMapping> command_catalogue() { return commands; }
std::span<const ExcludedCommand> excluded_commands() { return excluded; }

}  // namespace simant
