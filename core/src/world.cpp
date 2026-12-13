#include "simant/world.hpp"
#include "simant/creatures.hpp"
#include "simant/life_tiles.hpp"
#include "simant/table.hpp"

namespace simant::scene {

// recon: IsItAHole, IsItFoodAt, IsItPebble (src/simulation/life_tiles.c)
// recon: AddWater (src/simulation/food_water_counts.c), IsItWall (src/ui/experiment_tools.c)
Ground ground_at(const Simulation& g, i16 plane, i16 x, i16 y) {
    const auto tile = get_map(g, plane, x, y);
    const bool surface = plane == 1;
    return {surface && g.surface.terrain_set == 1, is_hole_at(g, plane, x, y) != 0,
            is_this_food(g, plane, tile) != 0, is_this_pebble(plane, tile) != 0,
            !surface && is_dirt(tile), is_this_grass(plane, tile) != 0, !surface && tile >= 0x4e,
            surface && tile >= 0x60 && tile <= 0x67};
}

// recon: SetAntLion, DoSow, DoPillar, MakeAPill (src/simulation/yard_creatures.c)
// These actors occupy the terrain grid. House tiles reuse the same codes.
std::optional<Actor> creature_at(const Simulation& g, i16 plane, i16 x, i16 y) {
    if (plane != 1 || g.surface.terrain_set) return {};
    const auto& c = g.creatures;
    const auto tile = g.surface.terrain[x][y];
    if (tile >= 0x38 && tile <= 0x3e) {
        const auto i = find_in_lion_list(g, x, y);
        if (i >= 0) {
            Actor a{Species::antlion, -1, c.lions.frame[i]};
            a.state = c.lions.mode[i];
            return a;
        }
    }
    if (tile >= 0x70 && tile <= 0x73)
        for (i16 i = 2; i >= 0; --i)
            if (c.sow_x[i] == x && c.sow_y[i] == y) return Actor{Species::sowbug, c.sow_direction[i]};
    if (tile >= 0x68 && tile <= 0x6f) {
        Actor a{Species::caterpillar, c.pillar_direction * 2, c.pillar_segment};
        a.state = c.pillar_state;
        if (tile == 0x69 || tile == 0x6d) a.segment = Segment::body;
        else if (tile == 0x6a || tile == 0x6e) a.segment = Segment::tail;
        else a.segment = Segment::head;
        return a;
    }
    return {};
}

// recon: DoCalcTile (src/ui/edit_view.c), CountAnts (src/simulation/ant_lists.c)
// Packed types as documented in include/ant_ids.h and docs/ant-modes.md.
Actor ant(const Simulation& g, i16 life, std::optional<i16> mode) {
    constexpr auto castes = table<Caste>({
        Caste::brood, Caste::worker, Caste::worker, Caste::worker,
        Caste::male, Caste::worker, Caste::soldier, Caste::soldier,
        Caste::new_queen, Caste::soldier, Caste::replete, Caste::unknown,
        Caste::queen, Caste::queen, Caste::fight, Caste::unknown});
    Actor a{Species::ant};
    a.player = life >= 0xfe;
    const auto& p = g.player;
    const i16 type = a.player ? p.type : life;
    const i16 caste = (type & 0x78) >> 3;
    a.colony = (a.player ? p.color != 0 : (life & 0x80) != 0) ? Side::red : Side::black;
    a.caste = castes[caste];
    a.tail = life == 0xfe || caste == 13;
    if (a.caste == Caste::queen) a.segment = a.tail ? Segment::tail : Segment::head;
    if (!caste) a.phase = a.player ? p.egg : life & 7;
    else a.facing = a.player ? p.direction : life & 7;
    if (caste == 1) a.load = Load::egg;
    if (caste == 3 || caste == 7) a.load = Load::food;
    if (caste == 5 || caste == 9) a.load = a.player ? Load::pebble : Load::dirt;
    if (a.player) a.state = p.command;
    else if (mode) {
        a.state = *mode;
        if (*mode >= 0 && *mode <= 19) a.activity = static_cast<Activity>(mode->raw());
    }
    return a;
}

}  // namespace simant::scene
