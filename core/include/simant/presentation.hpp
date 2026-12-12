#pragma once

#include <initializer_list>
#include <span>
#include <string_view>
#include <vector>

#include "simant/content.hpp"

namespace simant {

// A caller can intercept external calls at entry. Without interception the
// logical presentation routines below keep their normal behaviour.
struct EffectArg {
    enum class Kind { number, reference, output };
    Kind kind;
    std::string_view name;
    std::int64_t value;

    EffectArg(int n) : kind(Kind::number), value(n) {}
    EffectArg(i16 n) : EffectArg(n.raw()) {}
    EffectArg(i32 n) : EffectArg(n.raw()) {}
    EffectArg(std::string_view symbol, i16 index)
        : kind(Kind::reference), name(symbol), value(index.raw()) {}
    explicit EffectArg(std::string_view home) : kind(Kind::output), name(home), value(0) {}
};

struct EffectReply {
    std::optional<std::int64_t> result;
    std::vector<std::int64_t> out;
};

struct EffectSink {
    virtual ~EffectSink() = default;
    virtual EffectReply call(std::string_view callee, std::span<const EffectArg> args) = 0;
};

void effect(Game& g, std::string_view callee, std::initializer_list<EffectArg> args = {});
std::int64_t reply(const Game& g, std::string_view callee);
std::int64_t reply(const Game& g, std::string_view callee, std::initializer_list<EffectArg> args);
// DOS comparison only. Preserve even muted calls, redundant arguments,
// probes and no-ops. No consumer of this trace supplies a reply.
struct AudioTrace {
    struct Call {
        std::string_view api;
        Array<i32, 6> args;
        std::size_t count{};
        bool music{}, effects{};
        u32 tick;
        friend bool operator==(const Call&, const Call&) = default;
    };
    std::vector<Call> calls;
};
void trace_audio(Game&, std::string_view callee, std::initializer_list<EffectArg> args = {});
void queue_music(Game&, i16 id);
void end_sequence(Game&);
void trace_effect_wait(Game& g);

// Logical command inputs. No host keyboard, audio device or clock in core.
struct EditInput {
    bool open;
    std::span<const i32> ticks; // one sample per admitted TickCount, in order
    LogicalClock* clock{}; // live logical-v2 session instead of vector samples
};

// Vectors supply a sample only if the original actually read the flags.
inline u8 keyboard_flags(std::optional<u8> sample) {
    // stop: host
    if (!sample) throw Fault("missing bios_keyboard_flags");
    return *sample;
}

// Logical results of translating one raw event during an eating animation.
// An inside click stays pending. An outside click also closes the picture.
// A frame close is consumed, so the wait can continue after the exposure.
enum class EatingEvent { idle, pending, inside, outside, close, redraw, redraw_pending };

struct EatingInput {
    bool narrow_display{};
    std::span<const EatingEvent> events{};
    // BIOS polls in order. A missing key differs from a key returning zero.
    // Once the supplied input is exhausted the remaining polls are idle.
    std::span<const std::optional<i16>> keys{};
    // One admission per exposed window, back to front. Empty for the
    // normal session (all open windows draw both hooks).
    std::span<const i16> window_draws{};
};

struct ActionInput {
    std::optional<u8> modifiers; // bits 0/1 shift, 3 alt
    EditInput edit;
    Window front{Window::other};
    // Isolated DOS comparisons only. A scheduled pass never reads these replies.
    std::span<const bool> song_done{};
    std::span<const bool> events{};
    // One admission per modal operation. Modal loops with other UI work
    // require the outer schedule and cannot be simulated as empty waits.
    std::span<const i16> modal_edit_draws{};
    bool map_open{}, edit_clip{};
    std::span<const bool> dialog_abort{}; // DialogAbortOrCont observations
    std::span<const bool> animation_open{}; // win_IsWinOpen(WIN_ANIMATION_DIALOG)
    EatingInput eating{};
};

// recon: PauseGame (src/ui/game_menu.c)
// recon: SetPause (src/ui/game_menu.c)
// Ends incompatible tools, writes pause and indefinite ribbon. No draws.
void pause_game(Game& g, i16 value);

// recon: SetDefaultWindPrompt (src/ui/scenario_dialogs.c)
// Indefinite pause/tool prompt or clear. No draws.
void set_default_prompt(Game& g, i16 mode = 1);

// recon: DrawCurBalloons (src/ui/edit_view.c)
// Text tokens use the supplied first identity and a zero-based list offset.
u32 message_token(const MessageList& list, i16 index);

// recon: EditMessage (src/ui/ribbon_messages.c)
// Updates both ribbon identities, deadlines and dirty flags. No draws.
void edit_message(Game& g, u32 token, i32 duration, i16 mode, i32 edit_tick, i32 map_tick);

// recon: DoEditUpdateDraw (src/ui/edit_view.c)
// Open Edit admits viewport redraw, including spider and balloon S draws,
// animation phases, speech and ribbon expiry. Closed Edit has no logical effects.
// Running speech draws S(32/64) then S(2/4) per expired channel. Visible
// spider draws S(4) for active palps and conditionally S(64), S(2), S(32).
void edit_update_draw(Game& g, EditInput& input);

// recon: GotoMyAnt (src/ui/view_commands.c)
// Sets tutorial marker, centers player, switches plane or resets map phase.
// Only the admitted Edit redraws can draw S.
void goto_my_ant(Game& g, EditInput& input);

// recon: YellowDialog (src/ui/yellow_commands.c)
// Both interruptible delays and the final close can expose windows.
// Edit speech/palps and Yard rain/swarms consume S in exposure order.
void eating_dialog(Game& g, ActionInput& input);

// recon: ABS (src/ui/view_dialog_helpers.c)
// Signed 16-bit magnitude for player movement. No state or draws.
i16 absolute(i16 value);

// recon: TickCount (src/platform/input_timer.asm)
// recon: MacTickCount (src/ui/view_dialog_helpers.c)
// Consume a logical sample. No RNG.
i32 next_tick(EditInput& input);
i32 mac_tick(EditInput& input);
i32 sample_mac_tick(const Game& g, EditInput& input);

// recon: SetAlarmDropState (src/ui/yellow_commands.c)
// Sets drop mode and the scent layer. Quiet affects sound only. No RNG.
void set_alarm_drop_state(Game& g, i16 state, i16 quiet);

// recon: DoLaserFire (src/ui/yellow_commands.c)
// recon: win_EditChanged (src/ui/edit_view.c)
// Refreshes Edit dimensions, bounds and dirty bit, invalidates Map. No RNG.
void edit_changed(Game& g);
void laser_fire(Game& g, const ActionInput& input);

// recon: PictStrnDialog (src/ui/scenario_dialogs.c)
// recon: YellowDialog (src/ui/yellow_commands.c)
// recon: UpdateEverything (src/ui/view_dialog_helpers.c)
// Only admitted Edit draws change speech, ribbon, dirty flags and S.
void modal_draws(Game& g, ActionInput& input);
// recon: PictStrnDialog (src/ui/scenario_dialogs.c)
// A forced picture bypasses the events option.
void picture_dialog(Game& g, ActionInput& input, i16 picture, i16 text, i16 force);

// recon: SpiderDialog (src/ui/scenario_dialogs.c)
// Takes S(2) for the text variant before the forced dialog.
void spider_dialog(Game& g, ActionInput& input);

// recon: YellowBirth (src/ui/yellow_commands.c)
// Restores health, commands, Life, queen and caste counts. Digging and redraws draw S.
void yellow_birth(Game& g, i16 plane, i16 x, i16 y, i16 type, i16 mode, ActionInput& input);

// recon: YellowDeath (src/ui/yellow_commands.c)
// Releases cargo, records losses and selects rebirth. S(5) on 0,1,2,5..9,
// plus animation, dialog, terrain and redraw draws.
void yellow_death(Game& g, i16 cause, ActionInput& input);

// recon: SpecialXfer (src/ui/yellow_commands.c)
// Needs an interactive colony selection and patch change, with redraw/patch draws.
void special_transfer(Game& g);

// recon: EditMessage (src/ui/ribbon_messages.c)
// Consume the ordered samples only for admitted timed posts. No RNG.
void timed_message(Game& g, u32 token, i32 duration, i16 mode, EditInput& input,
                   std::optional<Anchor> anchor = {});

// recon: mySongIsDone (src/sound/game_interface.c)
// Isolated function probes only. Never called by the session.
bool isolated_song_done(Game& g, ActionInput& input);

// recon: EggBalloons (src/ui/edit_view.c)
// recon: FightBalloons (src/ui/edit_view.c)
// recon: QueenBalloons (src/ui/edit_view.c)
// recon: RestBalloons (src/ui/edit_view.c)
// Retain a visible speech target or replace its pending point and plane.
// No draws here. DrawCurBalloons makes the choices on an admitted redraw.
void report_balloon(const View& view, SpeechTarget& target, i16 x, i16 y, i16 plane);
void request_balloon(Game& g, std::string_view name, SpeechTarget& target, i16 x, i16 y, i16 plane);

// recon: HistUpdate (src/ui/history_window.c)
// Record the ten series in the history ring and advance its cursor. No draws.
void history_update(Game& g);

// recon: DoTroph (src/ui/yellow_commands.c)
// Face the donor, admit Edit redraw (including its S draws), then restore health
// and post the feeding message.
void do_troph(Game& g, i16 x, i16 y, i16 dir, ActionInput& input);

struct EndGameInput {
    bool select_theme;    // isolated EndGameDialog probe, including dismissal
    i16 scenario;        // fresh scenario selected by NewGame
};

// recon: EndGameDialog (src/ui/scenario_dialogs.c)
// One S(2) on the first result poll, then NewGame resets the world and RNG.
// The dialog score is local. Load and quit require separate session transitions.
void end_game_dialog(Game& g, std::optional<EndGameInput> input);

// Logical window state and inputs for synchronous redraws and the payoff.
struct YardViewInput {
    bool yard_open, map_open, narrow_display;
    ActionInput& action; // shares the calling step's clock and dialog observations
    // One admission per win_Open(Yard) or win_Swap(Map, Yard), in order.
    // win_DrawWindow can invoke neither hook (0), content only (2), or both (3).
    std::span<const i16> window_draws{};
};

// recon: DrawMap (src/ui/map_window.c)
// A transfer can expire the ribbon and propagate the foot redraw flag.
// A yard redirect admits the same redraws and S draws as the payoff.
void draw_transfer_map(Game& g, YardViewInput input);

void redraw_yard(Game& g, YardViewInput& input, i16 flags = 7);
void select_yard_plane(Game& g, YardViewInput& input);
void map_to_yard(Game& g, YardViewInput& input);

// recon: DrawSimPayoff (src/ui/intro_credits.c)
// Selects yard plane and graphical mode. Synchronous draws can expire
// ribbons and speech, draw 14 S(400)/S(150) rain pairs, update swarm
// offsets with S(3) pairs and conditional black S(16) pairs, and update Edit.
// The animation consumes clock and dismissal observations.
// A running session supplies the window state and times out after ten
// seconds unless a dismissal is supplied by the caller or SessionInput.
void draw_sim_payoff(Game& g, const YardViewInput* input, u16 elapsed = 10 * 18);

}  // namespace simant
