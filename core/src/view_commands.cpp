#include "simant/view_commands.hpp"
#include "simant/world_generation.hpp"

namespace simant {

// recon: XferPatch (src/ui/view_commands.c)
void xfer_patch(Game& g, YardViewInput input) {
    auto& yard = g.yard;
    const i16 y = g.view.yard[1];
    const i16 x = g.view.yard[0];
    if (x == yard.patch[0] && yard.patch[1] == y) return;
    auto reject = [&](i16 text) {
        effect(g, "myBeginSound", {1, 0, 0x7e});
        picture_dialog(g, input.action, 0, text, 1);
    };
    if (g.type != game_type::full) return reject(0x2710);
    if (yard.black_colonies <= 1 && g.black.adults <= 1) return reject(0x2712);
    if (yard.black[x][y] < 1 && (g.player.type != 0x40 || g.player.nest_started != 0))
        return reject(0x2714);

    effect(g, "myBeginSong", {0x2afa, 0x7e});
    yard.patch[0] = x;
    yard.patch[1] = y;
    draw_transfer_map(g, input);
    g.just_transferred = 1;
    g.black.stored_queens = 0;
    g.red.stored_queens = 0;
    g.black.swarm_count = 0;
    g.red.swarm_count = 0;
    effect(g, "InvalQueenStorageDisp");
    g.player.nest_started = 1;
    rand_world(g, yard.seeds[y][x], yard.black[x][y], yard.red[x][y], x, y);
    if (yard.red[x][y] == 0) g.red.health = 0;
    picture_dialog(g, input.action, 0, (x << 4) + y > 0x24 ? i16{0x2716} : i16{0x2717}, 0);
}

}  // namespace simant
