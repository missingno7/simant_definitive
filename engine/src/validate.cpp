#include "save.hpp"
#include "simant/yard.hpp"

#include <limits>
#include <unordered_set>

namespace simant {
namespace {

bool in(i16 value, int lo, int hi) { return lo <= value.raw() && value.raw() <= hi; }
bool flag(i16 value) { return in(value, 0, 1); }
bool surface(i16 x, i16 y) { return in(x, 0, 127) && in(y, 0, 63); }
bool cell(i16 plane, i16 x, i16 y) {
    return in(plane, 1, 3) && surface(x, y) && (plane == 1 || x < 64);
}
bool patch(const Point& p) { return in(p[0], 0, 11) && in(p[1], 0, 15); }

// ant-model/fields.json and lifecycle.json references.persistence. Even an
// inactive slot can be visited after relocation, replacement or a stale pursuit.
bool list(const Simulation& g, const auto& a, int width) {
    if (!in(a.end, 0, static_cast<int>(a.x.size()) - 1)) return false;
    for (std::size_t i = 0; i < a.x.size(); ++i) {
        if (!in(a.x[i], 0, width - 1) || a.y[i] >= 64) return false;
        if (a.type[i] && (a.mode[i] >= 20 || a.mode[i] == 12 || a.mode[i] == 18)) return false;
        // LostHeadA/B/R and LostTailB/R probe the partner before searching
        // the list. An orphan is legal, a probe beyond the grid is not.
        if (a.mode[i] != 9) continue;
        const i16 type = a.type[i] & 127;
        const bool head = width == 64 && type >= 96 && type < 104;
        if (!head && (type < 104 || (width == 64 && type >= 112))) continue;
        const i16 dir = (type & 7) ^ (head ? i16{4} : i16{0});
        if (!in(a.x[i] + g.tables.dx[dir], 0, width - 1) ||
            !in(a.y[i] + g.tables.dy[dir], 0, 63)) return false;
    }
    return true;
}

bool colony(const Colony& c) {
    // CheatKeys adds ten to either stock without a cap. FinishBirth adjusts
    // the previous census in place, including decrementing new queens.
    if (!in(c.health, 0, 100) || !in(c.strategy, 0, 5) || !in(c.fly_away, 0, 200) ||
        !in(c.swarm_count, 0, 50) || !in(c.swarm_delay, 0, 18)) return false;
    for (auto x : c.nest.holes) if (x >= 128) return false;
    for (auto n : c.activity_counts) if (n < 0) return false;
    for (auto n : c.mode_counts) if (n < 0) return false;
    return surface(c.nest.last_hole[0], c.nest.last_hole[1]) &&
           cell(2, c.nest.last_exit[0], c.nest.last_exit[1]) &&
           (cell(2, c.last_egg[0], c.last_egg[1]) || (c.last_egg[0] == -1 && c.last_egg[1] == -1));
}

bool orders(const Player& p) {
    if (!cell(p.plane, p.x, p.y) || !in(p.direction, 0, 7) || !in(p.mode, 0, 2) ||
        !in(p.type, 0, 0x60) || (p.type & 7) || p.color || !flag(p.wants_food) ||
        !in(p.egg_carried, 0, 255) || !in(p.egg, 0, 7) || !in(p.health, 0, 100) ||
        !flag(p.move) || !flag(p.started_fight) || !flag(p.drop_alarm) || !flag(p.nest_started) ||
        !in(p.command, 0, 4) || !in(p.crazy_direction, 0, 7) || !in(p.crazy_rotation, -1, 1) ||
        (p.food_kind != -1 && p.food_kind != 0 && p.food_kind != 3) ||
        !cell(p.goal_plane, p.goal_x, p.goal_y) || !surface(p.reborn_x, p.reborn_y) ||
        !in(p.target_life, 0, 255) || !in(p.target_index, -1, 999)) return false;
    if (p.target_plane && (!cell(p.target_plane, p.target_x, p.target_y) ||
        (p.target_plane != 1 && p.target_index >= 500))) return false;
    // DoAntMoveY rechecks the count, tombstone and high nibble at dispatch.
    return !p.move || p.command < 3 || (p.target_plane && p.target_index >= 0);
}

bool actors(const Simulation& g) {
    const auto& c = g.creatures;
    const auto& a = c.lions;
    if (!in(a.end, 0, 9) || !in(a.initial, 0, 10)) return false;
    for (std::size_t i = 0; i < a.x.size(); ++i)
        if (!surface(a.x[i], a.y[i]) || a.mode[i] > 2 || a.frame[i] > 6) return false;
    for (std::size_t i = 0; i < c.sow_x.size(); ++i)
        if (!surface(c.sow_x[i], c.sow_y[i]) || !in(c.sow_direction[i], 0, 7)) return false;
    if (!flag(c.pillar_state) || !in(c.pillar_direction, 0, 3) ||
        !in(c.pillar_segment, 0, 5) || (c.pillar_state && !c.pillar_segment) ||
        !in(c.pillar_x, -7, 135) || !in(c.pillar_y, -7, 70)) return false;
    const auto& s = c.spider;
    if (!flag(s.enabled) || !flag(s.reverse) || !flag(s.chased) ||
        !in(s.cycle, 0, 1023) || !in(s.cycle2, 0, 1023) ||
        (!surface(s.user_x, s.user_y) && !(s.user_x == 64 && s.user_y == 64)) ||
        (s.enabled && s.mode == 5 && !in(s.death_count, 1, 500)) ||
         !in(s.mode, 0, 5) || !in(s.direction, 0, 7) ||
        (s.command && !in(s.command, 6, 8)) || !in(s.target_life, -1, 255) ||
        !in(s.target, -2, 999) || (s.mode == 2 && s.target == -2) ||
        (s.enabled && !surface(s.x >> 4, s.y >> 4)) ||
        (s.mode == 3 && s.target != -2 && !(g.pending && g.pending->resume == Pending::Resume::spider &&
                                           g.pending->decision.cause == DeathCause::spider && s.target == -1)))
        return false;

    const auto& y = g.yard;
    // SimKidInside has no frame tables for nodes 16..19, and exit
    // probabilities at 36 and 37 are zero. Node 38 selects SimKidOutside.
    auto node = y.node_number;
    if (in(node, 0, 15) || node == 20 || node == 21) {
        if (y.node_count < 0 || (!y.for_sale && y.node_count > g.tables.node_len[node])) return false;
    } else if (!in(node, 30, 35) && node != 38) return false;
    return in(y.dog_direction, 0, 5) && in(y.boy_direction, 0, 3) &&
           in(y.cat_direction, 0, 7) && in(y.cat_on, 0, 3) && in(y.bird_on, 0, 2) &&
           in(y.boy_here, 0, 5) && flag(y.mowing) && flag(y.foot_here) &&
           flag(y.for_sale) && flag(y.rain) && flag(y.foot_toggle) &&
           (!y.mowing || (in(y.boy_patch_x, 0, 11) && in(y.boy_patch_y, 0, 15)));
}

bool controls(const Controls& o) {
    for (const auto* a : {&o.activity, &o.caste})
        if (!in(a->preset, 0, 2) || !flag(a->automatic)) return false;
    for (std::size_t i = 1; i <= 6; ++i)
        if (!in(o.experiment_subtypes[i], 0, i == 5 ? 4 : 1)) return false;
    return !o.global_key && !o.special_actions && flag(o.experiment_repeat) &&
           surface(o.experiment_last[0], o.experiment_last[1]) &&
           (o.tool == -1 || o.tool == 10 || o.tool == 11) && in(o.experimental_tool, 0, 7) &&
           (o.make_mode == 1 || o.make_mode == 2 || o.make_mode == 4) &&
           flag(o.lay_down_queen) && flag(o.saved_pause) && flag(o.always_healthy) &&
           flag(o.never_hungry) && flag(o.invincible) && flag(o.music) && flag(o.effects) &&
           flag(o.messages) && flag(o.picture_dialogs) && flag(o.silly);
}

bool decision(const Simulation& g) {
    if (g.decisions >= (std::uint64_t{1} << 63)) return false;
    if (!g.pending) return true;
    const auto& w = *g.pending;
    const auto& d = w.decision;
    using Phase = Pending::Resume;
    using Death = DeathCause;
    if (!d.id || d.id != g.decisions || d.place != patch_at(g) ||
        static_cast<std::uint64_t>(d.subject) >= g.identities.next ||
        w.lesson.action > LessonGoal::enter_either_nest || w.resume > Phase::complete) return false;
    const bool list_step = w.resume == Phase::surface || w.resume == Phase::black || w.resume == Phase::red;
    if ((list_step && w.slot != g.ant_index) || (!list_step && w.role) ||
        (!list_step && w.resume != Phase::lion && w.slot) ||
        (d.cause != Death::foot && (w.foot.inside || w.foot.scan)) ||
        (!w.foot.scan && (w.foot.left || w.foot.right || w.foot.top || w.foot.bottom)) ||
        (!w.foot.scan && d.cause != Death::spider && (w.x || w.y)) ||
        (d.kind != Decision::Kind::relocation && d.subject != IndividualId{})) return false;
    if (d.kind == Decision::Kind::result)
        return w.resume == Phase::complete && !d.cause && g.over &&
               d.winner == (g.black_won ? Side::black : Side::red);
    if (g.type != game_type::full || d.winner) return false;
    if (d.kind == Decision::Kind::payoff)
        return w.resume == Phase::water && !d.cause && g.over && g.black_won;
    if (d.kind != Decision::Kind::relocation || !d.cause || w.slot < 0 ||
        g.yard.black_colonies < 2 || !can_relocate(g.yard) ||
        g.yard.black[g.yard.patch[0]][g.yard.patch[1]]) return false;
    const auto& f = w.foot;
    if (f.scan) {
        int dx = f.right.raw() - f.left.raw(), dy = f.bottom.raw() - f.top.raw();
        if (w.resume != Phase::yard || d.cause != Death::foot ||
            !((dx == 6 && dy == 16) || (dx == 16 && dy == 6)) ||
            !in(w.x, 0, 127) || !in(w.y, 1, 64) ||
            w.x < f.left || w.x >= f.right || w.y <= f.top || w.y > f.bottom) return false;
    }
    switch (w.resume) {
    case Phase::yard: return d.cause == Death::foot || d.cause == Death::mower || d.cause == Death::spray;
    case Phase::lion: return d.cause == Death::antlion && w.slot < g.creatures.lions.end;
    case Phase::spider:
        return (d.cause == Death::spider && surface(w.x, w.y)) ||
               d.cause == Death::spider_overwhelmed || d.cause == Death::spider_left_patch;
    case Phase::surface:
        return d.cause == Death::combat && w.slot < g.surface.ants.end &&
               in(w.role, 0, 19) && w.role != 12 && w.role != 18;
    case Phase::black:
    case Phase::red:
        return d.cause == Death::combat && (w.role == 0 || w.role == 14) &&
               w.slot < (w.resume == Phase::black ? g.black : g.red).nest.ants.end;
    case Phase::health: return d.cause == Death::starvation || d.cause == Death::drowning;
    case Phase::movement: return d.cause == Death::combat || d.cause == Death::electrocution;
    default: return false;
    }
}

bool identities(const Simulation& g) {
    const auto& ids = g.identities;
    if (!ids.enabled || !ids.next || ids.next >= (std::uint64_t{1} << 63) ||
        ids.patch != patch_at(g) || ids.reason != Cause::none ||
        ids.pending.body.id != IndividualId{} || ids.pending.brood.id != IndividualId{} ||
        ids.pending.parent != IndividualId{}) return false;
    std::unordered_set<IndividualId> owners;
    auto individual = [&](const Individual& a) {
        if (a.id == IndividualId{}) return true;
        if (static_cast<std::uint64_t>(a.id) >= ids.next || !owners.insert(a.id).second ||
            a.kind > Species::caterpillar || a.colony > Side::red || a.caste > Caste::unknown ||
            a.direction > Heading::north_west || a.load > Load::pebble ||
            a.activity > Activity::dormant || a.form > Form::tile ||
            (a.brood_phase && (*a.brood_phase < 1 || *a.brood_phase > 7))) return false;
        const auto [plane, x, y] = a.cell;
        if (plane == Plane::yard) return x == static_cast<std::int16_t>(x) && y == static_cast<std::int16_t>(y);
        if (a.kind == Species::caterpillar)
            return plane == Plane::surface && x >= -6 && x <= 134 && y >= -6 && y <= 69;
        return plane <= Plane::red_nest && x >= 0 && x < (plane == Plane::surface ? 128 : 64) &&
               y >= 0 && y < 64;
    };
    auto tag = [&](const identity::Tag& t) {
        if (!individual(t.body) || !individual(t.brood) || t.body.carrier != IndividualId{} ||
            static_cast<std::uint64_t>(t.parent) >= ids.next) return false;
        if (t.parent != IndividualId{} && t.body.id != IndividualId{}) return false;
        return t.brood.id == IndividualId{} ||
               (t.body.id != IndividualId{} && t.brood.form == Form::carried &&
                t.brood.kind == Species::ant && !t.brood.controlled &&
                t.brood.carrier == t.body.id && t.brood.cell == t.body.cell);
    };
    // A queen tail may outlive its head. Other occupied slots own one body.
    auto columns = [&](const auto& a, i16 row) {
        const auto& tags = ids.rows[row];
        if (tags.size() != static_cast<std::size_t>(a.end.raw())) return false;
        for (std::size_t i = 0; i < tags.size(); ++i) {
            const auto& t = tags[i];
            bool tail = (a.type[i] & 0x78) == 0x68;
            bool owner = a.type[i] && !tail;
            if (owner != (t.body.id != IndividualId{}) || (!tail && t.parent != IndividualId{}))
                return false;
            if (owner && (t.body.cell.x != a.x[i].raw() || t.body.cell.y != a.y[i].raw())) return false;
        }
        return true;
    };
    if (!columns(g.surface.ants, identity::surface) || !columns(g.black.nest.ants, identity::black) ||
        !columns(g.red.nest.ants, identity::red)) return false;
    const auto& c = g.creatures;
    const int counts[] = {c.lions.end.raw(), c.spider.enabled.raw(), c.pillar_state.raw(),
                          3, 1, 1, g.yard.cat_on != 0, g.yard.bird_on != 0};
    constexpr Species kinds[] = {Species::ant, Species::ant, Species::ant, Species::ant,
        Species::antlion, Species::spider, Species::caterpillar, Species::sowbug,
        Species::human, Species::dog, Species::cat, Species::bird};
    for (std::size_t r = 0; r < ids.rows.size(); ++r) {
        const auto& row = ids.rows[r];
        int owners_in_row = 0;
        for (std::size_t i = 0; i < row.size(); ++i) {
            const auto& t = row[i];
            if (r >= 4 && (t.body.id != IndividualId{}) != (i < static_cast<unsigned>(counts[r - 4])))
                return false;
            if (!tag(t) || ((r == 0 || r >= 4) && t.parent != IndividualId{})) return false;
            const auto& a = t.body;
            if (a.id == IndividualId{}) continue;
            ++owners_in_row;
            if (a.kind != kinds[r] || a.controlled != (r == 0 || (r == 5 && g.player.mode == 1)))
                return false;
            // identity::creature publishes the high twelve bits of each spider coordinate.
            if (r == identity::spider.raw() && a.cell != cell_at(1, c.spider.x >> 4, c.spider.y >> 4))
                return false;
            if (r == 0 && (a.form != Form::player || a.cell != player_at(g))) return false;
            if (r >= 1 && r <= 3 && a.form != Form::body && a.form != Form::fight) return false;
            if (r >= 4 && (a.form != Form::body || t.brood.id != IndividualId{})) return false;
            if (r >= 1 && r <= 3 && a.cell.plane != static_cast<Plane>(r)) return false;
            if (r >= 4 && a.cell.plane != (r >= 8 ? Plane::yard : Plane::surface)) return false;
        }
        if (r >= 4 && owners_in_row != counts[r - 4]) return false;
        if (r == 0 && !g.over && !(g.pending && g.pending->decision.kind == Decision::Kind::relocation) &&
            owners_in_row != static_cast<int>(g.player.mode == 0)) return false;
    }
    for (const auto& tile : ids.tiles) {
        const auto& a = tile.tag.body;
        if (!tag(tile.tag) || a.controlled || a.id == IndividualId{} || a.form != Form::tile || a.kind != Species::ant ||
            (a.cell.plane != Plane::surface && a.cell.plane != Plane::black_nest)) return false;
    }
    return true;
}
}  // namespace

std::optional<LoadError> validate_world(const Simulation& g) {
    const auto& a = g.surface;
    if (!list(g, a.ants, 128) || !list(g, g.black.nest.ants, 64) || !list(g, g.red.nest.ants, 64) ||
        !in(g.ant_index, -1, 1000)) return LoadError::invalid_list;
    if (!in(g.type, 0, 3) || !patch(g.yard.patch) || !patch(g.yard.selected) ||
        !flag(g.just_transferred) || !flag(a.clear_rain) ||
        !flag(a.terrain_set) || a.tileset_id != 1000 + a.terrain_set ||
        a.barrier.raw() != (a.terrain_set ? 144 : 80) || !in(a.drop_direction, 0, 3) ||
        !in(a.dead_index, 0, 99) || !in(g.water_table, 4, 64) ||
        !in(g.history.start, 0, 63) || !in(g.history.count, 0, 63) ||
        !in(g.clocks.cycle, 0, 4096) || !in(g.clocks.yard_cycle, -1, 1023) ||
        !flag(g.clocks.paused) || !in(g.theme, 0, 2) ||
        !flag(g.over) || !flag(g.black_won) || !in(g.lesson, 1, 57) || !flag(g.lesson_given) ||
        !in(g.tutor_count, 0, 1024) || g.exercise.action > LessonGoal::enter_either_nest ||
        !colony(g.black) || !colony(g.red) || !controls(g.controls) ||
        !in(g.next_black_caste, 2, 8) || (g.next_black_caste & 1)) return LoadError::invalid_world;
    for (std::size_t i = 0; i < a.rain_x.size(); ++i)
        if (!surface(a.rain_x[i], a.rain_y[i]) || !surface(a.dead_x[i], a.dead_y[i]))
            return LoadError::invalid_world;
    const auto& r = g.initiator;
    if (!flag(r.active) || !in(r.task, 0, 2) || !in(r.plane, 0, 3) ||
        !surface(r.x, r.y) || !actors(g)) return LoadError::invalid_actor;
    if (!orders(g.player) || (g.player.mode == 2 && g.type != game_type::experimental)) return LoadError::invalid_order;
    return {};
}

std::variant<Engine, LoadError> Engine::validated_load(std::unique_ptr<Simulation>&& g, std::uint64_t credit) {
    if (auto error = validate_world(*g)) return *error;
    if (!identities(*g)) return LoadError::invalid_identity;
    if (!decision(*g) || credit > std::numeric_limits<std::uint64_t>::max() - UINT32_MAX)
        return LoadError::invalid_decision;
    return Engine(std::move(g), credit);
}

}  // namespace simant
