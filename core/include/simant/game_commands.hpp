#pragma once

#include "simant/session.hpp"
#include "simant/presentation.hpp"

namespace simant {

void show_intro(Game& g);
void choose_game(Game& g, const Command& command);
void zoom_edit(Game& g);
void return_patch(Game& g, EditInput& edit);
void run_picture_window(Game& g, u16 elapsed, i16 bitmap, i16 strings);
void open_end_dialog(Game& g);
void continue_end_dialog(Game& g, u16 elapsed);

}  // namespace simant
