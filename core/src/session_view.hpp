#pragma once

#include "simant/presentation.hpp"

namespace simant {

void finish_load(Game& g);
void select_file(Game& g, bool loading);
void forced_picture(Game& g, i16 text);
ActionInput inputs(Game& g);
void window_changed(Game& g);
void window_draw(Game& g, Window window);
void window_draw(Game& g, Window window, ActionInput& action, i16 flags);
void redraw_windows(Game& g);
void prepare_sim_payoff(Game& g, YardViewInput& samples);
void raise_window(Game& g, Window window);
void close_window(Game& g, Window window);

void prepare_new_game(Game& g, i16 type);
void set_view_plane(Game& g, i16 plane, EditInput& input);
void center_view(Game& g, i16 x, i16 y, EditInput& input);

}  // namespace simant
