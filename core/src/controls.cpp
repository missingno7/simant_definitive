#include "simant/controls.hpp"
#include "simant/world_generation.hpp"

namespace simant {

// recon: ProcMenu (src/ui/game_menu.c)
void set_music(Simulation& g, i16 enabled) {
    if (g.controls.music == enabled) return;
    stop_music(g);
    g.controls.music = enabled;
}

// recon: ProcModeEvent (src/ui/colony_controls.c)
// recon: ProcCasteEvent (src/ui/colony_controls.c)
void set_automatic(Simulation& g, AllocationKind group, i16 value) {
    const bool caste = group == AllocationKind::caste;
    auto& a = caste ? g.controls.caste : g.controls.activity;
    if (value != 0 && value != 1) throw Fault("colony controls: invalid automatic flag");
    if (!value || !a.automatic) a.automatic = value;
}

// recon: ProcModeEvent (src/ui/colony_controls.c)
// recon: ProcCasteEvent (src/ui/colony_controls.c)
void set_preset(Simulation& g, AllocationKind group, i16 value) {
    const bool caste = group == AllocationKind::caste;
    auto& a = caste ? g.controls.caste : g.controls.activity;
    if (value < 0 || value > 2) throw Fault("colony controls: invalid preset");
    a.presets[a.preset] = a.levels;
    a.preset = value;
    // D25. Apply the same conversion as the triangle release.
    set_weights(g, group, a.presets[value]);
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
