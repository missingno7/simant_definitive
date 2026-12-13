#pragma once

#include <memory>
#include <optional>
#include <vector>

#include "simant/array.hpp"
#include "simant/audio.hpp"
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

// DoAntSimA.queen-machine-bytes. Only the reachable prefix of the
// descriptor table is visible to the red trail. None of this is saved.
struct TrailNeighbours {
    Array<u8, 256> header;
    Array<u8, 306> shortage_format;
    Array<u8, 1601> descriptors;
    bool changed{};
};

struct Surface {
    // Diagnostic only. Follow each displaced byte with its live record.
    struct Displacement { u8 x, y; };
    Array<Displacement, ant_ids::surface_limit.raw() + 1> displaced;
    SurfaceGrid terrain, life; // [x][y] on every plane
    AntList<ant_ids::surface_limit.raw()> ants;
    ScentGrid alarm, reserved_scent;
    ScentGrid alarm_snapshot;
    Array<u8, 100> rain_x, rain_y;
    i16 clear_rain;
    i16 terrain_set, tileset_id{1000}, barrier, drop_direction;
    i16 food;
    Point last_food_drop;
    i16 next_feed{40};
    i16 dead_index;
    Array<u8, 100> dead_x, dead_y;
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
    i16 strategy;
    Array<u8, 50> swarm_x, swarm_y; // signed offsets when drawn
    i16 adults, swarm_count, stored_queens;
    Array<i16, 6> activity_counts;
    i16 swarm_delay, previous_colonies;
    i16 colonies_started, colonies_killed;
    i32 eaten, expired, killed;
};

struct RedInitiator {
    i16 active, task, plane, x, y, dest_x, dest_y;
};

struct Player {
    i16 plane, x, y, direction, type, color, mode, sprite_base;
    i16 egg_carried{253}, drop_alarm, nest_started, reborn_x, reborn_y;
    i16 health, health_countdown, warn_health, wants_food;
    i16 egg, scent, food_kind{-1};
    i16 fuzzy_x, fuzzy_y;
    i16 goal_plane, goal_x, goal_y, last_x, last_y;
    i16 command, move, distance, previous_distance, steps, crazy_count, crazy_direction, crazy_rotation;
    i16 died;
    i16 target_index, target_life, target_plane, target_x, target_y, started_fight;
};

struct Spider {
    i16 enabled, x, y, direction, reverse, mode, command;
    i16 chased;
    i16 target, target_life, user_x, user_y;
    i16 burp_count, eat_count, corpse_base, cycle, cycle2, revenge, death_count;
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
    i16 black_colonies, colony_update{1}, rain_count;
    i16 migrate_x, migrate_y, swarm_center_x, swarm_center_y;
    Array<i16, 12> grass;
    i16 last_mow_x, last_mow_y;
    i16 bird_x, bird_y, bird_goal_x, bird_goal_y;
    i16 cat_x, cat_y, cat_direction;
    i16 dog_patch_x, dog_patch_y;
    i32 dog_bark_delay;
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
    Array<u8, 72> graph_colors; // Only bytes 20..39 travel in SaveRec 99.
    Array<i16, 4> graphs;
    i16 free_colors{15};
    Array<i16, 20> colors;
    Array<i8, 10> shown;
    Array<i16, 64> black_population, red_population, black_food, red_food;
    Array<i16, 64> black_health, red_health, surface_food, expired, eaten, killed;
    i16 start, count{63};
    i32 eggs_laid, eggs_died, score;
};

struct Allocation {
    i16 preset, display_percent{1}; // live window state, separate from saved ShowPercent
    i16 automatic, show_percent, button;
    Array<i16, 3> defaults;
    Array<u16, 3> levels;
    Array<Array<u16, 3>, 4> presets;
};

