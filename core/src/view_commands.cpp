#include "simant/view_commands.hpp"
#include "simant/world_generation.hpp"

namespace simant {

// recon: XferPatch (src/ui/view_commands.c)
void xfer_patch(Game& g, YardViewInput input) {
    auto& yard = g.yard;
    const i16 y = g.view.yard[1];
    const i16 x = g.view.yard[0];
    if (x == yard.patch[0] && yard.patch[1] == y) return;
    // Each rejection plays myBeginSound and shows a forced PictStrnDialog.
    if (g.type != game_type::full) return;
    if (yard.black_colonies <= 1 && g.black.adults <= 1) return;
    if (yard.black[x][y] < 1 && (g.player.type != 0x40 || g.player.nest_started != 0)) return;

    // myBeginSong(SONG_PATCH_TRANSFER)
    yard.patch[0] = x;
    yard.patch[1] = y;
    draw_transfer_map(g, input);
    g.just_transferred = 1;
    g.black.stored_queens = 0;
    g.red.stored_queens = 0;
    g.black.swarm_count = 0;
    g.red.swarm_count = 0;
    // InvalQueenStorageDisp
    g.player.nest_started = 1;
    rand_world(g, yard.seeds[y][x], yard.black[x][y], yard.red[x][y], x, y);
    if (yard.red[x][y] == 0) g.red.health = 0;
    // PictStrnDialog uses (x << 4) + y > 0x24 to choose the transfer message.
}

}  // namespace simant
