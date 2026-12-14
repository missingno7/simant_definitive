#include "simant/engine.hpp"
#include "location.hpp"

#include "simant/creatures.hpp"
#include "simant/life_tiles.hpp"
#include "simant/observations.hpp"
#include "simant/yard.hpp"

namespace simant {
namespace {

// recon: MakeMap (src/simulation/map_patches.c), AddWater (src/simulation/food_water_counts.c)
// recon: DigTileB (src/simulation/digging.c), DoAntMoveY (src/simulation/yellow_ant.c)
Terrain terrain(const Cell& c, i16 tile) {
    const auto& ground = c.ground;
    if (ground.entrance) return Terrain::entrance;
    if (c.plane != 1) {
        if (ground.water) return tile == 0x4e ? Terrain::flooded_tunnel : Terrain::flooded_soil;
        if (ground.grass) return Terrain::grass;
        if (ground.dirt) return Terrain::soil;
        if (tile == 0x14) return Terrain::nest_connection;
        return Terrain::tunnel;
    }
    if (ground.house) {
        if (tile == 0x76 || tile == 0x78) return Terrain::live_outlet;
        return tile > 0x5f ? Terrain::house_obstacle : Terrain::house_floor;
    }
    if (ground.wall) return Terrain::wall;
    if (tile >= 0x54 && tile <= 0x5f) return Terrain::rock;
    if (tile >= 0x38 && tile <= 0x3e) return Terrain::pit;
    if (tile >= 0x74 && tile <= 0x77) return Terrain::rain;
    return Terrain::ground;
}

// recon: MagnifyMenu (src/ui/editor_menus.c), FindAntIndex (src/simulation/life_tiles.c)
IndividualId occupant_id(const Simulation& g, const Cell& c, i16 life) {
    if (is_yellow_ant(life)) return subject(g, identity::player);
    const auto slot = find_ant_index(g, c.plane, c.x, c.y, life);
    if (slot >= 0) {
        const auto& row = g.identities.rows[c.plane];
        const auto index = static_cast<std::size_t>(slot.raw());
        if (index >= row.size()) return {};
        const auto& tag = row[index];
        return c.occupant->tail ? tag.parent : tag.body.id;
    }
    for (const auto& tile : g.identities.tiles)
        if (tile.stamp == life && tile.tag.body.cell == cell_at(c.plane, c.x, c.y))
            return tile.tag.body.id;
    return {};
}

// recon: SetAntLion, DoSow, DoPillar (src/simulation/yard_creatures.c)
CreaturePart creature_part(const Simulation& g, const Cell& c) {
    const auto& actor = *c.creature;
    IndividualId id{};
    if (actor.species == Species::antlion)
        id = subject(g, identity::pit, find_in_lion_list(g, c.x, c.y));
    else if (actor.species == Species::caterpillar) id = subject(g, identity::pillar);
    else for (i16 i = 2; i >= 0; --i) {
        if (g.creatures.sow_x[i] == c.x && g.creatures.sow_y[i] == c.y) {
            id = subject(g, identity::sow, i);
            break;
        }
    }
    return {actor.species, id, static_cast<Segment>(actor.segment), actor.phase.raw()};
}

// recon: CountAnts (src/simulation/ant_lists.c), TallyModePop (src/simulation/surface_ants.c)
ColonyInfo colony(const Simulation& g, Side side) {
    const auto& c = side == Side::black ? g.black : g.red;
    const auto a = colony_status(g, side);
    const auto& jobs = c.activity_counts;
    ColonyInfo result{a.adults.raw(), a.workers.raw(), a.soldiers.raw(), a.males.raw(),
        a.young_queens.raw(), a.queens.raw(), a.census_brood.raw(), a.eggs.raw(),
        a.larvae.raw(), a.pupae.raw(),
        {jobs[0].raw(), jobs[1].raw(), jobs[2].raw(), jobs[3].raw(), jobs[4].raw(), jobs[5].raw()},
        a.food.raw(), a.health.raw(), a.stored_queens.raw(), c.swarm_count.raw(),
        a.flight_remaining.raw(), c.nest.dug.raw(),
        (side == Side::black ? g.yard.black_colonies : g.yard.red_colonies).raw(),
        c.colonies_started.raw(), c.colonies_killed.raw(), c.lost.raw(),
        c.eaten.raw(), c.expired.raw(), c.killed.raw(), {}};
    if (a.warning) result.warning = a.warning->raw();
    return result;
}

// recon: DrawControlLevels, ProcModeEvent, ProcCasteEvent (src/ui/colony_controls.c)
Ratios ratios(const Simulation& g, AllocationKind group) {
    const auto& a = group == AllocationKind::behavior ? g.controls.activity : g.controls.caste;
    const auto details = allocation_details(g, group);
    Ratios result{};
    result.automatic = a.automatic != 0;
    result.preset = a.preset.raw();
    for (std::size_t i = 0; i < 3; ++i) {
        result.shares[i] = a.levels[i].raw();
        result.counts[i] = details.counts[i].raw();
        for (std::size_t j = 0; j < 3; ++j)
            result.presets[i][j] = details.presets[i][j].raw();
    }
    return result;
}

// recon: DoAntMoveY (src/simulation/yellow_ant.c), MoveSpider (src/simulation/spider.c)
IndividualId target(const Simulation& g, i16 plane, i16 index, i16 saved) {
    i16 x, y, type, mode, status;
    if (!get_ant_index(g, plane, index, x, y, type, mode, status) || !type ||
        ((type ^ saved) & 0xf0)) return {};
    return subject(g, plane, index);
}

// recon: DoAntSimY (src/simulation/yellow_ant.c), processSpider (src/ui/yellow_commands.c)
PlayerInfo player_info(const Simulation& g) {
    const auto& p = g.player;
    const auto& s = g.creatures.spider;
    // recon: Feedback (src/simulation/tutorial.c), TallyModePop (src/simulation/surface_ants.c)
    PlayerInfo out{{}, p.health.raw(), p.warn_health.raw(), 10,
        p.health_countdown.raw(), p.wants_food != 0, p.drop_alarm != 0, p.nest_started != 0,
        live_followers(g).raw(), g.black.activity_counts[5].raw(),
        p.scent.raw(), {}, {}, false, Selection::none};
    if (g.controls.tool == game_tool::life_transfer) out.selection = Selection::body;
    if (g.controls.tool == game_tool::spider_target) out.selection = Selection::prey;
    if (p.mode == 0) {
        out.body = subject(g, identity::player);
        if (p.move) {
            out.destination = cell_at(p.goal_plane, p.goal_x, p.goal_y);
            if (p.command >= 3) out.target = target(g, p.target_plane, p.target_index, p.target_life);
        }
    } else if (p.mode == 1) {
        out.body = subject(g, identity::spider);
        out.fast_spider = p.command != 0;
        if (s.mode == 2) out.target = target(g, 1, s.target, s.target_life);
        else if (s.user_x != p.x || s.user_y != p.y) out.destination = cell_at(1, s.user_x, s.user_y);
    }
    return out;
}

// recon: MoveSpider (src/simulation/spider.c)
std::optional<SpiderState> spider_state(const Simulation& g) {
    const auto& s = g.creatures.spider;
    if (!s.enabled) return {};
    auto order = SpiderOrder::none;
    if (s.command == 6) order = SpiderOrder::target;
    if (s.command == 7) order = SpiderOrder::hunt;
    if (s.command == 8) order = SpiderOrder::laser;
    IndividualId prey{};
    if (s.mode == 2 || s.mode == 3)
        prey = s.target == -1 ? subject(g, identity::player) : target(g, 1, s.target, s.target_life);
    return SpiderState{subject(g, identity::spider), s.x.raw(), s.y.raw(), order, prey,
        s.mode == 3 ? s.eat_count.raw() : 0, s.mode == 5 ? s.death_count.raw() : 0, s.reverse != 0,
        s.mode == 5 ? s.cycle.raw() : (s.cycle & 7).raw()};
}

// recon: SimKidInside, SimKidOutside, SimDog, SimCat, SimBird (src/simulation/yard.c)
YardMotion yard_motion(const Simulation& g) {
    const auto& y = g.yard;
    using F = YardPose::Family;
    auto stride = [](i16 x, i16 row, i16 step, F family) {
        return YardPose{x.raw(), row.raw(), family, (step % 3).raw(),
                        static_cast<Heading>(((step / 3) * 2).raw())};
    };
    auto human = [&]() -> YardPose {
        const auto f = y.boy_frame;
        const int x = y.boy_x.raw(), row = y.boy_y.raw();
        if (f == -1) return {x, row, F::absent, 0};
        if (f >= 0 && f < 12) return stride(y.boy_x, y.boy_y, f, F::walking);
        if (f >= 20 && f < 24) return {x, row, F::standing, 0, static_cast<Heading>(((f - 20) * 2).raw())};
        if (f >= 100 && f < 112) return stride(y.boy_x, y.boy_y, f - 100, F::mowing);
        if (f >= 200 && f < 202) return {x, row, F::indoors, (f - 200).raw()};
        if (f >= 900 && f < 904) return {x, row, F::door, (f - 900).raw()};
        throw Fault("Unknown human pose");
    };
    auto dog = [&]() -> YardPose {
        const auto f = y.dog_frame;
        const int x = y.dog_x.raw(), row = y.dog_y.raw();
        if (f >= 0 && f < 12) return stride(y.dog_x, y.dog_y, f, F::running);
        if (f >= 100 && f < 102) return {x, row, F::wagging, (f - 100).raw()};
        if (f >= 102 && f < 104) return {x, row, F::stretching, (f - 102).raw()};
        throw Fault("Unknown dog pose");
    };
    auto cat = [&]() -> YardPose {
        const auto f = y.cat_frame;
        const int x = y.cat_x.raw(), row = y.cat_y.raw();
        if (f >= 0 && f < 6) return {x, row, F::walking, (f % 3).raw(), f < 3 ? Heading::east : Heading::west};
        if (f >= 10 && f < 13) return {x, row, F::sitting, (f - 10).raw()};
        if (f >= 20 && f < 30) return {x, row, F::jumping, (f - 20).raw()};
        throw Fault("Unknown cat pose");
    };
    YardMotion motion{human(), dog(), {}, {}, static_cast<HumanTask>(y.boy_here.raw()),
                      y.node_number.raw(), y.node_count.raw(), y.dog_direction.raw()};
    if (y.cat_on) motion.cat = cat();
    if (y.bird_on) motion.bird = YardPose{y.bird_x.raw(), y.bird_y.raw(), F::flying, y.bird_frame.raw()};
    return motion;
}

// recon: SimRain, SimBird, SimKidInside, SimKidOutside, FootFall (src/simulation/yard.c)
Environment environment(const Simulation& g) {
    const auto& y = g.yard;
    Environment result{y.rain != 0, y.rain_count.raw(), g.water_table.raw(), g.surface.food.raw(),
                       y.mowing != 0, {}, {}, {}, {}, g.creatures.lions.eaten.raw(), yard_motion(g)};
    if (y.foot_here) {
        const bool horizontal = (y.boy_direction & 1) != 0;
        result.foot = Footprint{y.foot_x.raw(), y.foot_y.raw(), horizontal ? 16 : 6, horizontal ? 6 : 16};
        if (y.mowing) result.mower = cell_at(1, y.mow_x, y.mow_y);
    }
    if (y.boy_message) result.speech = human_speech(y.boy_message_offset);
    if (y.bird_on == 1) result.bird_destination = cell_at(0, y.bird_goal_x, y.bird_goal_y);
    return result;
}

// recon: GiveLesson, LessonDone (src/simulation/tutorial.c)
std::optional<Tutorial> lesson_state(const Simulation& g) {
    if (g.type != game_type::tutorial || g.lesson < 1 || g.lesson > 56) return {};
    const auto card = lesson_content(g, g.lesson);
    Tutorial result{g.lesson.raw(), lesson_goal(g.lesson), card.text.raw(),
        card.picture, g.lesson_given != 0, g.lesson_wait.raw(), {}, {}};
    if (result.given) {
        if (result.objective == LessonGoal::dig_and_stop) result.dig_past = g.lesson_threshold.raw();
        if (result.objective == LessonGoal::move_and_wait || result.objective == LessonGoal::scroll_or_wait)
            result.deadline_ticks = g.lesson_threshold.raw();
    }
    return result;
}

// recon: MagnifyMenu (src/ui/editor_menus.c), DeadAntHere (src/simulation/surface_ants.c)
void read_cell(const Engine& engine, const Simulation& g, Location at, CellInfo& out) {
    const auto plane = i16::wrap(static_cast<int>(at.plane));
    const auto x = i16::wrap(at.x), y = i16::wrap(at.y);
    const auto c = cell_state(g, plane, x, y);
    const auto tile = get_map(g, plane, x, y);
    out.at = at;
    out.terrain = terrain(c, tile);
    out.terrain_variant = u8(tile).raw();
    if (c.ground.food) out.food = (tile & 3).raw() + 1;
    out.pebble = c.ground.pebble;
    out.obstacle = !is_not_obstacle(g, plane, x, y);
    out.diggable = c.diggable;
    out.liftable = c.liftable;
    out.flooded = c.ground.water;
    out.tutorial_food_target = c.tutorial_food_target;
    if (plane == 1) {
        out.barrier = !is_not_barrier(g, tile);
        out.scent = Scents{c.black_home.raw(), c.black_trail.raw(), c.red_home.raw(),
                           c.red_trail.raw(), c.alarm.raw()};
        if (!c.ground.house && tile >= 16 && tile < 24)
            out.remains = tile >= 20 ? Side::red : Side::black;
        if (c.ground.house && tile >= 8 && tile < 24)
            out.remains = (tile & 2) ? Side::red : Side::black;
    } else {
        const auto& nest = plane == 2 ? g.black.nest : g.red.nest;
        out.exit_strength = nest.exits[x][y].raw();
    }
    if (c.passage) {
        out.entrance = Entrance{c.passage->nest, c.passage->column.raw(), {}};
        if (c.passage->surface_exit_x) out.entrance->surface_x = c.passage->surface_exit_x->raw();
    }
    if (c.occupant) {
        const auto& a = *c.occupant;
        const auto life = get_life(g, plane, x, y);
        const auto id = occupant_id(g, c, life);
        out.occupant = Occupant{id, a.colony.value(), a.caste, a.load, static_cast<Segment>(a.segment),
                                a.activity, {}, {}, a.player};
        if (a.facing >= 0) out.occupant->heading = static_cast<Heading>(a.facing.raw());
        if (a.caste == Caste::brood && a.phase) out.occupant->brood_phase = a.phase.raw();
        // recon: DoCalcTile (src/ui/edit_view.c), SetMyLife (src/simulation/life_tiles.c).
        // Preserve the tail mark even when the controlled body has since changed form.
        if (a.caste == Caste::unknown) {
            const i16 type = a.player ? g.player.type : life;
            out.occupant->mark = (type & 0x78) == 0x58 ? AntMark::unnamed_a : AntMark::unnamed_b;
        }
        if (a.player && a.tail) {
            out.occupant->part = Segment::tail;
            out.occupant->heading = static_cast<Heading>(g.player.direction.raw());
        }
        if (a.player) {
            if (const auto me = engine.individual(id)) out.occupant->activity = me->activity;
        }
    }
    if (c.creature) out.creature = creature_part(g, c);
}
}  // namespace

std::optional<CellInfo> Engine::inspect(Location at) const {
    if (!local(at)) return {};
    CellInfo out{};
    read_cell(*this, *game_, at, out);
    return out;
}

// recon: MagnifyMenu (src/ui/editor_menus.c)
std::optional<PlaneSnapshot> Engine::plane(Plane which) const {
    const int width = plane_width(which);
    if (!width) return {};
    PlaneSnapshot result{width, 64, {}, game_->surface.terrain_set == 1};
    result.cells.reserve(static_cast<std::size_t>(result.width * result.height));
    for (int y = 0; y < result.height; ++y)
        for (int x = 0; x < result.width; ++x)
            read_cell(*this, *game_, {which, x, y}, result.cells.emplace_back());
    return result;
}

// recon: SimColonies, NotMowed (src/simulation/yard.c), MakeHousePatch (src/simulation/map_patches.c)
YardMap Engine::yard() const {
    const auto map = overview(*game_);
    YardMap result{};
    for (std::size_t x = 0; x < result.size(); ++x) {
        for (std::size_t y = 0; y < result[x].size(); ++y) {
            const auto& p = map[x][y];
            result[x][y] = {static_cast<PatchKind>(p.feature), p.black.raw(), p.red.raw(),
                p.current, p.house, p.counts_for_eviction, (game_->yard.grass[x] & (i16{1} << p.y)) != 0,
                p.penny, p.clip, p.human, p.dog};
        }
    }
    return result;
}

// recon: DoAntSim (src/simulation/surface_ants.c), SimColonies (src/simulation/yard.c)
GameState Engine::state() const {
    const auto& g = *game_;
    const auto& o = g.controls;
    const auto& y = g.yard;
    std::optional<Side> winner;
    if (g.over) winner = g.black_won ? Side::black : Side::red;
    return {static_cast<GameType>(g.type.raw()), g.clocks.game_time.raw(), g.clocks.paused != 0,
            winner, pending(), {y.patch[0].raw(), y.patch[1].raw()}, y.house_colonies.raw(), 25,
            g.forced_attacks.raw(), y.for_sale != 0, g.just_transferred != 0,
            player_info(g), colony(g, Side::black),
            colony(g, Side::red), {ratios(g, AllocationKind::behavior), ratios(g, AllocationKind::caste),
            o.lay_down_queen != 0, o.picture_dialogs != 0, o.messages != 0, o.silly != 0,
            o.music != 0, o.effects != 0, o.invincible != 0, o.never_hungry != 0, o.always_healthy != 0},
            environment(g), spider_state(g), lesson_state(g)};
}

// recon: HistUpdate (src/ui/history_window.c), CalcScore, ScoreDialog (src/ui/scenario_dialogs.c)
Statistics Engine::statistics() const {
    const auto& h = game_->history;
    const auto score = score_dialog(*game_);
    const auto& a = score.components;
    Statistics result{{}, h.eggs_laid.raw(), h.eggs_died.raw(), score.total.raw(), score.rating.raw(),
        a[0].raw(), a[1].raw(), a[2].raw(), a[3].raw(), a[4].raw(), a[5].raw(), a[6].raw(), a[7].raw()};
    // recon: drawHistGraph (src/ui/history_window.c)
    i16 i = h.start;
    for (auto& sample : result.retained_history) {
        sample = {h.black_population[i].raw(), h.red_population[i].raw(),
            h.black_food[i].raw(), h.red_food[i].raw(), h.black_health[i].raw(), h.red_health[i].raw(),
            h.surface_food[i].raw(), h.eaten[i].raw(), h.expired[i].raw(), h.killed[i].raw()};
        i = (i + 1) & 63;
    }
    result.history.assign(result.retained_history.end() - h.count.raw(), result.retained_history.end());
    return result;
}

}  // namespace simant
