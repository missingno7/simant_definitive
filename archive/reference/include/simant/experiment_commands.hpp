#pragma once

#include "simant/presentation.hpp"
#include "simant/session.hpp"
#include "simant/experiment.hpp"

namespace simant {

void experiment_command(Game& g, Command c, ActionInput& input);

namespace experiment {

i16 choose_tool(Game& g, i16 tool, std::optional<i16> subtype, const EditInput& edit = {});
void tools_menu(Game& g, i16 selection, std::optional<i16> subtype, const EditInput& edit = {});
Inspection magnify(Game& g, i16 x, i16 y, i16 plane, const EditInput& edit = {});
void process(Game& g, i16 x, i16 y, std::span<const Point> held, bool reverse, ActionInput& input);
void do_tool(Game& g, i16 x, i16 y, bool reverse, ActionInput& input);
void redraw(Game& g, i16 phase, ActionInput& input);
void dig(Game& g, i16 x, i16 y, i16 tx, i16 ty, bool reverse, EditInput& edit);
void add_ant(Game& g, i16 x, i16 y);
void add_food(Game& g, i16 x, i16 y, bool remove);
void scent(Game& g, i16 x, i16 y, bool decrease);
void kill(Game& g, i16 x, i16 y);
i16 change_food(Game& g, i16 x, i16 y, bool remove);

}  // namespace experiment
}  // namespace simant