struct Controls {
    i16 global_key, lay_down_queen, make_mode{2};
    Allocation activity, caste;
    Array<i16, 7> ideal_caste; // first four words are the production targets
    i16 tool, experimental_tool, saved_pause, always_healthy, never_hungry, invincible;
    Array<i8, 8> experiment_subtypes;
    Point experiment_last;
    u8 experiment_repeat;
    i16 special_actions; // first word of the eight-byte owner
    Array<u8, 6> special_tail;
    i16 autotrack, music{1}, effects{1};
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

// Logical state read and changed by the original schedule. Physical cameras,
// visible panels, display dimensions and frame cadence are never stored here.
// See logical_view() for a single read-only projection including open views
// (Schedule) and effect switches (Controls), kept in their bound storage.
struct View {
    Array<i16, 16> info_cards;
    i16 info_index, info_card{0x80};
    i16 plane, mode{1}, yard_mode, scent_layer{-1}, edit_mode;
    Point origin, surface, black, red, yard;
    i16 columns, rows; // reference viewport in tiles
    i16 edit_columns, edit_rows, scroll_max_x;
    Point knob_size;
    Point eating_offset;
    Array<u8, 14> eating_tail;
    bool eating_overlay{}; // overlay admitted before the second sound
    Array<i16, 4> edit_rect; // left, top, right, bottom from the logical Edit object
    Array<i16, 4> alternate_edit_rect; // layout input for win_toggle_zoom
    bool edit_zoomed{};
    u32 message_delay;
    // Logical text identities, zero means no ribbon.
    u32 edit_message;
    i32 map_message, edit_deadline, map_deadline;
    i16 edit_dirty{1}, map_pending;
    i16 map_phase, map_blocked;
    i16 tile_width{16}, tile_height{16};
    i8 display_mode{-1};
    MessageList prompts, advice;
    i16 old_plane, map_force, last_yard_mode{-1}, hide_map_actors;
    Balloons balloons;
    i32 last_theme_time, time_temp;
    i16 last_theme;
    // Presentation-only results of the last admitted draw. No saved DOS globals.
    std::optional<i16> palp_variant;
    std::optional<Array<Point, 14>> raindrops;
    bool balloon_shown{}; // DrawBalloons leaves the displayed message in slot zero.
};

enum class Window { other, edit, map, behavior, caste, history, yard, info, minimap, score, population,
                    player_help, end_game, save_prompt, animation };

enum class Prompt { yes_no, yes_no_cancel, retry_cancel, save_decision };

struct Game;

// logical-v2. The software counter is the only time source.
struct LogicalClock {
    u32 tick, bios{0xc0058};
    u16 countdown, charged;
    i32 dialog_stamp;
    i16 dialog_delay;
    bool midnight{};
    void advance();
    bool waited_enough(i32& stamp, i16 delay) const;
    // The optional game records translated event polls for comparison.
    void wait_dialog(i16 seconds, Game* g = nullptr);
    void delay(u16 ticks, Game* g = nullptr);
    // recon: MacTickCount (src/ui/view_dialog_helpers.c)
    i32 mac() const { return i32(tick) * 3; }
};

struct Schedule {
    LogicalClock clock;
    std::vector<Window> windows; // front first
    i16 phase;
    std::optional<i32> deadline; // engaged between simulation and redraw
    u16 first_sim;
    u32 first_runtime;
    bool first_step{};
    bool retain_load{}; // requested modifier at the deferred drop
    bool relocating{}; // SpecialXfer owns the next Yard event
    // No continuation of that step is possible until SpecialXfer accepts a patch.
    std::vector<Point> relocation_choices;
    bool cancelled{};
    // recon: main (src/startup/main.c), record main.yard-stamp. main never
    // initializes its yard refresh stamp; the slot holds what the C runtime
    // startup left there, which depends on the DOS host and environment. This
    // is the value of the reference launch the captures come from. It is later
    // than any early tick, so the first test is due. One stamp per process.
    i32 yard_stamp{0x7FE20000};
    bool started{};
    bool end_chooser{};
    std::optional<Prompt> prompt;
    bool quitting{}; // selects the dirty-game question
    // mode is absent where the original has no activity to name (MagnifyMenu.yard-plane).
    struct Inspection { i16 list, index; std::optional<i16> mode; i16 load; };
    std::optional<Inspection> inspection;
    std::optional<i16> dialog_result; // returned to the calling menu or file operation
    bool open(Window window) const;
};

struct Clocks {
    u32 game_time;
    i32 iteration;
    i16 cycle, yard_cycle, speed, paused;
};

// Initialized simulation data, mutable through the same bindings as the other fields.
struct Tables {
    Array<i8, 8> dx, dy;
    Array<i8, 4> boy_dx, boy_dy;
    Array<i8, 16> caste_modes;
    Array<Array<i8, 8>, 6> soldier_modes;
    Array<Array<i8, 8>, 6> worker_modes;
    Array<Array<i8, 8>, 9> turn;
    Array<u8, 8> caste_choices;
    Array<u8, 48> mode_choices;
    // Yard-local route, pose and movement data in original storage widths.
    Array<i8, 6> dog_a, dog_b;
    Array<i8, 4> dog_c;
    Array<i8, 6> dog_d;
    Array<i8, 22> node_len;
    Array<u8, 4> kid_f0, kid_x0, kid_y0;
    Array<u8, 4> kid_f1, kid_x1, kid_y1;
    Array<u8, 20> kid_f2, kid_x2, kid_y2;
    Array<u8, 20> kid_f3, kid_x3, kid_y3;
    Array<u8, 4> kid_f4, kid_x4, kid_y4;
    Array<u8, 4> kid_f5, kid_x5, kid_y5;
    Array<u8, 12> kid_f6, kid_x6, kid_y6;
    Array<u8, 12> kid_f7, kid_x7, kid_y7;
    Array<u8, 6> kid_f8, kid_x8, kid_y8;
    Array<u8, 6> kid_f9, kid_x9, kid_y9;
    Array<u8, 4> kid_f10, kid_x10, kid_y10;
    Array<u8, 4> kid_f11, kid_x11, kid_y11;
    Array<u8, 6> kid_f12, kid_x12, kid_y12;
    Array<u8, 6> kid_f13, kid_x13, kid_y13;
    Array<u8, 4> kid_f14, kid_x14, kid_y14;
    Array<u8, 4> kid_f15, kid_x15, kid_y15;
    Array<i16, 8> kid_f20;
    Array<u8, 8> kid_x20;
    Array<u8, 8> kid_y20;
    Array<i16, 5> kid_f21;
    Array<u8, 6> kid_x21;
    Array<u8, 6> kid_y21;
    Array<u8, 22> node_next0, node_next1, node_next2;
    Array<i16, 9> out_f;
    Array<u8, 10> out_x, out_y, out_chance, out_next;
    Array<u8, 12> frame_dir;
    Array<i8, 4> step_anim;
    Array<i8, 4> dir_frame;
    Array<i16, 4> foot_dx, foot_dy;
    Array<i8, 4> kid_dx, kid_dy;
    Array<u8, 6> patch_x, patch_y;
    Array<i8, 10> dx9, dy9;
    Array<i8, 8> spider_x, spider_y, seat_x, seat_y;
    Array<i8, 8> search_dirs;
    Array<i8, 16> uncarry;
    Array<i8, 48> red_hatch_castes;
    Array<i16, 16> carrying;
    Array<u8, 16> combat_level, combat_odds;
    Array<u8, 4> food_dx, food_dy;
    Array<u8, 8> hole_border, sow;
    Array<u8, 16> nest_fight_mode;
    Array<i8, 30> tutorial_x, tutorial_y, tutorial_black, tutorial_red;
    Array<u8, 8> lion_ring;
    Array<u8, 25> knob;
    Array<u8, 9> penny, clip;
    Array<u8, 20> plug_v, plug_h;
    Array<u8, 150> rocks5;
    Array<u8, 54> rocks3;
    Array<i16, 4> edit_modes;
    // The first four words after GameSpeed are the signed pass delays.
    Array<u8, 12> speed_tail;
    Array<u8, 2> map_mode_tail;
    Array<u8, 74> dirty_tail;
};

struct AudioTrace;
struct EffectSink;
struct SessionInput;
struct Content;

struct Game {
    EffectSink* effects = nullptr; // borrowed for the duration of a call
    SessionInput* input = nullptr; // borrowed, optional synchronous modal replies
    std::shared_ptr<const Content> content; // immutable decoded game text
    Game();

    Surface surface;
    std::optional<TrailNeighbours> trail_neighbours;
    Colony black, red;
    u16 black_mode_residue; // DoAntSimA.high-mode, unowned word after SpidX
    i16 ant_index; // shared descending list cursor
    i16 next_black_caste{2};
    RedInitiator initiator;
    Array<i16, 32> census;
    i16 water_table, warn_black_health;
    Player player;
    Creatures creatures;
    Yard yard;
    History history;
    Controls controls;
    View view;
    std::vector<AudioRequest> audio;
    AudioTrace* audio_trace{}; // optional, write-only instrumentation for DOS comparisons
    Clocks clocks;
    Schedule schedule;
    i16 type, just_transferred, dirty, over, black_won, forced_attacks;
    i16 lesson{1}, lesson_given;
    i16 lesson_temp, tutor_count, lesson_wait;

    SimRng sim;
    RuntimeRng runtime;
    Tables tables;
    // Decoded, word-flipped startup object 1000/kind 9. Never substitute a
    // computed sine or silently read an unsupplied word as zero.
    Array<std::optional<i16>, 64> sine;
};
}  // namespace simant
