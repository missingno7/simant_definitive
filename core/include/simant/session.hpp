#pragma once

#include "simant/game.hpp"
#include "simant/persistence.hpp"

namespace simant {

struct SessionSeeds {
    u16 simulation;
    u32 runtime;
    Array<u32, 3> startup_ticks;
};

// Fresh Game with decoded sine, message lists, knob and Edit object supplied
// by the caller. Sound mode zero, no physical input (logical-v2).
void start_quick(Game& g, const SessionSeeds& seeds);

struct Command {
    enum class Kind { speed, pause, plane, map_mode, open, close, walk, dig, silly, save, load };
    Kind kind;
    i16 value{}, y{}; // speed, plane, scent, or tile x and y
    Window window{Window::other};
    SaveBytes* buffer{}; // save output or load input, borrowed during apply_command
};

// Apply zero or more commands, then begin one pass. True is the after_step
// observation boundary. Finish even an idle pass before the next command.
// The profile stops at the last observation without finishing that pass.
void apply_command(Game& g, Command command);
bool begin_pass(Game& g);
void finish_pass(Game& g);

}  // namespace simant
