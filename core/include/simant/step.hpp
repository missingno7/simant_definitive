#pragma once

#include <initializer_list>
#include <span>
#include <string_view>
#include "simant/simulation.hpp"

namespace simant {

// Ordinary steps take explicit clock and modifier inputs. Only the reference
// adapter dereferences these borrowed samples, at the exact site of each call.
struct EditInput;
struct ActionInput;
struct StepTime {
    EditInput* samples{};
    i32 mac{};
};

struct StepInput {
    std::optional<u8> modifiers;
    StepTime time;
    ActionInput* samples{};
};

// Vectors supply a sample only if the original actually read the flags.
inline u8 keyboard_flags(std::optional<u8> sample) {
    // stop: host
    if (!sample) throw Fault("missing bios_keyboard_flags");
    return *sample;
}

// A function probe can intercept external calls at entry.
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

void effect(Simulation& g, std::string_view callee, std::initializer_list<EffectArg> args = {});
std::int64_t reply(const Simulation& g, std::string_view callee);
std::int64_t reply(const Simulation& g, std::string_view callee, std::initializer_list<EffectArg> args);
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
void trace_audio(Simulation&, std::string_view callee, std::initializer_list<EffectArg> args = {});
void trace_effect_wait(Simulation& g);

// recon: TryAntTheme (src/simulation/food_water_counts.c)
// Take the second sample only on admission, as in the original.
template<class Sample>
bool rotate_theme(i32& stamp, i16& song, Sample tick) {
    if (tick() < stamp + 0x1c20) return false;
    stamp = tick();
    if (++song > 2) song = 0;
    return true;
}

// recon: PauseGame (src/ui/game_menu.c)
// recon: SetPause (src/ui/game_menu.c)
// Ends incompatible tools, writes pause and indefinite ribbon. No draws.
void pause_game(Simulation&, i16 value);
i32 calc_score(const Simulation&, Array<i16, 8>& scores);

// recon: ABS (src/ui/view_dialog_helpers.c)
// Signed 16-bit magnitude for player movement. No state or draws.
i16 absolute(i16);

// recon: HistUpdate (src/ui/history_window.c)
// Record the ten series in the history ring and advance its cursor. No draws.
void history_update(Simulation&);

// recon: DoTroph (src/ui/yellow_commands.c)
// Face the donor, admit Edit redraw (including its S draws), then restore health
// and post the feeding message.
void do_troph(Simulation&, i16 x, i16 y, i16 dir, StepInput);

void set_alarm_drop_state(Simulation&, i16 state, i16 quiet);
void yellow_birth(Simulation&, i16 plane, i16 x, i16 y, i16 type, i16 mode, StepInput);
void yellow_death(Simulation&, i16 cause, StepInput);

void record_lesson_action(Simulation&);

}  // namespace simant
