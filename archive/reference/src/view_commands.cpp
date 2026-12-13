#include "simant/view_commands.hpp"
#include "simant/yard.hpp"

namespace simant {

// recon: XferPatch (src/ui/view_commands.c)
void xfer_patch(Game& g, YardViewInput input) {
    transfer_patch(g, g.yard.selected[0], g.yard.selected[1], {input.action, &input});
}

}  // namespace simant
