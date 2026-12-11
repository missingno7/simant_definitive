#pragma once

#include <span>

#include "simant/game.hpp"

namespace simant {

// Logical command inputs. No host keyboard, audio device or clock in core.
struct EditInput {
    bool open;
    std::span<const i32> ticks; // one sample per admitted TickCount, in order
};

struct ActionInput {
    u8 modifiers; // bits 0/1 shift, 3 alt
    EditInput edit;
    i32 edit_tick, map_tick; // separate TickCount samples for a timed post
};

// recon: PauseGame (src/ui/game_menu.c)
// recon: SetPause (src/ui/game_menu.c)
// Ends incompatible tools, writes pause and indefinite ribbon. No draws.
void pause_game(Game& g, i16 value);

// recon: SetDefaultWindPrompt (src/ui/scenario_dialogs.c)
// Forced indefinite pause/tool prompt or clear. No draws.
void set_default_prompt(Game& g);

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
void goto_my_ant(Game& g, EditInput input);

// recon: YellowDialog (src/ui/yellow_commands.c)
// Eating dialog waits may admit events and redraws. No direct RNG.
void eating_dialog(const Game& g);

// recon: EggBalloons (src/ui/edit_view.c)
// recon: FightBalloons (src/ui/edit_view.c)
// recon: QueenBalloons (src/ui/edit_view.c)
// recon: RestBalloons (src/ui/edit_view.c)
// Retain a visible speech target or replace its pending point and plane.
// No draws here. DrawCurBalloons makes the choices on an admitted redraw.
void report_balloon(const View& view, SpeechTarget& target, i16 x, i16 y, i16 plane);

}  // namespace simant
