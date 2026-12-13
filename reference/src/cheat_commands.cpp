#include "simant/cheat_commands.hpp"

#include "session_view.hpp"
#include "simant/game_commands.hpp"

namespace simant {
namespace {

// recon: PictStrnDialog (src/ui/scenario_dialogs.c)
// recon: PictureDialog (src/ui/scenario_dialogs.c)
void picture(Game& g, i16 id, u16 elapsed, ActionInput& a) {
    if (!g.controls.picture_dialogs) return;
    effect(g, "PictStrnDialog", {0, id, 0});
    if (!a.edit.clock) return modal_draws(g, a);
    run_picture_window(g, elapsed, 0, id);
}

// recon: CheatKeys (src/ui/cheats.c)
// recon: MysteryButton (src/ui/view_commands.c)
// recon: UpdateEverything (src/ui/view_dialog_helpers.c)
void riddles(Game& g, const Command& c, ActionInput& a) {
    picture(g, 0x2726, c.elapsed, a);
    if (c.cheat == Cheat::riddle_messages) redraw_windows(g);
    effect(g, "myBeginSoundList", {c.cheat == Cheat::riddle_messages ? 0 : 1});
    picture(g, 0x2728, c.second_elapsed, a);
}

}  // namespace

// recon: CheatKeys (src/ui/cheats.c)
// recon: ProcMapEvent (src/ui/map_window.c)
void cheat_command(Game& g, const Command& c, ActionInput& a, const YardViewInput* payoff) {
    if (c.cheat >= Cheat::add_ants && a.front != Window::map) return;
    if (!special_command(g, c.cheat, c.value, a)) return;
    if (c.cheat == Cheat::money_message) picture(g, 0x2724, c.elapsed, a);
    else if (c.cheat == Cheat::payoff_animation) draw_sim_payoff(g, payoff, c.elapsed);
    else riddles(g, c, a);
}

}  // namespace simant
