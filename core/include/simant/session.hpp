#pragma once

#include <functional>
#include <span>
#include <string_view>

#include "simant/content.hpp"
#include "simant/persistence.hpp"

namespace simant {

// Frontend interface. Prepare with resources::prepare_session, choose a
// response from pending_request, submit commands and drive begin_pass /
// finish_pass. For interactive focus and reveal, use dispatch. See also
// catalogue.hpp for operations, observe.hpp and scene.hpp for passive reads.
// The simulation routines in the other subsystem headers are implementation
// entry points for the schedule and isolated comparisons.
struct SessionSeeds {
    u16 simulation;
    u32 runtime;
    Array<u32, 3> startup_ticks;
};

// A logical view is a gameplay selection. Order is front first. The ordinary
// reference extent is 22 by 21 tiles, enlarged 35 by 27 for logical zoom.
// The borrowed view order is valid until the next mutation of Game.
struct LogicalView {
    i16 plane, map_mode, yard_mode, scent;
    Point origin;
    i16 columns, rows;
    bool enlarged;
    std::span<const Window> open_views;
    bool autotrack, music, sound_effects, events, messages, silly, map_actors;
};
LogicalView logical_view(const Game&);

// Fresh Game after resources::prepare_session. Sound mode zero, no physical input (logical-v2).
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
                      save, load, interact };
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
    SaveBytes* buffer{}; // save output or load input, borrowed during submission
    bool prompt_answered{}; // explicit save decision already closed the prompt
    bool file_select{}; // fresh filename on save, discard changes before selecting on load
    std::optional<SessionSeeds> startup{}; // fresh chooser only, never reseed a running game
    Array<u16, 3> weights{}; // forage/dig/nest or reproductive/worker/soldier, sum 65535
    bool double_click{};
    u16 elapsed{}; // explicit logical wait before dismissal
    u16 second_elapsed{}; // second riddle
    Cheat cheat{Cheat::mystery}; // for add/remove ants, value is 1 black or 0 red
};

struct Availability {
    std::string_view reason{};
    bool feedback{}; // the original handler has effects even when refused
    constexpr bool allowed() const { return reason.empty(); }
};

// At the current logical boundary, before any effects, draws or time charges.
// An admitted attempt may still fail (e.g. body exchange or a deferred goal).
// A larger physical camera may preview an action outside the logical view.
// Only skip the visibility check. submit still requires an actual reveal.
enum class TargetView { current, after_scroll };
Availability availability(const Game&, const Command&, TargetView = TargetView::current);
// Scripted answer consumed only if SpecialXfer runs during the next step.
void queue_relocation(Game&, const Command&);

// The simulation can request input inside a step. Only the returned logical
// tick count or patch selection enters the session. No provider means the
// reference profile (timeout and pre-supplied relocation choices).
enum class RequestKind {
    lesson, transfer_denied, transferred, black_queen_lost, red_queen_lost,
    death, rebirth, became_worker, eating, antlion, spider, spider_killed, antlion_killed,
    cheat, red_eliminated, eviction, victory, defeat, payoff, relocation_required, relocate,
    result, choose_game, save_changes, confirmation, retry, score, select_cell, player_help
};
enum class Answer { proceed, yes, no, retry, cancel, discard, save, new_game, load, quit, patch, cell };
struct Response {
    Answer meaning;
    Command command; // supply seeds, buffer or cell where applicable
    std::string label{};
};
struct Request {
    RequestKind kind{};
    Text content{};
    ContentRef illustration{Topic::illustration, {}};
    std::vector<Response> choices{};
    bool waits{true};
    u16 ticks{}; // logical poll limit, zero for an untimed decision

    // Resolve a specific reply. Patch choices also carry coordinates.
    Answer meaning(const Command&) const;
    const Response& choice(Answer) const; // for unique answers
};

// Synchronous notices are delivered directly to SessionInput. Outstanding
// decisions at command boundaries can also be inspected without an input sink.
std::optional<Request> pending_request(const Game&);
Request game_choices(const Game&);
Request save_choices(const Game&, bool quitting);
std::optional<Request> confirm_changes(Game&, bool quitting);
struct SessionInput {
    // An animated wait can report cumulative polls before dismissal. The
    // session runs the same loop up to each boundary, then the remaining
    // polls on return. The callback is borrowed only for this call.
    using Progress = std::function<void(u16)>;
    virtual ~SessionInput() = default;
    // Nonblocking events on the logical schedule. The sink may log them
    // but must not re-enter the session or change the game.
    virtual void posted(const Notification&) {}
    virtual u16 notice(const Request&) = 0;
    virtual u16 animation(const Request& p, const Progress&) { return notice(p); }
    virtual u16 end_dialog(const Request&, u16 elapsed, const Progress&) { return elapsed; }
    virtual Command relocate(const Game&, const Request&) = 0;
};

// Host endpoints, borrowed for the session. Connect before choosing a game.
void connect_session(Game&, SessionInput&, const AudioData* sound = nullptr);
std::vector<AudioRequest> take_audio_requests(Game&);

enum class AllocationKind { behavior, caste };
Array<i32, 3> control_labels(const Game&, AllocationKind);
// Optional continuous controls. Each axis is a fraction of its full range,
// 0..65535. Direct share and percent commands require no control geometry.
std::optional<Command> allocation_at(AllocationKind, u16 across, u16 down);
i16 warning_percent(u16 fraction);
struct HistoryPlot {
    i16 label;
    Array<i16, 64> values, heights;
};
HistoryPlot history_plot(const Game&, i16 series, i16 height);

struct Score {
    // Percentages in CalcScore order. Mean black health, black food share,
    // brood survival, black share of losses, black share of new colonies,
    // black starts / (starts + kills), yard occupancy and house occupancy.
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
// Frontend command interface. submit checks admission and throws Fault on
// refusal, after any original refusal effects. Use availability for pure previews.
void submit(Game&, const Command&);
// Interactive input can first bring the logical view forward or scroll to
// reveal an explicit target. Replay sends those steps separately.
Availability dispatch(Game&, std::span<const Command>);
bool begin_pass(Game& g);
// True when the logical presentation pass ran (Ultra skips three of four).
bool finish_pass(Game& g);

}  // namespace simant
