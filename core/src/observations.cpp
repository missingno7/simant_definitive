#include "simant/observations.hpp"

#include "simant/experiment.hpp"
#include "simant/orders.hpp"
#include "simant/life_tiles.hpp"
#include "simant/table.hpp"

namespace simant {

// recon: CalcScore (src/ui/scenario_dialogs.c)
static i32 calc_score(const Simulation& g, Array<i16, 8>& scores) {
    constexpr auto weights = table<i8>({13, 17, 19, 23, 29, 31, 37, 41});
    const auto& h = g.history;
    scores.fill(0);
    i16 k = (h.start - h.count) & 63;
    i16 sum = 0;
    for (i16 i = 0; i < h.count; ++i) {
        sum += h.black_health[k];
        k = (k + 1) & 63;
    }
    if (h.count > 0) scores[0] = sum / h.count;
    k = (h.start - h.count) & 63;
    i16 sum2 = 0;
    sum = 0;
    for (i16 i = 0; i < h.count; ++i) {
        sum += h.black_food[k];
        sum2 += h.red_food[k];
        k = (k + 1) & 63;
    }
    i16 n = sum2 + sum;
    if (n > 0) scores[1] = i32(sum) * 100 / n;
    if (h.eggs_laid > 0) scores[2] = (h.eggs_laid - h.eggs_died) * 100 / h.eggs_laid;
    else scores[2] = 100;
    n = g.black.lost + g.red.lost;
    if (n > 0) scores[3] = g.black.lost * 100 / n;
    else scores[3] = 100;
    if (g.type == game_type::full || g.type == game_type::experimental) {
        n = g.red.colonies_started + g.black.colonies_started;
        if (n > 0) scores[4] = i32(g.black.colonies_started) * 100 / n;
        else scores[4] = 100;
        n = g.black.colonies_killed + g.black.colonies_started;
        if (n > 0) scores[5] = i32(g.black.colonies_started) * 100 / n;
        else scores[5] = 100;
        sum = 0;
        for (i16 j = 0; j < 16; ++j)
            for (k = j < 5 ? i16{3} : i16{2}; k < 12; ++k)
                if (g.yard.black[k][j]) ++sum;
        if (sum > 0) scores[6] = i32(sum) * 100 / 155;
        sum = 0;
        for (i16 j = 0; j < 16; ++j)
            for (k = 0; k < 2 || (j < 5 && k < 3); ++k)
                if (g.yard.black[k][j]) ++sum;
        if (sum > 0) scores[7] = i32(sum) * 100 / 37;
    }
    i32 score = g.player.health;
    for (k = 0; k < 8; ++k) score += i32(scores[k]) * weights[k] * 51;
    const i32 time = g.clocks.game_time;
    const bool full = g.type == game_type::full;
    if (!full) score = score * 29 / 10;
    const i16 scale = full ? i16{81} : i16{41};
    if (time < scale * 100) {
        i32 q = time / 100;
        if (q <= 0) q = 1;
        score = q * score / scale;
    }
    if (full) score *= 5;
    return time + score;
}

// recon: EndGameDialog, ScoreDialog (src/ui/scenario_dialogs.c)
Score score_dialog(const Simulation& g) {
    Score result;
    result.total = calc_score(g, result.components);
    i32 scaled = result.total;
    if (g.type == game_type::full) scaled /= 5;
    result.rating = g.black_won ? i16{0} : i16{5};
    for (i32 threshold = 214220; threshold <= 856880; threshold += 214220)
        if (scaled >= threshold) ++result.rating;
    return result;
}

// recon: Recruit, UnRecruit (src/simulation/strategy.c)
i16 live_followers(const Simulation& g) {
    i16 followers = 0;
    auto count_followers = [&](const auto& ants) {
        for (i16 i = 0; i < ants.end; ++i)
            if (ants.type[i] && !(ants.type[i] & 0x80) && ants.mode[i] == 6) ++followers;
    };
    count_followers(g.surface.ants);
    count_followers(g.black.nest.ants);
    count_followers(g.red.nest.ants);
    return followers;
}

// recon: CountAnts (src/simulation/ant_lists.c), MagnifyMenu (src/ui/editor_menus.c)
// EggStr identifies ages 1..2 as eggs, 3..5 as instars and 6..7 as pupae.
ColonyStatus colony_status(const Simulation& g, Side side) {
    const auto& c = side == Side::black ? g.black : g.red;
    const auto& a = c.castes;
    ColonyStatus result{side, c.adults, a[1], a[2], a[3], a[4], a[5], c.food, c.health,
                        c.stored_queens, c.fly_away, a[0]};
    // recon: Feedback (src/simulation/tutorial.c)
    if (side == Side::black) result.warning = g.warn_black_health;
    auto count = [&](i16 type) {
        if (!is_this_egg(type) || ((type & 0x80) != 0) != (side == Side::red)) return;
        const i16 age = type & 7;
        if (age <= 2) ++result.eggs;
        else if (age <= 5) ++result.larvae;
        else ++result.pupae;
    };
    auto brood = [&](const auto& list) {
        for (i16 i = list.end; i > 0;) count(list.type[--i]);
    };
    brood(g.surface.ants);
    brood(g.black.nest.ants);
    brood(g.red.nest.ants);
    if (!g.player.mode && g.player.type < 8) count(g.player.egg | g.player.color);
    return result;
}

// recon: MakeMap, MakeHousePatch (src/simulation/map_patches.c)
// The eviction count has its own bounds and excludes the active patch.
Overview overview(const Simulation& g) {
    Overview result;
    const auto& yard = g.yard;
    for (i16 x = 0; x < 12; ++x) {
        for (i16 y = 0; y < 16; ++y) {
            const i16 n = (x << 4) + y;
            const bool here = yard.patch[0] == x && yard.patch[1] == y;
            const auto black = yard.black[x][y], red = yard.red[x][y];
            auto feature = PatchFeature::yard;
            if (n == 0) feature = PatchFeature::sink;
            else if (n == 1 || n == 16 || n == 32) feature = PatchFeature::kitchen;
            else if (n == 2 || n == 3 || (n >= 17 && n <= 19) || (n >= 33 && n <= 35))
                feature = PatchFeature::tiles;
            else if (n == 9 || n == 36 || n == 37) feature = PatchFeature::floor;
            else if (n <= 37) feature = PatchFeature::carpet;
            result[x][y] = {x, y, black, red, here, g.yard.selected[0] == x && g.yard.selected[1] == y,
                n <= 37, g.type == game_type::full && !here && (black || red) && (x < 2 || (x == 3 && y < 5)),
                feature, n == 5 || n == 6 || n == 15, n == 6 || n == 7 || n == 8,
                yard.boy_here && yard.boy_patch_x == x && yard.boy_patch_y == y,
                !yard.for_sale && yard.dog_patch_x == x && yard.dog_patch_y == y};
        }
    }
    return result;
}

// recon: MagnifyMenu (src/ui/editor_menus.c), IsLiftable (src/simulation/life_tiles.c)
Cell cell_state(const Simulation& g, i16 plane, i16 x, i16 y) {
    if (plane < 0 || plane > 3 || !valid_location(plane, x, y))
        throw Fault("Cell outside the requested world plane");
    // Yard uses surface terrain and Life, but MagnifyMenu does no list lookup there.
    const i16 requested = plane;
    if (!plane) plane = 1;
    Cell c{requested, x, y, scene::ground_at(g, plane, x, y),
           is_diggable(g, plane, x, y) != 0, is_liftable(g, plane, x, y) != 0};
    c.creature = scene::creature_at(g, plane, x, y);
    // recon: EnterNest, ExitNest (src/simulation/yellow_ant.c)
    if (c.ground.entrance) {
        const bool red = plane == 1 ? x > 0x40 : plane == 3;
        const i16 column = plane == 1 ? y : x;
        const i16 return_x = (red ? g.red : g.black).nest.holes[column];
        c.passage = Passage{red ? Side::red : Side::black, column, {}};
        if (return_x) c.passage->surface_exit_x = return_x;
    }
    if (plane == 1) {
        c.tutorial_food_target = lesson_food_target(g, x, y);
        const i16 sx = x >> 1, sy = y >> 1;
        c.alarm = g.surface.alarm[sx][sy];
        c.black_home = g.black.home_scent[sx][sy];
        c.black_trail = g.black.trail_scent[sx][sy];
        c.red_home = g.red.home_scent[sx][sy];
        c.red_trail = g.red.trail_scent[sx][sy];
    }
    const auto [life, mode] = experiment::inspect(g, x, y, requested);
    if (life >= 0) c.occupant = scene::ant(g, life, mode);
    return c;
}

// recon: TallyModePop (src/simulation/surface_ants.c), CountAnts (src/simulation/ant_lists.c)
// recon: ProcModeEvent, ProcCasteEvent (src/ui/colony_controls.c)
AllocationDetails allocation_details(const Simulation& g, AllocationKind group) {
    const bool jobs = group == AllocationKind::behavior;
    const auto& a = jobs ? g.controls.activity : g.controls.caste;
    AllocationDetails result;
    for (i16 i = 0; i < 3; ++i) {
        result.counts[i] = jobs ? g.black.activity_counts[i] : g.black.castes[i];
        // Selecting a preset first writes the live levels into the active slot.
        result.presets[i] = i == a.preset ? a.levels : a.presets[i];
    }
    if (!jobs) result.counts[0] = g.black.castes[3] + g.black.castes[4];
    return result;
}

// recon: processEdit (src/ui/yellow_commands.c)
// recon: TryMyDropOrLift, PickupMyObject, PickupMyEgg, PickupMyRock, PickupMyFood (src/simulation/life_tiles.c)
std::optional<CellVerb> interaction_at(const Simulation& g, i16 plane, i16 x, i16 y) {
    using V = CellVerb;
    const auto& p = g.player;
    const auto goal = tile_action(g, plane, x, y);
    if (goal.command == 3) return V::attack;
    if (goal.command == 4) return V::request_food;
    if (goal.command == 2) return V::dig;
    if (p.type & 8) return V::drop;
    // SetGoalsY maps Yard to surface before the pickup helpers run.
    constexpr i16 surface = 1;
    const i16 destination = plane ? plane : surface;
    const bool carrier = p.type == 0x10 || p.type == 0x30;
    i16 index;
    if ((p.type == 0x10 || p.health < 10) && find_egg_at(g, index, destination, x, y) >= 0)
        return p.health < 10 ? V::eat : V::pick_up;
    else if (carrier && is_this_pebble(destination, get_map(g, destination, x, y)))
        return V::pick_up;
    else if (is_food_at(g, destination, x, y) && (p.wants_food || carrier))
        return p.wants_food ? V::eat : V::pick_up;
    else if ((g.controls.special_actions || (p.type == 0x40 && !p.nest_started)) &&
             destination == 1 && p.plane == 1 && p.x == x && p.y == y)
        return V::dig;
    return {};
}

}  // namespace simant
