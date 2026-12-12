#pragma once

#include <functional>
#include <span>

#include "simant/game.hpp"
#include "simant/persistence.hpp"

namespace simant {

struct SessionSeeds {
    u16 simulation;
    u32 runtime;
    Array<u32, 3> startup_ticks;
};

// Fresh Game with decoded sine, message lists, knob and Edit object supplied
// by the caller. Sound mode zero, no physical input (logical-v2).
void start_quick(Game& g, const SessionSeeds& seeds);

enum class Cheat {
    red_queen_stock, restore_player_health, reduce_player_health, money_message, riddle_messages,
    open_black_nest, open_red_nest, create_black_queen, create_red_queen, black_eggs, red_eggs,
    restore_black_health, restore_red_health, kill_red_colony, kill_black_colony, black_queen_stock,
    invincible_toggle, reverse_spider_toggle, black_yard_population, mixed_yard_population,
    payoff_animation, hunger_toggle, colony_health_toggle,
    add_ants, remove_ants, add_food, remove_food, mystery
};

struct Command {
    enum class Kind { speed, pause, plane, map_mode, open, close, walk, dig, silly,
                      pick_up, drop, attack, request_food, stop, center, recruit, release,
                      alarm_toggle, exchange_begin_or_cancel, exchange, queen_drop_or_lift,
                      queen_become_worker, health_warning, colony_health_warning,
                      spider_walk, spider_target_begin_or_cancel, spider_target,
                      spider_hunt_toggle, spider_laser_toggle,
                      yard_select_patch, yard_transfer_patch, yard_relocate_after_death,
                      yard_mating_flight, yard_queen_placement_mode, yard_place_queen,
                      experiment_enter, experiment_leave, experiment_select_tool,
                      experiment_inspect, experiment_wall, experiment_dig, experiment_add_ant,
                      experiment_add_food, experiment_scent, experiment_kill,
                      new_game, cancel_new_game, option_toggle,
                      behavior_automatic, behavior_preset, behavior_weights, behavior_display_toggle,
                      caste_automatic, caste_preset, caste_weights, caste_display_toggle,
                      open_view, score, population, about, switch_primary, yard_mode, return_patch,
                      edit_scent, center_tile, scroll, focus_player, focus_spider, focus_black_queen,
                      focus_red_queen, minimap, help, map_traces_toggle, window_move, window_resize,
                      window_zoom, window_close, window_lower, window_focus_step, window_focus_or_dismiss,
                      dialog_continue, cancel_popup, cheat, history_toggle_series, history_inspect,
                      info_follow_link, info_back, info_popup, end_game_continue,
                      dialog_choose, dialog_save_decision,
                      save, load };
    Kind kind;
    i16 value{}, y{}; // speed, plane, scent, or tile x and y
    Window window{Window::other}; // yard_mode uses yard for a button, other for the menu
    // Edit commands use the displayed plane. An explicit plane must match it.
    // center_tile on Map or minimap names its plane here.
    std::optional<i16> plane{};
    bool retain_load{}, allow_special_exchange{};
    // select_tool uses value=0..6 and an optional submenu choice. A tile command
    // starts at (value,y), then receives one tile per held-button observation.
    // For yard_place_queen the same span supplies subsequent held placements.
    std::optional<i16> subtype{};
    bool reverse{}; // remove wall/food, reverse dig/fill or decrease scent
    std::span<const Point> held_tiles{};
    SaveBytes* buffer{}; // save output or load input, borrowed during apply_command
    bool prompt_answered{}; // explicit save decision already closed the prompt
    bool file_select{}; // fresh filename on save, discard changes before selecting on load
    std::optional<SessionSeeds> startup{}; // fresh chooser only, never reseed a running game
    Array<u16, 3> weights{}; // apex, left, right after GetTriLatDist
    bool double_click{};
    u16 elapsed{}; // explicit logical wait before dismissal
    u16 second_elapsed{}; // second riddle
    Cheat cheat{Cheat::mystery}; // for add/remove ants, value is 1 black or 0 red
};

// The simulation can request input inside a step. Only the returned logical
// tick count or patch selection enters the session. No provider means the
// reference profile (timeout and pre-supplied relocation choices).
struct PictureWait {
    i16 bitmap{}, strings{}, prompt{-1};
    u16 ticks{};
};
struct SessionInput {
    // An animated wait can report cumulative polls before dismissal. The
    // session runs the same loop up to each boundary, then the remaining
    // polls on return. The callback is borrowed only for this call.
    using Progress = std::function<void(u16)>;
    virtual ~SessionInput() = default;
    virtual u16 picture(PictureWait) = 0;
    virtual u16 animation(PictureWait p, const Progress&) { return picture(p); }
    virtual u16 end_dialog(u16 elapsed, const Progress&) { return elapsed; }
    virtual Command relocate(const Game&) = 0;
};

Array<i32, 3> control_labels(const Game&, Window);
struct HistoryPlot {
    i16 label;
    Array<i16, 64> values, heights;
};
HistoryPlot history_plot(const Game&, i16 series, i16 height);

struct Score {
    Array<i16, 8> components;
    i32 total;
    i16 rating;
};
Score score_dialog(const Game&);
i16 player_help_picture(const Game&);

// Apply zero or more commands, then begin one pass. True is the after_step
// observation boundary. Finish even an idle pass before the next command.
// The profile stops at the last observation without finishing that pass.
// If EndGameDialog is open after simulation, apply end_game_continue and
// the chooser result before finish_pass. The original waits inside DoAntSim.
void apply_command(Game& g, Command command);
bool begin_pass(Game& g);
// True when the logical presentation pass ran (Ultra skips three of four).
bool finish_pass(Game& g);

}  // namespace simant
