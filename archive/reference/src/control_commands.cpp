#include "simant/control_commands.hpp"

#include <algorithm>
#include "simant/presentation.hpp"

namespace simant {

// recon: ProcModeEvent (src/ui/colony_controls.c)
// recon: ProcCasteEvent (src/ui/colony_controls.c)
// recon: win_translate_pending_event (src/window/events.c)
void control_event(Game& g, const Command& command, Window window) {
    using Kind = Command::Kind;
    // effect: rule input-and-controls
    if (g.schedule.windows.empty() || g.schedule.windows.front() != window) return;
    const bool caste = window == Window::caste;
    const auto group = caste ? AllocationKind::caste : AllocationKind::behavior;
    const auto value = command.value;
    switch (command.kind) {
    case Kind::behavior_automatic:
    case Kind::caste_automatic:
        set_automatic(g, group, value);
        break;
    case Kind::behavior_preset:
    case Kind::caste_preset:
        set_preset(g, group, value);
        break;
    case Kind::behavior_weights:
    case Kind::caste_weights:
        set_weights(g, group, command.weights);
        break;
    case Kind::behavior_display_toggle:
    case Kind::caste_display_toggle:
        (caste ? g.controls.caste : g.controls.activity).display_percent ^= 1;
        break;
    // stop: invalid
    default: throw Fault("colony controls: invalid command");
    }
}

namespace {
// recon: GetTriLatDist (src/ui/colony_controls.c)
Array<u16, 3> weights(i16 dx, i16 dy, i16 width, i16 height) {
    Array<u16, 3> result;
    auto& apex = result[0];
    auto& right = result[2];
    if (u16(dy) <= u16(height-2)) apex = i32(height-dy-2) * 65535 / (height-2);
    const u16 inset = u32(apex) * (width/2) / 65535;
    const i16 row = width - inset*2;
    if (row <= 2) return result;
    dx -= i16(inset);
    if (dx >= row-2) right = u16{65535} - apex;
    else if (dx > 2) right = (i32{65535}-apex) * dx / (row-2);
    result[1] = u16{65535}-right-apex;
    return result;
}

}  // namespace

// recon: IsPointInIsoTri, BoundPointToTri (src/ui/colony_controls.c)
// Reference extents of the behaviour and caste controls in the VGA profile.
std::optional<Command> allocation_at(AllocationKind kind, u16 across, u16 down) {
    const bool caste = kind == AllocationKind::caste;
    const i16 w = caste ? i16{109} : i16{111};
    const i16 h = 96, mid = w/2;
    const i16 dx = (u32(across)*(w-1)+32767)/65535;
    const i16 dy = (u32(down)*(h-1)+32767)/65535;
    if (dx < mid*(h-dy)/h || dx > mid+(w-mid)*dy/h) return {};
    Command cmd{caste ? Command::Kind::caste_weights : Command::Kind::behavior_weights};
    const i16 bounded = std::clamp(dx,mid*(h-1-dy)/(h-1),mid+(w-mid)*dy/(h-1));
    cmd.weights = weights(bounded,dy,w,h);
    return cmd;
}

// recon: DoHealthSetY, DoWarnSetB (src/ui/editor_menus.c)
i16 warning_percent(u16 fraction) {
    const i16 row = (u32(fraction)*63+32767)/65535;
    return std::max(row, i16{1})*100/63;
}

}  // namespace simant
