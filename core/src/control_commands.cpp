#include "simant/control_commands.hpp"
#include "simant/presentation.hpp"

namespace simant {

// recon: ProcMenu (src/ui/game_menu.c)
void toggle_option(Game& g, i16 index) {
    auto& o = g.controls;
    if (index == option::music) effect(g, "StopSong");
    auto toggle = [](i16& word) { word = word ? i16{0} : i16{1}; };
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
    effect(g, "SetMenuEntries");
}

// recon: ProcModeEvent (src/ui/colony_controls.c)
// recon: ProcCasteEvent (src/ui/colony_controls.c)
// recon: win_translate_pending_event (src/window/events.c)
void control_event(Game& g, const Command& command, Window window) {
    using Kind = Command::Kind;
    if (g.schedule.windows.empty() || g.schedule.windows.front() != window) return;
    const bool caste = window == Window::caste;
    auto& a = caste ? g.controls.caste : g.controls.activity;
    const auto value = command.value;
    switch (command.kind) {
    case Kind::behavior_automatic:
    case Kind::caste_automatic:
        // stop: invalid
        if (value != 0 && value != 1) throw Fault("colony controls: invalid automatic flag");
        if (!value || !a.automatic) a.automatic = value;
        break;
    case Kind::behavior_preset:
    case Kind::caste_preset:
        // stop: invalid
        if (value < 0 || value > 2) throw Fault("colony controls: invalid preset");
        a.presets[a.preset] = a.levels;
        a.preset = value;
        a.levels = a.presets[value];
        a.automatic = 0;
        break;
    case Kind::behavior_weights:
    case Kind::caste_weights:
        a.automatic = 0;
        a.levels = command.weights;
        a.presets[a.preset] = a.levels;
        if (caste) convert_ideal_caste(g.controls);
        break;
    case Kind::behavior_display_toggle:
    case Kind::caste_display_toggle:
        a.display_percent ^= 1;
        break;
    // stop: invalid
    default: throw Fault("colony controls: invalid command");
    }
}

}  // namespace simant
