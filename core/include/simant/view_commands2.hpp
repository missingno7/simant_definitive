#pragma once

#include "simant/session.hpp"
#include "simant/presentation.hpp"

namespace simant {

i16 scroll_view(Game& g, i16 dx, i16 dy, EditInput& input);
void goto_point(Game& g, i16 plane, i16 x, i16 y, EditInput& input);
i32 calc_score(const Game& g, Array<i16, 8>& scores);
// The caller owns the operation that resumes with schedule.dialog_result.
void open_prompt(Game& g, Prompt prompt);
bool modal_window(const Game& g);
void dismiss_or_center(Game& g, const Command& c);
void view_command(Game& g, const Command& c, ActionInput& action);
void update_yard_window(Game& g, YardViewInput& view);

}  // namespace simant
