#pragma once

#include <memory>
#include "simant/step.hpp"

namespace simant {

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
    Point origin, surface, black, red;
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
    i32 last_theme_time;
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

struct SessionInput;

// The comparison and session clients own the entire historical state by value.
struct Game : Simulation {
    Game();
    SessionInput* input = nullptr; // borrowed, optional synchronous modal replies
    View view;
    Schedule schedule;
private:
    ActionInput& action_samples(StepInput) const;
protected: // The causal comparison substitutes one schedule boundary at a time.
    bool graphical_yard() const override;
    bool showing_plane(i16) const override;
    i32 animal_time(StepTime) const override;
    u32 audio_tick() const override;

    void init_control_geometry() override;
    void clear_message_delay() override { view.message_delay = 0; }
    void reset_patch() override;
    void reset_yard() override;
    void locate_player() override;
    void clear_scent_layer() override;
    void high_mode_spill() override;
    void begin_speech() override;
    void speech(Speech, i16, i16, i16) override;
    void human_message() override;
    void on_prompt(i16, i16, StepTime) override;
    void on_attack(StepTime) override;
    void on_default_prompt() override;
    void on_alarm(i16) override;
    void birth_song(StepInput, bool) override;
    void birth_flush() override;
    void birth_delay(StepInput) override;
    void birth_frame(StepInput, i32) override;
    void death_exposure(StepInput) override;
    void on_insanity(StepInput) override;
    void on_predator(StepInput, i16) override;
    void on_yellow_notice(StepInput, i16, i16) override;
    void alarm_changed() override;
    void on_experiment() override;
    void on_dig_refused(StepTime, i16, i16, i16) override;
    void on_inspect(StepInput, i16, i16, i16) override;
    void on_tool_sample() override;
    void on_tool_applied(StepInput, i16) override;
    void on_transfer(const YardViewInput*) override;
    i32 lesson_time(StepTime) const override;
    i16 lesson_navigation() const override;
    bool lesson_action(LessonGoal, StepInput) const override;
    void on_lesson(StepInput, i16) override;
    void on_advice(StepTime, i16, i16) override;
    void on_new_player(bool) override;
    void on_tool_choice() override;
    void on_body_transition(bool) override;
    void on_queen_stock() override;
    void on_controls_ready() override;
    void on_patch_lost(YardViewInput*) override;
    void on_laser(StepInput) override;
    void on_theme(StepTime) override;
    void on_track(StepTime) override;
    void on_edit(StepTime) override;
    void on_eating(StepInput) override;
    void on_picture(StepInput, i16, i16, i16) override;
    void on_forced_picture(i16) override;
    void on_fight(StepInput, i16, i16) override;
    void on_relocation(StepInput) override;
    void on_payoff(const YardViewInput*) override;
    void on_result(const EndGameInput*) override;
};
}  // namespace simant
