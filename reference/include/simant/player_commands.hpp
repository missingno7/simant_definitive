#pragma once

#include "simant/presentation.hpp"
#include "simant/session.hpp"

namespace simant {

// The contextual goal before processEdit mutates the selected ant.
struct TileAction {
    i16 command, life{-1}, target{-1};
};
TileAction tile_action(const Game&, i16 plane, i16 x, i16 y);

// Returns false for the ordinary local ant selection already handled by Session.
bool other_edit_selection(Game& g, i16 x, i16 y, bool action, ActionInput& input);
void wait_for_click(ActionInput& input);
void process_spider(Game& g, i16 x, i16 y, i16 mode);
void center_ant(Game& g, EditInput& edit);
i16 stop_player(Game& g, EditInput& edit);
void set_health_warning(Game& g, bool colony, i16 percent, EditInput& edit);
void yellow_command(Game& g, const Command& c, ActionInput& input);
void player_command(Game& g, const Command& c, ActionInput& input);

}  // namespace simant
