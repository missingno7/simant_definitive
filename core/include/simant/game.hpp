#pragma once

#include <optional>

#include "simant/array.hpp"
#include "simant/rng.hpp"

namespace simant {

namespace game_type {
inline constexpr i16 tutorial = 0, quick = 1, full = 2, experimental = 3;
}

// Consumer constants from include/{game,ant,world}_ids.h in simant_recon.
namespace game_tool {
inline constexpr i16 normal = -1, life_transfer = 10, spider_target = 11;
}

namespace ant_ids {
inline constexpr i16 surface_limit = 1000, nest_limit = 500, rebuild_limit = 997;
inline constexpr i16 forage_mode = 2, queen_mode = 9;
}

namespace tile_ids {
inline constexpr i16 yard_hole = 0x50, nest_hole = 0x18;
inline constexpr i16 grass_first = 0x1c, grass_last = 0x1f;
inline constexpr i16 dirt_first = 0x20, dirt_last = 0x2e, smooth_dry_last = 0x2f;
}

using Point = Array<i16, 2>; // x, y
using SurfaceGrid = Array<Array<u8, 64>, 128>;
using NestGrid = Array<Array<u8, 64>, 64>;
using ScentGrid = Array<Array<u8, 32>, 64>;
using PopulationGrid = Array<Array<u8, 16>, 12>;

// Slots keep their order and the extra unsaved entry. A zero type is a tombstone.
// Type bits 0..2 store direction or egg age, 3..6 caste and 7 colony.
template <std::size_t Capacity>
struct AntList {
    Array<u8, Capacity + 1> x, y, type, mode, status;
    i16 end; // exclusive, including tombstones
};

struct Surface {
    SurfaceGrid terrain, life; // [x][y] on every plane
    AntList<ant_ids::surface_limit.raw()> ants;
    ScentGrid alarm, reserved_scent;
    ScentGrid alarm_snapshot;
    Array<u8, 100> rain_x, rain_y;
    i16 clear_rain;
    i16 terrain_set, tileset_id{1000}, barrier, drop_direction;
    i16 food;
    Point last_food_drop;
};

struct Nest {
    NestGrid terrain, life, exits;
    Array<u8, 64> holes; // surface y (= nest x) -> surface x, zero if absent
    Point last_hole, last_exit;
    i32 total_x, total_y;
    i16 dug, center_x, center_y;
    AntList<ant_ids::nest_limit.raw()> ants;
};

struct Colony {
    Nest nest;
    ScentGrid home_scent, trail_scent; // half-resolution surface coordinates
    i16 food, health, queens, lost;
    i16 eat_count, fly_away;
    Array<i16, 20> mode_counts; // current pass, by colony across all three lists
    Point last_egg;
    Array<i16, 6> castes; // eggs, workers, soldiers, males, new queens, queens
    i16 adults, swarm_count, stored_queens;
    i16 swarm_delay, previous_colonies;
    i16 colonies_started, colonies_killed;
    i32 eaten, expired, killed;
};

struct Player {
    i16 plane, x, y, direction, type, color, mode, sprite_base;
    i16 egg_carried{253}, drop_alarm, nest_started, reborn_x, reborn_y;
    i16 health, health_countdown, warn_health, wants_food;
    i16 egg, scent, food_kind{-1};
    i16 goal_plane, goal_x, goal_y, last_x, last_y;
    i16 command, move, distance, previous_distance, steps, crazy_count;
};

struct Spider {
    i16 enabled, x, y, direction, reverse, mode, command;
    i16 target, target_life, user_x, user_y;
    i16 burp_count, eat_count, corpse_base, cycle, cycle2, revenge;
};

struct AntLions {
    Array<u8, 10> x, y, mode, hold, frame;
    i16 end, initial, eaten;
};

struct Creatures {
    Spider spider;
    AntLions lions;
    Array<i16, 3> sow_x, sow_y, sow_direction, sow_underneath;
    i16 pillar_state, pillar_x, pillar_y, pillar_segment, pillar_direction;
    Array<i16, 6> pillar_map;
};

struct Yard {
    Point patch;
    Array<Array<i16, 12>, 16> seeds; // [y][x], populations use [x][y]
    PopulationGrid black, red;
    i16 red_colonies, house_colonies, for_sale, rain;
    i16 boy_x{180}, boy_y{73}, boy_direction{2}, boy_turn_count{12}, boy_wait{20};
    i16 boy_here, boy_patch_x, boy_patch_y, boy_frame, boy_stand_count;
    i16 boy_message, boy_message_offset;
    i32 boy_message_count;
    i16 node_count, node_number, mowing, mow_x, mow_y;
    i32 bird_delay, cat_delay;
    i16 bird_on, bird_frame, cat_on, cat_cycle, cat_frame;
    i16 dog_x, dog_y, dog_frame, dog_direction, dog_turn_count;
    i16 foot_here, foot_toggle, foot_x, foot_y;
};

struct History {
    Array<i16, 64> black_population, red_population, black_food, red_food;
    Array<i16, 64> black_health, red_health, surface_food, expired, eaten, killed;
    i16 start, count{63};
    i32 eggs_laid, eggs_died, score;
};

struct Allocation {
    i16 automatic, show_percent, button;
    Array<i16, 3> defaults;
    Array<u16, 3> levels;
    Array<Array<u16, 3>, 4> presets;
};

struct Controls {
    Allocation activity, caste;
    Array<i16, 7> ideal_caste; // first four words are the production targets
    i16 tool, experimental_tool, saved_pause, always_healthy, never_hungry, invincible;
    i16 special_actions; // first word of the eight-byte owner
    Array<u8, 6> special_tail;
    i16 messages{1}, picture_dialogs{1};
    i16 silly;
    Array<u8, 2> silly_tail;
};

// Logical identities for LoadStringAnt lists. The caller supplies the length
// from the decoded resource and the first nonzero token. No DOS pointer access.
struct MessageList {
    u32 first;
    i16 length;
};

struct SpeechTarget {
    Point current, pending;
    i16 plane, pending_plane, count;
};

struct SpeechChannel {
    MessageList messages;
    i32 deadline;
    i16 want, index;
};

struct Balloons {
    SpeechTarget fight, egg, queen, rest;
    SpeechChannel black, red, eggs, queens, resting, spider;
    i16 last_spider_mode, count;
    Array<Point, 6> points;
    Array<i16, 6> planes, styles;
    Array<u32, 6> tokens;
};

struct View {
    i16 plane, mode{1}, yard_mode, scent_layer{-1}, edit_mode;
    Point origin, surface, black, red, yard;
    i16 columns, rows; // logical viewport supplied by the caller
    i16 edit_columns, edit_rows, scroll_max_x;
    Point knob_size;
    u32 message_delay;
    // Logical text identities, zero means no ribbon.
    u32 edit_message;
    i32 map_message, edit_deadline, map_deadline;
    i16 edit_dirty{1}, map_pending;
    i16 map_phase;
    i16 tile_width{16}, tile_height{16};
    i8 display_mode{-1};
    MessageList prompts;
    Balloons balloons;
    i32 last_theme_time, time_temp;
    i16 last_theme;
};

struct Clocks {
    u32 game_time;
    i16 cycle, yard_cycle, speed, paused;
};

// Initialized simulation data, mutable through the same bindings as the other fields.
struct Tables {
    Array<i8, 8> dx, dy;
    Array<i8, 8> search_dirs;
    Array<i8, 16> uncarry;
    Array<i8, 48> red_hatch_castes;
    Array<u8, 4> food_dx, food_dy;
    Array<u8, 8> hole_border, sow;
    Array<u8, 8> lion_ring;
    Array<u8, 25> knob;
    Array<u8, 9> penny, clip;
    Array<u8, 20> plug_v, plug_h;
    Array<u8, 150> rocks5;
    Array<u8, 54> rocks3;
    Array<i16, 4> edit_modes;
    // Unused suffixes of the canonical speed, map mode and dirty-flag owners.
    Array<u8, 12> speed_tail;
    Array<u8, 2> map_mode_tail;
    Array<u8, 74> dirty_tail;
};

struct EffectSink;

struct Game {
    EffectSink* effects = nullptr; // borrowed for the duration of a call
    Game();

    Surface surface;
    Colony black, red;
    i16 ant_index; // shared descending list cursor
    i16 next_black_caste{2}, red_strategy;
    Array<i16, 32> census;
    i16 water_table, warn_black_health;
    Player player;
    Creatures creatures;
    Yard yard;
    History history;
    Controls controls;
    View view;
    Clocks clocks;
    i16 type, just_transferred, dirty, over, black_won, forced_attacks;
    i16 lesson{1}, lesson_given;
    i16 lesson_temp;

    SimRng sim;
    RuntimeRng runtime;
    Tables tables;
    // Decoded, word-flipped startup object 1000/kind 9. Never substitute a
    // computed sine or silently read an unsupplied word as zero.
    Array<std::optional<i16>, 64> sine;
};
}  // namespace simant
