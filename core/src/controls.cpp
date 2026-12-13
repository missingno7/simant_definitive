#include "simant/controls.hpp"
#include "simant/world_generation.hpp"

namespace simant {

// recon: ProcMenu (src/ui/game_menu.c)
void toggle_option(Simulation& g, i16 index) {
    auto& o = g.controls;
    if (index == option::music) effect(g, "StopSong");
    auto toggle = [](i16& word) { word = word ? i16{0} : i16{1}; };
    // effect: rule view-commands
    switch (index.raw()) {
    case 0: toggle(o.autotrack); break;
    case 1: toggle(o.music); break;
    case 2: toggle(o.effects); break;
    case 3: toggle(o.picture_dialogs); break;
    case 4: toggle(o.messages); break;
    case 5: toggle(o.silly); break;
    // stop: invalid
    default: throw Fault("ProcMenu: invalid option");
    }
}

// recon: ProcMenu (src/ui/game_menu.c)
void set_speed(Simulation& g, i16 speed) {
    // stop: invalid
    if (speed < 0 || speed > 3) throw Fault("ProcMenu: invalid speed");
    g.clocks.speed = speed;
}

// recon: ProcModeEvent (src/ui/colony_controls.c)
// recon: ProcCasteEvent (src/ui/colony_controls.c)
void set_automatic(Simulation& g, AllocationKind group, i16 value) {
    const bool caste = group == AllocationKind::caste;
    auto& a = caste ? g.controls.caste : g.controls.activity;
    // stop: invalid
    if (value != 0 && value != 1) throw Fault("colony controls: invalid automatic flag");
    if (!value || !a.automatic) a.automatic = value;
}

// recon: ProcModeEvent (src/ui/colony_controls.c)
// recon: ProcCasteEvent (src/ui/colony_controls.c)
void set_preset(Simulation& g, AllocationKind group, i16 value) {
    const bool caste = group == AllocationKind::caste;
    auto& a = caste ? g.controls.caste : g.controls.activity;
    // stop: invalid
    if (value < 0 || value > 2) throw Fault("colony controls: invalid preset");
    a.presets[a.preset] = a.levels;
    a.preset = value;
    a.levels = a.presets[value];
    a.automatic = 0;
}

// recon: ProcModeEvent (src/ui/colony_controls.c)
// recon: ProcCasteEvent (src/ui/colony_controls.c)
void set_weights(Simulation& g, AllocationKind group, Array<u16, 3> shares) {
    const bool caste = group == AllocationKind::caste;
    auto& a = caste ? g.controls.caste : g.controls.activity;
    a.automatic = 0;
    a.levels = shares;
    a.presets[a.preset] = a.levels;
    if (caste) convert_ideal_caste(g.controls);
}

}  // namespace simant
