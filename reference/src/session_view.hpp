#pragma once

#include "simant/presentation.hpp"

namespace simant {

struct Request;
void post_message(const Game&, u32 token, std::optional<Anchor>);
void post_human_message(const Game&);
Request notice_request(const Game&, i16 picture, i16 list, i16 prompt, u16 ticks);
void finish_load(Game& g);
void select_file(Game& g, bool loading);
void forced_picture(Game& g, i16 text);
ActionInput inputs(Game& g);
void window_changed(Game& g);
void window_draw(Game& g, Window window);
void window_draw(Game& g, Window window, ActionInput& action, i16 flags);
void redraw_windows(Game& g);
void close_popup(Game& g, const EditInput& edit);
void accept_proximity_menu(Game& g, const EditInput& edit, u16 polls);
void raise_window(Game& g, Window window);
void close_window(Game& g, Window window);

void prepare_new_game(Game& g, i16 type);
void set_view_plane(Game& g, i16 plane, EditInput& input);
void center_view(Game& g, i16 x, i16 y, EditInput& input);

}  // namespace simant
