#include "simant/presentation.hpp"
#include "simant/table.hpp"
#include "simant/tutorial.hpp"
#include "simant/yard_commands.hpp"
#include "simant/experiment_commands.hpp"

#include "session_view.hpp"

namespace simant {

// recon: initStuff (src/resources/game_strings.c)
Game::Game() {
    // recon: YellowEatPnt (src/simulation/tables.c)
    view.eating_offset = table<i16>({72, 62});
    view.eating_tail = table<u8>({3, 1, 3, 3, 2, 2, 4, 5, 6, 1, 4, 4, 6, 0});
    view.balloons.spider.index = -1;
}

// recon: initControls (src/ui/colony_controls.c)
void Game::init_control_geometry() {
    auto& g = *this;
    // sink: only gr_BitMapSize and win_GetObjRect. Startup supplies knob size and the local rectangle is unused.
    if (g.effects) {
        const EffectArg size[] = {EffectArg("knobSize"), 1400};
        const auto dimensions = g.effects->call("gr_BitMapSize", size).out;
        // stop: invalid
        if (dimensions.size() != 2) throw Fault("gr_BitMapSize: missing knob dimensions");
        g.view.knob_size[0] = i16::wrap(dimensions[0]);
        g.view.knob_size[1] = i16::wrap(dimensions[1]);
        const EffectArg rect[] = {4621, EffectArg("local")};
        if (g.effects->call("win_GetObjRect", rect).out.size() != 4)
            // stop: invalid
            throw Fault("win_GetObjRect: missing rectangle");
    }
}

// recon: RandWorld (src/simulation/world_generation.c)
void Game::reset_patch() {
    auto& g = *this;
    effect(g, "InvalEuMap", {0, 0, g.view.edit_columns, g.view.edit_rows});
    g.view.origin[0] = 0x40;
    g.view.surface[0] = 0x40;
    g.view.origin[1] = 0x20;
    g.view.surface[1] = 0x20;
    g.view.black[0] = 0x20;
    g.view.red[0] = 0x20;
    g.view.black[1] = 1;
    g.view.red[1] = 1;
}

// recon: RandYard (src/simulation/world_generation.c)
void Game::reset_yard() {
    view.last_theme_time = 0;
    view.last_theme = 0;
    if (type <= game_type::quick)
        view.plane = 2;
    else
        view.plane = 1;
    view.mode = view.plane;
    view.yard_mode = 0;
}

// recon: RandYard (src/simulation/world_generation.c)
void Game::locate_player() {
    if (player.plane <= 1) {
        view.surface[0] = player.x;
        view.surface[1] = player.y;
    } else if (player.plane == 2) {
        view.black[0] = player.x;
        view.black[1] = player.y;
    } else {
        view.red[0] = player.x;
        view.red[1] = player.y;
    }
}

// recon: DoAntSim (src/simulation/surface_ants.c)
void Game::begin_speech() {
    auto& balloons = view.balloons;
    balloons.fight.count = 0;
    balloons.rest.count = 0;
    balloons.queen.count = 0;
    balloons.egg.count = 0;
    balloons.fight.pending[1] = -1;
    balloons.fight.pending[0] = -1;
    balloons.rest.pending = balloons.fight.pending;
    balloons.queen.pending = balloons.fight.pending;
    balloons.egg.pending = balloons.fight.pending;
}

// recon: TryAntTheme (src/simulation/food_water_counts.c)
void try_ant_theme(Game& g, EditInput& input) {
    effect(g, "TryAntTheme");
    // sink: native
    if (g.effects) return;
    const i32 now = next_tick(input);
    // effect: rule music-service-and-irq
    if (now >= g.view.last_theme_time + 0x1c20) {
        g.view.last_theme_time = next_tick(input);
        if (++g.view.last_theme > 2) g.view.last_theme = 0;
        // effect: artifact music-service-and-irq
        effect(g, "myBeginSong", {g.view.last_theme + 10003, 0x7e});
    }
}

namespace {

EditInput& samples(StepTime time) {
    // stop: host
    if (!time.samples) throw Fault("missing reference tick inputs");
    return *time.samples;
}

ActionInput& samples(StepInput action) {
    // stop: host
    if (!action.samples) throw Fault("missing reference action inputs");
    return *action.samples;
}

}  // namespace

// recon: SimCat, SimBird, MakeBark, SimKidInside (src/simulation/yard.c)
bool Game::graphical_yard() const { return view.mode == 0 && view.yard_mode < 2; }

// recon: DoAntMoveY (src/simulation/yellow_ant.c)
bool Game::showing_plane(i16 plane) const { return view.plane == plane; }

i32 Game::animal_time(StepTime time) const { return sample_mac_tick(*this, samples(time)); }
u32 Game::audio_tick() const { return schedule.clock.tick; }
void Game::clear_scent_layer() { view.scent_layer = -1; }
void Game::high_mode_spill() { ++view.scroll_max_x; }

// recon: EggBalloons, FightBalloons, QueenBalloons, RestBalloons (src/ui/edit_view.c)
void Game::speech(Speech kind, i16 x, i16 y, i16 plane) {
    auto& b = view.balloons;
    switch (kind) {
    case Speech::fight: return request_balloon(*this, "FightBalloons", b.fight, x, y, plane);
    case Speech::egg: return request_balloon(*this, "EggBalloons", b.egg, x, y, plane);
    case Speech::rest: return request_balloon(*this, "RestBalloons", b.rest, x, y, plane);
    case Speech::queen: return request_balloon(*this, "QueenBalloons", b.queen, x, y, plane);
    }
}

// recon: EatMyFood (src/simulation/life_tiles.c)
// recon: DoAntMoveY (src/simulation/yellow_ant.c)
void Game::on_prompt(i16 index, i16 duration, StepTime time) {
    auto& g = *this;
    // sink: native
    if (g.effects) return effect(g, "EditMessage", {EffectArg("WindPromptStrs", index), duration, 0});
    timed_message(g, message_token(view.prompts, index), duration, 0, samples(time));
}

// recon: StartAttack (src/simulation/strategy.c)
void Game::on_attack(StepTime time) {
    timed_message(*this, message_token(view.advice, 5), 120, 0, samples(time),
                  Anchor{Anchor::Kind::black_colony, 0, yard.patch[0], yard.patch[1]});
}

void Game::human_message() { if (input) post_human_message(*this); }
// recon: RunTutor (src/simulation/tutorial.c)
i32 Game::lesson_time(StepTime time) const { return mac_tick(samples(time)); }

// recon: Feedback (src/simulation/tutorial.c)
void Game::on_advice(StepTime time, i16 n, i16 mode) {
    if (n < 0) return set_default_prompt(*this, 0);
    std::optional<Anchor> source;
    if (n >= 2) source = Anchor{Anchor::Kind::black_colony, 0, yard.patch[0], yard.patch[1]};
    timed_message(*this, message_token(view.advice, n), 120, mode, samples(time), source);
}
void Game::on_default_prompt() { set_default_prompt(*this); }
ActionInput& Game::action_samples(StepInput a) const { return samples(a); }
void Game::on_laser(StepInput a) { laser_fire(*this, samples(a)); }
void Game::on_theme(StepTime time) { try_ant_theme(*this, samples(time)); }
void Game::on_track(StepTime time) { goto_my_ant(*this, samples(time)); }
void Game::on_edit(StepTime time) { edit_update_draw(*this, samples(time)); }
void Game::on_eating(StepInput a) { eating_dialog(*this, samples(a)); }
void Game::on_picture(StepInput a, i16 picture, i16 text, i16 force) {
    picture_dialog(*this, samples(a), picture, text, force);
}
void Game::on_forced_picture(i16 text) { forced_picture(*this, text); }
// recon: YellowFight (src/simulation/yellow_ant.c)
void Game::on_fight(StepInput a, i16 body, i16 cause) {
    anim_yellow_fight(*this, player.plane, player.x, player.y, player.direction, body, cause, samples(a));
}
// recon: YellowDeath (src/ui/yellow_commands.c)
void Game::on_insanity(StepInput a) {
    anim_yellow_insane(*this, player.plane, player.x, player.y, player.direction, player.type, samples(a));
}
void Game::birth_flush() { effect(*this, "win_FlushEvents"); }
void Game::on_relocation(StepInput a) { special_transfer(*this, samples(a)); }
void Game::on_payoff(const YardViewInput* payoff) { draw_sim_payoff(*this, payoff); }
void Game::on_result(const EndGameInput* end) {
    if (end) end_game_dialog(*this, *end);
    else end_game_dialog(*this, std::nullopt);
}

// recon: EditToolsMenu (src/ui/editor_menus.c)
void Game::on_experiment() { effect(*this, "SetEditWinTitle", {0, 0}); }

// recon: ExpDig (src/ui/experiment_tools.c)
void Game::on_dig_refused(StepTime time, i16 x, i16 y, i16 fill) {
    timed_message(*this, message_token(view.prompts, fill ? i16{21} : i16{22}),
                  fill ? i32{180} : i32{120}, 1, samples(time), Anchor{Anchor::Kind::cell, 1, x, y});
}

// recon: DoTool (src/ui/experiment_tools.c)
void Game::on_inspect(StepInput a, i16 plane, i16 x, i16 y) {
    experiment::magnify(*this, x, y, plane, samples(a).edit);
}

// recon: processExp (src/ui/experiment_tools.c)
void Game::on_tool_sample() { ++schedule.phase; }

// recon: ReDrawMapEdit (src/ui/experiment_tools.c)
// recon: myButton (src/ui/view_dialog_helpers.c)
void Game::on_tool_applied(StepInput a, i16 phase) {
    auto& g = *this;
    experiment::redraw(g, phase, samples(a));
    trace_audio(g, "snd_service_pending");
}

// recon: XferPatch (src/ui/view_commands.c)
void Game::on_transfer(const YardViewInput* sample) {
    // stop: host
    if (!sample) throw Fault("XferPatch: missing transfer inputs");
    draw_transfer_map(*this, *sample);
}

// recon: DoExpMenu (src/ui/experiment_menu.c)
// ButtonHeld charges a poll both before and after the subtype write.
void Game::on_tool_choice() { schedule.clock.advance(); }

// recon: YellowCommand, YellowDeath, YellowBirth (src/ui/yellow_commands.c)
void Game::on_body_transition(bool founding) {
    if (founding) effect(*this, "SetSimCursor", {6});
    else effect(*this, "SetSimCursor");
}

// recon: XferPatch (src/ui/view_commands.c)
// recon: CheatKeys (src/ui/cheats.c)
void Game::on_queen_stock() { effect(*this, "InvalQueenStorageDisp"); }

// recon: initControls (src/ui/colony_controls.c)
void Game::on_controls_ready() {
    effect(*this, "win_ModeControlChanged");
    effect(*this, "win_CasteControlChanged");
}

}  // namespace simant
