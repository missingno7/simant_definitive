#include "simant/ant_lists.hpp"
#include "simant/step.hpp"
#include "simant/life_tiles.hpp"

namespace simant {

// recon: BuildAntListA (src/simulation/ant_lists.c)
void build_surface_list(Simulation& g) {
    i16 x;
    i16 y;
    i16 ant;
    auto& ants = g.surface.ants;

    g.surface.displaced = {};
    identity::clear_surface(g);
    ants.end = 0;
    for (x = 0; x < 128; x++) {
        for (y = 0; y < 64; y++) {
            ant = g.surface.life[x][y];
            if (ant && is_yellow_ant(ant) != 1) {
                ants.x[ants.end] = x;
                ants.y[ants.end] = y;
                ants.mode[ants.end] = ant_ids::forage_mode;
                ants.type[ants.end] = ant;
                ants.status[ants.end] = 0;
                // Once capped, keep overwriting the first inactive slot.
                if (ants.end < ant_ids::rebuild_limit) {
                    ants.end++;
                    identity::bind_seed(g, ants.end - 1, Cause::generation);
                }
            }
        }
    }
}

// recon: ClearListB (src/simulation/ant_lists.c)
// recon: ClearListR (src/simulation/ant_lists.c)
void clear_nest_list(Simulation& game, Nest& nest) {
    const auto row = identity::plane(game, nest);
    identity::reset(game, row, row, Cause::generation);
    nest.ants.end = 0;
}

// recon: AddAntToBList (src/simulation/ant_lists.c)
// recon: AddAntToRList (src/simulation/ant_lists.c)
void append_nest_slot(Simulation& game, Nest& nest, i16 x, i16 y, i16 type, i16 mode, i16 status, u8* spill) {
    auto& ants = nest.ants;
    if (ants.end >= ant_ids::nest_limit) return;
    const i16 n = ants.end;
    ants.x[n] = x;
    ants.y[n] = y;
    ants.mode[n] = mode;
    ants.type[n] = type;
    ants.status[n] = status;
    if (spill) *spill = type;
    else nest.life[x][y] = type;
    ++ants.end;
    const auto row = identity::plane(game, nest);
    identity::overwrite(game, row, x, y);
    identity::append(game, row, n, mode == 8 ? Cause::birth : Cause::placement);
}

// recon: AddAntToBList (src/simulation/ant_lists.c)
// recon: AddAntToRList (src/simulation/ant_lists.c)
void add_nest_ant(Simulation& game, Nest& nest, i16 x, i16 y, i16 type, i16 mode, i16 status) {
    append_nest_slot(game, nest, x, y, type, mode, status, nullptr);
}

// recon: CountAnts (src/simulation/food_water_counts.c)
void count_ants(Simulation& g) {
    i16 i;
    i16 n;
    i16 v;

    g.red.castes[0] = 0;
    g.black.castes[0] = 0;
    for (i = 0; i < 32; i++)
        g.census[i] = 0;
    for (n = g.surface.ants.end; n > 0;) {
        v = g.surface.ants.type[--n];
        if (v) g.census[v >> 3]++;
    }
    for (n = g.black.nest.ants.end; n > 0;) {
        v = g.black.nest.ants.type[--n];
        if (v) g.census[v >> 3]++;
    }
    for (n = g.red.nest.ants.end; n > 0;) {
        v = g.red.nest.ants.type[--n];
        if (v) g.census[v >> 3]++;
    }
    if (g.player.mode == 0) {
        // stop: invalid
        if (g.player.type < 0 || g.player.type > 255) throw Fault("CountAnts: MeType outside census");
        if (g.player.color == 0)
            g.census[g.player.type >> 3]++;
        else
            g.census[(g.player.type | 0x80) >> 3]++;
    }
    g.black.castes[0] = g.census[0];
    g.black.castes[1] = g.census[1] + g.census[2] + g.census[3] + g.census[5];
    g.black.castes[2] = g.census[6] + g.census[7] + g.census[9];
    g.black.castes[3] = g.census[4];
    g.black.castes[4] = g.census[8];
    if (g.black.castes[5] && g.census[12] == 0 && g.just_transferred == 0) {
        effect(g, "myBeginSong", {11020, 0x7e});
        g.on_forced_picture(10010);
        if (g.type <= game_type::quick) {
            g.on_forced_picture(10011);
            g.over = 1;
            g.black_won = 0;
        }
    }
    g.black.castes[5] = g.census[12];
    g.red.castes[0] = g.census[16];
    g.red.castes[1] = g.census[18] + g.census[19] + g.census[21] + g.census[17];
    g.red.castes[2] = g.census[23] + g.census[22] + g.census[25];
    g.red.castes[3] = g.census[20];
    g.red.castes[4] = g.census[24];
    if (g.red.castes[5] && g.census[28] == 0 && g.just_transferred == 0) {
        effect(g, "myBeginSong", {11021, 0x7e});
        g.on_forced_picture(10012);
        if (g.type <= game_type::quick) {
            g.on_forced_picture(10013);
            g.over = 1;
            g.black_won = 1;
        }
        // The red population tail starts at column 2.
        if (g.type == game_type::full && g.yard.red_colonies == 1 && g.yard.patch[0] == 0xb &&
            g.yard.patch[1] == 8)
            g.yard.red[2 + g.sim.below(6)][0] = 0x14;
    }
    g.black.adults = g.black.castes[3] + g.black.castes[1] + g.black.castes[2] + g.black.castes[4] +
                     g.black.castes[5];
    g.red.castes[5] = g.census[28];
    g.red.adults =
        g.red.castes[5] + g.red.castes[4] + g.red.castes[1] + g.red.castes[3] + g.red.castes[2];
    g.just_transferred = 0;
}

// recon: CompactListA (src/simulation/ant_lists.c)
// recon: CompactListB (src/simulation/ant_lists.c)
// recon: CompactListR (src/simulation/ant_lists.c)
template <std::size_t N>
static void compact(AntList<N>& ants, Simulation& game, i16 row, Surface* surface = nullptr) {
    i16 shift = 0;
    for (i16 i = 0; i < ants.end; i++) {
        if (ants.type[i]) {
            if (shift) {
                i16 j = shift + i;
                identity::shift(game, row, i, j);
                if (surface) surface->displaced[j] = surface->displaced[i];
                ants.type[j] = ants.type[i];
                ants.x[j] = ants.x[i];
                ants.y[j] = ants.y[i];
                ants.mode[j] = ants.mode[i];
                ants.status[j] = ants.status[i];
            }
        } else
            shift--;
    }
    if (surface)
        for (i16 i = ants.end + shift; i < ants.end; ++i) surface->displaced[i] = {};
    ants.end += shift;
    identity::truncate(game, row, ants.end);
}

// recon: CompactListA (src/simulation/ant_lists.c)
void compact_surface_list(Simulation& g) { compact(g.surface.ants, g, identity::surface, &g.surface); }

// recon: CompactListB (src/simulation/ant_lists.c)
// recon: CompactListR (src/simulation/ant_lists.c)
void compact_nest_list(Simulation& game, Nest& nest) {
    compact(nest.ants, game, identity::plane(game, nest));
}

// recon: RemoveFromAList (src/simulation/ant_lists.c)
void remove_surface_ant(Simulation& g, i16 index) {
    auto& ants = g.surface.ants;
    // stop: invalid
    if (index < 0 || index >= ants.end) throw Fault("RemoveFromAList: inactive index");
    surface_destination(g, ants.x[index], ants.y[index]) = 0;
    identity::remove(g, identity::surface, index, Cause::predation);
    if (ants.end > 0) ants.end--;
    for (i16 i = index; i < ants.end; ++i) identity::shift(g, identity::surface, i + 1, i);
    identity::truncate(g, identity::surface, ants.end);
    i32 count = ants.end - index;
    i16 next = index + 1;
    // BlockMove reads the low unsigned word of the long argument.
    auto move = [&](auto& slots, std::string_view name) {
        // sink: native
        if (g.effects) {
            const EffectArg args[] = {{name, next}, {name, index}, count};
            const auto data = g.effects->call("BlockMove", args).out;
            // stop: invalid
            if (data.size() != u16(count).raw()) throw Fault("BlockMove: missing source bytes");
            for (u16 i = 0; i < u16(count); ++i) slots[index + i] = u8::wrap(data[i.raw()]);
            return;
        }
        for (u16 i = 0; i < u16(count); ++i) slots[index + i] = slots[next + i];
    };
    for (i16 i = index; i < ants.end; ++i) g.surface.displaced[i] = g.surface.displaced[i + 1];
    g.surface.displaced[ants.end] = {};
    move(ants.x, "AlistX");
    move(ants.y, "AlistY");
    move(ants.mode, "AlistM");
    move(ants.type, "AlistT");
    move(ants.status, "AlistS");
}

// recon: FindInAList (src/simulation/ant_lists.c)
i16 find_surface_ant(const Simulation& g, i16 x, i16 y) {
    const auto& ants = g.surface.ants;
    i16 i = ants.end;
    while (i > 0) {
        i--;
        if (ants.x[i] == x && ants.y[i] == y && ants.type[i] != 0) return i;
    }
    return -1;
}

// recon: FindInBList (src/simulation/ant_lists.c)
// recon: FindInRList (src/simulation/ant_lists.c)
i16 find_nest_ant(const Nest& nest, i16 x, i16 y, i16 type) {
    const auto& ants = nest.ants;
    i16 i = ants.end;
    while (i > 0) {
        i--;
        if (ants.x[i] == x && ants.y[i] == y && ants.type[i] == type) return i;
    }
    return -1;
}

// recon: DrownBList (src/simulation/ant_lists.c)
// recon: DrownRList (src/simulation/ant_lists.c)
void drown_nest_list(Simulation& game, Nest& nest, i16 y) {
    auto& ants = nest.ants;
    i16 i = ants.end;
    while (i > 0) {
        i--;
        if (ants.y[i] != y) continue;
        if (ants.type[i] == 0) continue;
        i16 caste = (ants.type[i] & 0x78) >> 3;
        if (caste <= 0 || caste >= 12) continue;
        ants.mode[i] = 17;
        identity::refresh(game, identity::plane(game, nest), i);
    }
}

// recon: ExitHole (src/simulation/ant_lists.c)
i16 exit_hole(Simulation& g, i16 x, i16 y, i16 type, i16 mode, i16 status) {
    return exit_from_nest(g, x, y, type, mode, status, -1);
}

// recon: ExitHole (src/simulation/ant_lists.c)
i16 exit_from_nest(Simulation& g, i16 x, i16 y, i16 type, i16 mode, i16 status, i16 origin) {
    auto& ants = g.surface.ants;
    i16 i, nx, ny;
    for (i = 0; i < 8; i++) {
        nx = x + g.tables.dx[i];
        ny = y + g.tables.dy[i];
        if (valid_surface(nx, ny) == 1 && g.surface.terrain[nx][ny] < 0x50) break;
    }
    if (i == 8) return 0;
    // Write even slot 1000 before compaction. No Life stamp here.
    g.surface.displaced[ants.end] = {};
    ants.x[ants.end] = nx;
    ants.y[ants.end] = ny;
    ants.type[ants.end] = type;
    ants.mode[ants.end] = mode;
    if (mode == 6)
        ants.status[ants.end] = status;
    else {
        ants.status[ants.end] = 0;
        if (mode != 3 && mode != 7) {
            if (type & 0x80) {
                if (x > 0x40) ants.status[ants.end] = 0x78;
            } else {
                if (x < 0x40) ants.status[ants.end] = 0x78;
            }
        }
    }
    if (ants.end >= ant_ids::surface_limit) {
        if (origin >= 0) identity::remove(g, origin, g.ant_index, Cause::capacity);
        compact_surface_list(g);
        if (ants.end >= ant_ids::surface_limit) return 1;
        identity::prepare(g, {}, Cause::stale_record);
    } else if (origin >= 0) {
        identity::prepare(g, identity::take(g, origin, g.ant_index), Cause::arrival);
    }
    ants.end++;
    identity::append(g, identity::surface, ants.end - 1);
    return 1;
}

// recon: AddAntToAList (src/simulation/ant_lists.c)
void add_surface_ant(Simulation& g, i16 x, i16 y, i16 type, i16 mode, i16 status) {
    auto& ants = g.surface.ants;
    if (ants.end >= ant_ids::surface_limit) return;
    i16 n = ants.end;
    g.surface.displaced[n] = {};
    ants.x[n] = x;
    ants.y[n] = y;
    ants.mode[n] = mode;
    ants.type[n] = type;
    ants.status[n] = status;
    surface_life_byte(g, x, y) = type;
    ants.end++;
    identity::bind_seed(g, n);
}

// recon: GetFromAlist (src/simulation/ant_lists.c)
i16 get_from_surface_list(Simulation& g, i16 colony) {
    const auto& ants = g.surface.ants;
    i16 i = ants.end;
    while (i > 0) {
        i--;
        i16 t = ants.type[i];
        if (t == 0) continue;
        if ((t >> 7) == colony) break;
    }
    if (i) {
        remove_surface_ant(g, i);
        return 1;
    }
    return 0;
}

}  // namespace simant
