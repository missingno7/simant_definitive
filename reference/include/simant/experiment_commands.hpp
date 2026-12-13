#pragma once

#include "simant/presentation.hpp"
#include "simant/session.hpp"

namespace simant {

void experiment_command(Game& g, Command c, ActionInput& input);

namespace experiment {

i16 choose_tool(Game& g, i16 tool, std::optional<i16> subtype, const EditInput& edit = {});
void set_tool(Game& g, i16 tool);
void tools_menu(Game& g, i16 selection, std::optional<i16> subtype, const EditInput& edit = {});
struct Inspection {
    i16 life; // -1 for an empty tile
    std::optional<i16> activity; // ModeStr index, unavailable on the Yard plane
};
Inspection inspect(const Game&, i16 x, i16 y, i16 plane);
Inspection magnify(Game& g, i16 x, i16 y, i16 plane, const EditInput& edit = {});
void process(Game& g, i16 x, i16 y, std::span<const Point> held, bool reverse, ActionInput& input);
void do_tool(Game& g, i16 x, i16 y, bool reverse, ActionInput& input);
void redraw(Game& g, i16 phase, ActionInput& input);
void wall(Game& g, i16 x, i16 y, i16 tx, i16 ty, bool remove);
void dig(Game& g, i16 x, i16 y, i16 tx, i16 ty, bool reverse, EditInput& edit);
void add_ant(Game& g, i16 x, i16 y);
void add_food(Game& g, i16 x, i16 y, bool remove);
void scent(Game& g, i16 x, i16 y, bool decrease);
void kill(Game& g, i16 x, i16 y);
i16 change_food(Game& g, i16 x, i16 y, bool remove);
void connect_all(Game& g, i16 x, i16 y);
void connect_wall(Game& g, i16 x, i16 y);
void clear_life(Nest& nest, i16 x, i16 y);
void fill_dirt(Game& g, Nest& nest, i16 x, i16 y);
void smooth_many(Game& g, i16 x, i16 y);
void smooth_cell(Game& g, i16 x, i16 y);
i16 get_sm(Game& g, i16 x, i16 y);
void set_sm(Game& g, i16 x, i16 y, i16 value);

}  // namespace experiment
}  // namespace simant
