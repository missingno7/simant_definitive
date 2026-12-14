#include "simant/table.hpp"
#include "simant/step.hpp"
#include "simant/surface_ants.hpp"
#include "simant/lessons.hpp"
#include "simant/creatures.hpp"
#include "simant/spider.hpp"
#include "simant/strategy.hpp"
#include "simant/black_nest.hpp"
#include "simant/red_nest.hpp"
#include "simant/yellow_ant.hpp"
#include "simant/life_tiles.hpp"
#include "simant/food_water_counts.hpp"

namespace simant {

// recon: DoAntSim (src/simulation/surface_ants.c)
void do_ant_sim(Simulation& g, StepInput action, const Pending* resume) {
    using Phase = Pending::Resume;
    if (g.pending) throw Fault("DoAntSim: resolve the outstanding decision first");
    if (!resume) {
        if (++g.clocks.cycle > 0x1000) g.clocks.cycle = 0;
        g.clocks.game_time++;
        if ((g.clocks.cycle & 0x3f) == 0) feed_ants(g);
        if ((g.clocks.cycle & 0x1f) == 0) do_smells(g, action);
    }

    // A transfer replaces the patch, including Cycle, but never restarts the
    // admitted step. Only the interrupted operation receives its saved locals.
    auto waiting = [&](Phase phase) {
        if (!g.pending) return false;
        g.pending->resume = phase;
        return true;
    };
    const auto start = resume ? resume->resume : Phase::yard;
    switch (start) {
    case Phase::yard:
        do_sim_yard(g, action, resume);
        if (g.pending) return; // footprint or payoff
        [[fallthrough]];
    case Phase::water:
        do_water(g);
        [[fallthrough]];
    case Phase::lion:
        if (start == Phase::lion) do_ant_lions(g, resume->slot);
        else do_ant_lions(g);
        if (waiting(Phase::lion)) return;
        [[fallthrough]];
    case Phase::spider:
        if (start == Phase::spider) finish_spider(g, *resume);
        else move_spider(g);
        if (waiting(Phase::spider)) return;
        if (g.clocks.cycle & 1) do_pillar(g);
        get_strategy(g);
        clear_mode_pop(g);
        [[fallthrough]];
    case Phase::surface:
        do_ant_sim_a(g, start == Phase::surface ? resume : nullptr);
        if (waiting(Phase::surface)) return;
        [[fallthrough]];
    case Phase::black:
        do_ant_sim_b(g, start == Phase::black ? resume : nullptr);
        if (waiting(Phase::black)) return;
        [[fallthrough]];
    case Phase::red:
        do_ant_sim_r(g, start == Phase::red ? resume : nullptr);
        if (waiting(Phase::red)) return;
        do_ant_sim_y(g);
        if (waiting(Phase::health)) return;
        [[fallthrough]];
    case Phase::health:
        tally_mode_pop(g);
        do_ant_move_y(g);
        if (waiting(Phase::movement)) return;
        [[fallthrough]];
    case Phase::movement:
        if (start == Phase::movement && resume->decision.cause == DeathCause::combat) {
            g.player.started_fight = 0;
            reset_yellow_vars(g, g.player.plane, g.player.x, g.player.y);
        }
        feedback(g, action);
        if (g.over) {
            const Side winner = g.black_won ? Side::black : Side::red;
            report_order_end(g, OrderOutcome::game_over);
            notify(g, Result{winner}, {}, patch_at(g));
            g.pending = Pending{{Decision::Kind::result, ++g.decisions, {}, patch_at(g), {}, winner}};
        }
        break;
    case Phase::complete:
        throw Fault("DoAntSim: completed step cannot resume");
    }
}

// recon: myBeginSound, myBeginSoundReverse, myBeginSong (src/sound/game_interface.c)
// Effects use the sample's native pitch and gain in both directions.
void play_sound(Simulation& g, AudioCue cue) {
    if (g.controls.effects) g.audio.push_back({AudioRequest::Kind::effect, cue, g.audio_tick().raw(),
                                              g.events.size(), g.identities.events.size()});
}

void play_song(Simulation& g, AudioCue cue) {
    if (g.controls.music) g.audio.push_back({AudioRequest::Kind::music, cue, g.audio_tick().raw(),
                                            g.events.size(), g.identities.events.size()});
}

void stop_music(Simulation& g) {
    g.audio.push_back({AudioRequest::Kind::stop_music, AudioCue::silence, g.audio_tick().raw(),
                       g.events.size(), g.identities.events.size()});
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
}

// recon: DoTroph (src/ui/yellow_commands.c)
void do_troph(Simulation& g, i16 x, i16 y, i16 dir) {
    i16 nx = g.tables.dx[dir] + x;
    i16 ny = g.tables.dy[dir] + y;
    move_player_life(g, g.player.plane, nx, ny, g.player.type, get_dir(nx, ny, x, y) - 1);
    eat_player_food(g, 1);
}

// recon: PauseGame (src/ui/game_menu.c)
// recon: SetPause (src/ui/game_menu.c)
void pause_game(Simulation& g, i16 value) {
    if (!value && (g.controls.tool == game_tool::life_transfer || g.controls.tool == game_tool::spider_target))
        end_selection(g);
    g.clocks.paused = value;
}

IndividualId subject(const Simulation& g, i16 row, i16 index) {
    const auto& entries = g.identities.rows[row];
    const auto slot = static_cast<std::size_t>(index.raw());
    if (slot >= entries.size()) return {};
    return entries[slot].body.id;
}

Location cell_at(i16 plane, i16 x, i16 y) {
    return {static_cast<Plane>(plane.raw()), x.raw(), y.raw()};
}

Location patch_at(const Simulation& g) {
    return cell_at(0, g.yard.patch[0], g.yard.patch[1]);
}

Location player_at(const Simulation& g) {
    return cell_at(g.player.plane, g.player.x, g.player.y);
}

// recon: ResetYellowVars (src/simulation/life_tiles.c), DoAntMoveY (src/simulation/yellow_ant.c)
void report_order_end(Simulation& g, OrderOutcome outcome) {
    const auto& p = g.player;
    if (!p.move || p.mode) return;
    const auto id = subject(g, identity::player);
    // Death retires the subject before a suspended step can resume.
    if (id != IndividualId{})
        notify(g, OrderEnded{outcome, cell_at(p.goal_plane, p.goal_x, p.goal_y)}, id, player_at(g));
}

void notify(Simulation& g, EventData data, IndividualId id, Location place) {
    g.events.push_back({u32(g.clocks.game_time).raw(), id, place, data});
}

// recon: TryAntTheme (src/simulation/food_water_counts.c)
void try_theme(Simulation& g) {
    if (i32(g.audio_tick()) < g.theme_time + 0x1c20) return;
    g.theme_time = i32(g.audio_tick());
    if (++g.theme > 2) g.theme = 0;
    constexpr auto themes = table<AudioCue>({AudioCue::ant_theme_one, AudioCue::ant_theme_two, AudioCue::ant_theme_three});
    play_song(g, themes[g.theme]);
}

}  // namespace simant
