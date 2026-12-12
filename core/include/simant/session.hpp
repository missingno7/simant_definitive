#pragma once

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
                      save, load };
    Kind kind;
    i16 value{}, y{}; // speed, plane, scent, or tile x and y
    Window window{Window::other};
    // Edit commands use the displayed plane. An explicit plane must match it.
    std::optional<i16> plane{};
    bool retain_load{}, allow_special_exchange{};
    i16 modal_edit_draws{}; // redraws admitted during a birth or transfer dialog
    // select_tool uses value=0..6 and an optional submenu choice. A tile command
    // starts at (value,y), then receives one tile per held-button observation.
    // For yard_place_queen the same span supplies subsequent held placements.
    std::optional<i16> subtype{};
    bool reverse{}; // remove wall/food, reverse dig/fill or decrease scent
    std::span<const Point> held_tiles{};
    SaveBytes* buffer{}; // save output or load input, borrowed during apply_command
};

// Apply zero or more commands, then begin one pass. True is the after_step
// observation boundary. Finish even an idle pass before the next command.
// The profile stops at the last observation without finishing that pass.
void apply_command(Game& g, Command command);
bool begin_pass(Game& g);
void finish_pass(Game& g);

}  // namespace simant
