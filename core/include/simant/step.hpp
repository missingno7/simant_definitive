#pragma once

#include "simant/simulation.hpp"

namespace simant {

struct StepInput {
    i32 mac{};
    LessonInput lesson;
};

void do_ant_sim(Simulation& g, StepInput action, const Pending* resume = nullptr);

IndividualId subject(const Simulation&, i16 row, i16 index = 0);
Location cell_at(i16 plane, i16 x, i16 y);
Location patch_at(const Simulation&);
Location player_at(const Simulation&);
void report_order_end(Simulation&, OrderOutcome);
void notify(Simulation&, EventData, IndividualId, Location);
void try_theme(Simulation&);

void play_sound(Simulation&, AudioCue cue);
void play_song(Simulation&, AudioCue cue);
void stop_music(Simulation&);

// recon: PauseGame (src/ui/game_menu.c)
// recon: SetPause (src/ui/game_menu.c)
// Resuming ends transfer and targeting before changing the pause state.
void pause_game(Simulation&, i16 value);

// recon: ABS (src/ui/view_dialog_helpers.c)
// Signed 16-bit magnitude for player movement. No state or draws.
i16 absolute(i16);

// recon: HistUpdate (src/ui/history_window.c)
// Record the ten series in the history ring and advance its cursor. No draws.
void history_update(Simulation&);

// recon: DoTroph (src/ui/yellow_commands.c)
// Face the donor, restore health and post the feeding message.
void do_troph(Simulation&, i16 x, i16 y, i16 dir);

void set_alarm_drop_state(Simulation&, i16 state, i16 quiet);
void yellow_birth(Simulation&, i16 plane, i16 x, i16 y, i16 type, i16 mode);
void yellow_death(Simulation&, i16 cause);

void record_lesson_action(Simulation&);

}  // namespace simant
