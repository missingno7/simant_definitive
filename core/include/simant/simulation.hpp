#pragma once

#include <optional>
#include <memory>
#include <vector>

#include "simant/array.hpp"
#include "simant/audio.hpp"
#include "simant/identity.hpp"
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
    Point patch, selected;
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

struct Content;
struct EffectSink;
struct AudioTrace;
struct StepTime;
struct StepInput;
struct YardViewInput;
struct EndGameInput;

enum class LessonGoal;
enum class Speech { fight, egg, rest, queen };

// Source locations are DOS / Win16, by reconstructed function in docs/engine.md.
// Defaults reproduce DOS. The product selects each correction at construction.
struct Rules {
    bool always_try_meow{};          // D12 SimCat 863 / 865
    bool finish_crossing{};          // D12 DoAntMoveY 198 / 187,200
    bool omit_fight_frames{};        // D12 AnimYellowFight 348 / 330
    bool omit_insanity_frames{};     // D12 AnimYellowInsane 423 / 405
    bool emit_bark_request{};        // D12/D14 MakeBark 1031 / 1037, bypass only the view gate
    bool omit_tool_pitch{};          // D12 DropWall, ExpKillAnts 209,499 / 224,517
    bool omit_chatter_roll{};        // D12 MoveSpider 108 / 125
    bool automatic_queens{};         // D13 NewGame 295 / 145
    bool skip_dying_scan{};          // D13 SpiderScan 513 / 542
    bool reject_finished_orders{};   // D13 YellowCommand 1041 / 1172
    bool cancel_tools_on_death{};    // D13 YellowDeath 526 / 617
    bool reset_experiment_body{};    // D13 EditToolsMenu 86 / 157, MapToolsMenu 131 / 125
    bool keep_controlled_spider{};   // D13 DoLifeExchange 660 / 711
    bool restrict_exchange{};        // D13 DoLifeExchange 660-816 / 778-821
    bool consume_drop{};             // D13 DropMyFood/Rock/Egg 874,969,1023 / 903,1004,1058
    bool nonzero_yard_seed{};        // D15 RandWorld 221 / 224, MakeMap 52 / 47
    bool stop_zero_retry{};          // D15 GetOutB/R 1068,951 / 1078,966
    bool require_queen_space{};      // D15 CheatKeys 57 / 69
    bool skip_negative_row{};        // D15 SmoothEdgesB/R 389,447 / 406,464
    bool clip_footprint{};           // D15 FootFall 1059 / 1065
    bool bound_lion_probes{};        // D15 DoAntLions 205 / 205
    bool bound_player_probe{};       // D15 IsItYellow 1426 / 1465
    bool allow_empty_experiment{};   // D15 YellowDeath 526 / 607
};

struct Simulation {
    Simulation();
    Simulation(const Simulation&) = default;
    const Rules& rules() const { return rules_; }

  protected:
    // Only the owning simulation sets policy. Assigning through a base
    // reference must not replace the engine's policy with another client's.
    Rules rules_;
    Simulation& operator=(const Simulation&) = default;

  public:
    // recon: YellowCommand (src/ui/yellow_commands.c)
    bool reject_yellow_command() const {
        return rules_.reject_finished_orders && (player.mode > 1 || over);
    }
    virtual ~Simulation() = default;
    EffectSink* effects = nullptr; // isolated probes only
    std::shared_ptr<const Content> content;
    identity::Table identities;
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
    std::vector<AudioRequest> audio;
    AudioTrace* audio_trace{}; // optional, write-only instrumentation for DOS comparisons
    Clocks clocks;
    i16 type, just_transferred, dirty, over, black_won, forced_attacks;
    i16 lesson{1}, lesson_given;
    i32 lesson_threshold;
    i16 lesson_temp, tutor_count, lesson_wait;

    SimRng sim;
    RuntimeRng runtime;
    Tables tables;
    // Decoded, word-flipped startup object 1000/kind 9. Never substitute a
    // computed sine or silently read an unsupplied word as zero.
    Array<std::optional<i16>, 64> sine;

    // Synchronous boundaries. Only the reference game implements a desktop.
    virtual bool graphical_yard() const { return false; }
    virtual bool showing_plane(i16) const;
    virtual i32 animal_time(StepTime) const;
    virtual u32 audio_tick() const { return {}; }

    virtual void init_control_geometry() {}
    virtual void clear_message_delay() {}
    virtual void reset_patch() {}
    virtual void reset_yard() {}
    virtual void locate_player() {}
    virtual void clear_scent_layer() {}
    virtual void high_mode_spill();
    virtual void begin_speech() {}
    virtual void speech(Speech, i16, i16, i16) {}
    virtual void human_message() {}
    virtual void on_prompt(i16, i16, StepTime);
    virtual void on_attack(StepTime);
    virtual void on_default_prompt() {}
    virtual void on_alarm(i16);
    virtual void birth_song(StepInput, bool);
    virtual void birth_flush();
    virtual void birth_delay(StepInput);
    virtual void birth_frame(StepInput, i32);
    virtual void death_exposure(StepInput);
    virtual void on_insanity(StepInput);
    virtual void on_predator(StepInput, i16);
    virtual void on_yellow_notice(StepInput, i16, i16);
    virtual void alarm_changed();
    virtual void on_experiment();
    virtual void on_dig_refused(StepTime, i16, i16, i16);
    virtual void on_inspect(StepInput, i16, i16, i16);
    virtual void on_tool_sample();
    virtual void on_tool_applied(StepInput, i16);
    virtual void on_transfer(const YardViewInput*);
    virtual i32 lesson_time(StepTime) const;
    virtual i16 lesson_navigation() const;
    virtual bool lesson_action(LessonGoal, StepInput) const;
    virtual void on_lesson(StepInput, i16);
    virtual void on_advice(StepTime, i16, i16);
    virtual void on_new_player(bool);
    virtual void on_tool_choice();
    virtual void on_body_transition(bool);
    virtual void on_queen_stock();
    virtual void on_controls_ready();
    virtual void on_patch_lost(YardViewInput*);
    virtual void on_laser(StepInput);
    virtual void on_theme(StepTime);
    virtual void on_track(StepTime);
    virtual void on_edit(StepTime);
    virtual void on_eating(StepInput);
    virtual void on_picture(StepInput, i16, i16, i16);
    virtual void on_forced_picture(i16);
    virtual void on_fight(StepInput, i16, i16);
    virtual void on_relocation(StepInput);
    virtual void on_payoff(const YardViewInput*);
    virtual void on_result(const EndGameInput*);
};
}  // namespace simant
