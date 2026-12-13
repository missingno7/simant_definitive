#include "simant/step.hpp"
#include "simant/table.hpp"
#include "simant/life_tiles.hpp"
#include "simant/food_water_counts.hpp"

#include <string>

namespace simant {

// Keep the canonical literal (the caller's string_view may be transient).
void trace_audio(Simulation& g, std::string_view callee, std::initializer_list<EffectArg> args) {
    if (!g.audio_trace) return;
    constexpr std::string_view names[] = {
        "myBeginSound", "myBeginSoundReverse", "myBeginSong", "StopSong",
        "mySongIsDone", "mySoundIsDone", "snd_service_pending", "snd_Install",
        "snd_start_effect_one_if_music",
        "myServiceSong", "myBeginSoundSection", "myBeginSoundList",
        "TryAntTheme", "MakeBark"
    };
    for (auto name : names) {
        if (callee != name) continue;
        auto& r = g.audio_trace->calls.emplace_back();
        r.api = name;
        r.music = g.controls.music != 0;
        r.effects = g.controls.effects != 0;
        r.tick = g.audio_tick();
        for (auto arg : args) {
            // stop: invalid
            if (arg.kind != EffectArg::Kind::number) throw Fault("non-numeric audio argument");
            r.args[r.count++] = i32::wrap(arg.value);
        }
        return;
    }
}

// recon: myBeginSound, myBeginSoundReverse, myBeginSong (src/sound/game_interface.c)
void effect(Simulation& g, std::string_view callee, std::initializer_list<EffectArg> args) {
    // DoAntLions pushes six unused arguments. The vector records the stub's
    // declared parameter list (void), while the session retains the call site.
    // sink: dispatch
    if (g.effects && callee == "myBeginSoundSection") {
        trace_audio(g, callee);
        g.effects->call(callee, {});
        return;
    }
    trace_audio(g, callee, args);
    using Kind = AudioRequest::Kind;
    const auto tick = g.audio_tick();
    if (callee == "myBeginSound" || callee == "myBeginSoundReverse" || callee == "myBeginSong") {
        // stop: invalid
        if (!args.size() || args.begin()->kind != EffectArg::Kind::number) throw Fault("missing audio ID");
        const auto id = i16::wrap(args.begin()->value);
        if (callee == "myBeginSong") {
            if (g.controls.music) g.audio.push_back({Kind::music, id, tick});
        } else if (g.controls.effects) g.audio.push_back({Kind::effect, id, tick});
    } else if (callee == "StopSong") g.audio.push_back({Kind::stop_music, 0, tick});
    else if (callee == "snd_start_effect_one_if_music" && g.controls.music)
        g.audio.push_back({Kind::effect, 1, tick});
    // sink: dispatch
    if (g.effects) g.effects->call(callee, args);
}

std::int64_t reply(const Simulation& g, std::string_view callee) {
    return reply(g, callee, {});
}

std::int64_t reply(const Simulation& g, std::string_view callee, std::initializer_list<EffectArg> args) {
    // sink: dispatch
    if (g.effects) {
        auto result = g.effects->call(callee, args).result;
        if (result) return *result;
    }
    // stop: invalid
    throw Fault("missing reply for " + std::string(callee));
}

// recon: ExchangeLives, EatMyFood (src/simulation/life_tiles.c)
void trace_effect_wait(Simulation& g) {
    // recon: mySoundIsDone (src/sound/game_interface.c)
    // The original always returns true. Only an isolated vector can
    // supply a retry. Neither path consults a backend.
    for (;;) {
        trace_audio(g, "mySoundIsDone");
        // sink: only myDelay(5) between sound polls. The sound-off schedule completes on the first poll.
        if (!g.effects || i16::wrap(reply(g, "mySoundIsDone"))) return;
        effect(g, "myDelay", {5});
    }
}

// recon: ABS (src/ui/view_dialog_helpers.c)
i16 absolute(i16 value) { return value < 0 ? -value : value; }

// recon: HistUpdate (src/ui/history_window.c)
void history_update(Simulation& g) {
    auto& h = g.history;
    h.black_population[h.start] = g.black.adults;
    h.red_population[h.start] = g.red.adults;
    h.black_food[h.start] = g.black.food;
    h.red_food[h.start] = g.red.food;
    h.black_health[h.start] = g.black.health;
    h.red_health[h.start] = g.red.health;
    h.surface_food[h.start] = g.surface.food;
    h.expired[h.start] = i16(g.black.expired);
    h.eaten[h.start] = i16(g.black.eaten);
    h.killed[h.start] = i16(g.black.killed);
    if (h.count < 0x3f) h.count++;
    h.start = (h.start + 1) & 0x3f;
    // sink: only History clipping and win_DrawHistoryWindow. The history samples still advance.
    if (g.effects && reply(g, "win_IsWinOpen", {0x1500})) {
        effect(g, "clip_SetWin", {0x1500});
        effect(g, "win_DrawHistoryWindow", {3});
        effect(g, "clip_Off");
    }
}

// recon: DoTroph (src/ui/yellow_commands.c)
void do_troph(Simulation& g, i16 x, i16 y, i16 dir, StepInput input) {
    i16 nx = g.tables.dx[dir] + x;
    i16 ny = g.tables.dy[dir] + y;
    move_player_life(g, g.player.plane, nx, ny, g.player.type, get_dir(nx, ny, x, y) - 1);
    g.on_edit(input.time);
    eat_player_food(g, 1, input);
}

// recon: PauseGame (src/ui/game_menu.c)
// recon: SetPause (src/ui/game_menu.c)
void pause_game(Simulation& g, i16 value) {
    // sink: native
    if (g.effects) return effect(g, "PauseGame", {value});
    if (!value) {
        if (g.controls.tool == game_tool::life_transfer)
            end_life_transfer_mode(g);
        else if (g.controls.tool == game_tool::spider_target)
            end_target_mode(g);
    }
    // effect: rule input-and-controls
    g.clocks.paused = value;
    g.on_default_prompt();
    // clip_SetWin, win_SetObjSelectedState, clip_Off, SetMenuEntries.
}

// recon: CalcScore (src/ui/scenario_dialogs.c)
i32 calc_score(const Simulation& g, Array<i16, 8>& scores) {
    constexpr auto weights = table<i8>({13, 17, 19, 23, 29, 31, 37, 41});
    const auto& h = g.history;
    scores.fill(0);
    i16 k = (h.start - h.count) & 63;
    i16 sum = 0;
    for (i16 i = 0; i < h.count; ++i) {
        sum += h.black_health[k];
        k = (k + 1) & 63;
    }
    if (h.count > 0) scores[0] = sum / h.count;
    k = (h.start - h.count) & 63;
    i16 sum2 = 0;
    sum = 0;
    for (i16 i = 0; i < h.count; ++i) {
        sum += h.black_food[k];
        sum2 += h.red_food[k];
        k = (k + 1) & 63;
    }
    i16 n = sum2 + sum;
    if (n > 0) scores[1] = i32(sum) * 100 / n;
    if (h.eggs_laid > 0) scores[2] = (h.eggs_laid - h.eggs_died) * 100 / h.eggs_laid;
    else scores[2] = 100;
    n = g.black.lost + g.red.lost;
    if (n > 0) scores[3] = g.black.lost * 100 / n;
    else scores[3] = 100;
    if (g.type == game_type::full || g.type == game_type::experimental) {
        n = g.red.colonies_started + g.black.colonies_started;
        if (n > 0) scores[4] = i32(g.black.colonies_started) * 100 / n;
        else scores[4] = 100;
        n = g.black.colonies_killed + g.black.colonies_started;
        if (n > 0) scores[5] = i32(g.black.colonies_started) * 100 / n;
        else scores[5] = 100;
        sum = 0;
        for (i16 j = 0; j < 16; ++j)
            for (k = j < 5 ? i16{3} : i16{2}; k < 12; ++k)
                if (g.yard.black[k][j]) ++sum;
        if (sum > 0) scores[6] = i32(sum) * 100 / 155;
        sum = 0;
        for (i16 j = 0; j < 16; ++j)
            for (k = 0; k < 2 || (j < 5 && k < 3); ++k)
                if (g.yard.black[k][j]) ++sum;
        if (sum > 0) scores[7] = i32(sum) * 100 / 37;
    }
    i32 score = g.player.health;
    for (k = 0; k < 8; ++k) score += i32(scores[k]) * weights[k] * 51;
    const i32 time = g.clocks.game_time;
    const bool full = g.type == game_type::full;
    if (!full) score = score * 29 / 10;
    const i16 scale = full ? i16{81} : i16{41};
    if (time < scale * 100) {
        i32 q = time / 100;
        if (q <= 0) q = 1;
        score = q * score / scale;
    }
    if (full) score *= 5;
    return time + score;
}

// Bare steps accept explicit time and have no presentation consumer.
// Mandatory relocation and unrepresented storage still require a host.
i32 Simulation::animal_time(StepTime time) const { return time.mac; }
void Simulation::on_edit(StepTime) {}
void Simulation::on_track(StepTime) {}
void Simulation::on_theme(StepTime) {}
void Simulation::on_prompt(i16, i16, StepTime) {}
void Simulation::on_attack(StepTime) {}
void Simulation::on_laser(StepInput) {}
void Simulation::on_forced_picture(i16) {}

// With no tracking consumer, finish the crossing at the destination.
bool Simulation::showing_plane(i16) const { return false; }

void Simulation::high_mode_spill() {
    // stop: host
    throw Fault("DoAntSimA: missing scroll neighbour");
}

void Simulation::on_alarm(i16) {}
void Simulation::alarm_changed() {}
void Simulation::birth_song(StepInput, bool) {}
void Simulation::birth_flush() {}
void Simulation::birth_delay(StepInput) {}
void Simulation::birth_frame(StepInput, i32) {}
void Simulation::death_exposure(StepInput) {}
void Simulation::on_insanity(StepInput) {}
void Simulation::on_predator(StepInput, i16) {}
void Simulation::on_yellow_notice(StepInput, i16, i16) {}
void Simulation::on_eating(StepInput) {}
void Simulation::on_picture(StepInput, i16, i16, i16) {}
void Simulation::on_fight(StepInput, i16, i16) {}
void Simulation::on_payoff(const YardViewInput*) {}
void Simulation::on_result(const EndGameInput*) {}

void Simulation::on_relocation(StepInput) {
    // stop: host
    throw Fault("SpecialXfer: missing replacement patch choice");
}

void Simulation::on_experiment() {}
void Simulation::on_dig_refused(StepTime, i16, i16, i16) {}
void Simulation::on_inspect(StepInput, i16, i16, i16) {}
void Simulation::on_tool_sample() {}
void Simulation::on_tool_applied(StepInput, i16) {}

void Simulation::on_transfer(const YardViewInput*) {}

void Simulation::on_tool_choice() {}

void Simulation::on_body_transition(bool) {}
void Simulation::on_queen_stock() {}
void Simulation::on_controls_ready() {}

void Simulation::on_patch_lost(YardViewInput*) {}

}  // namespace simant
