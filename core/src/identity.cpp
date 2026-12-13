#include "simant/identity.hpp"
#include "simant/world.hpp"
#include <algorithm>
#include <utility>

namespace simant::identity {
namespace {
using scene::Activity;
using scene::Species;
using scene::Caste;
using scene::Load;

Location cell(i16 row, i16 x, i16 y) {
    return {static_cast<Plane>(row.raw()), x.raw(), y.raw()};
}

Tag* slot(Simulation& g, i16 row, i16 i) {
    auto& entries = g.identities.rows[row];
    if (i < 0 || static_cast<std::size_t>(i.raw()) >= entries.size()) return nullptr;
    return &entries[static_cast<std::size_t>(i.raw())];
}

Tag& extend(Simulation& g, i16 row, i16 i) {
    auto& entries = g.identities.rows[row];
    const auto index = static_cast<std::size_t>(i.raw());
    if (index >= entries.size()) entries.resize(index + 1);
    return entries[index];
}

void emit(Simulation& g, const Individual& a, Change change, Cause cause, Location from) {
    g.identities.events.push_back({u32(g.clocks.game_time).raw(), change, cause, a.id, from,
                                   a.cell, a.direction, a.activity, a.form, a.carrier,
                                   a.kind, a.colony, a.caste, a.load});
}

void end(Simulation& g, Individual& a, Cause cause) {
    if (a.id == IndividualId{}) return;
    if (a.controlled) emit(g, a, Change::released_control, cause, a.cell);
    emit(g, a, Change::removed, cause, a.cell);
    a = {};
}

// recon: DoAntSim (src/simulation/surface_ants.c), lifecycle.json INFERRED.invariants
// Only compare projections of a known owner. Never pair two observations by location.
void update(Simulation& g, Individual& old, Individual a, Cause cause) {
    if (old.id == IndividualId{}) {
        // stop: invalid
        if (!g.identities.next) throw Fault("Individual identity space exhausted");
        a.id = static_cast<IndividualId>(g.identities.next++);
        emit(g, a, Change::created, cause, a.cell);
    } else {
        a.id = old.id;
        if (old.controlled && !a.controlled) emit(g, old, Change::released_control, cause, old.cell);
        if (a.cell.plane != old.cell.plane) emit(g, a, Change::changed_plane, cause, old.cell);
        else if (a.cell != old.cell) {
            const bool cut = cause == Cause::custody || cause == Cause::replacement ||
                             cause == Cause::exchange || cause == Cause::predation ||
                             cause == Cause::stale_record || cause == Cause::generation;
            emit(g, a, cut ? Change::relocated : Change::moved, cause, old.cell);
        }
        if (a.form != old.form || a.caste != old.caste || a.load != old.load ||
            a.colony != old.colony || a.carrier != old.carrier)
            emit(g, a, Change::changed_form, cause, old.cell);
        if (a.direction != old.direction) emit(g, a, Change::turned, cause, old.cell);
        if (a.activity != old.activity) emit(g, a, Change::changed_activity, cause, old.cell);
    }
    if (!old.controlled && a.controlled) emit(g, a, Change::took_control, cause, a.cell);
    old = a;
}

// recon: DoCalcTile (src/ui/edit_view.c), DoAntMoveY (src/simulation/yellow_ant.c)
Individual ant(const Simulation& g, Location place, i16 type, std::optional<i16> mode, Form form) {
    const bool me = form == Form::player;
    // FE/FF in a column are raw payloads, never the player's Life markers.
    constexpr i16 marker = 255;
    const auto view = scene::ant(g, me ? marker : (type & 0x7f), mode);
    Individual a{};
    a.kind = Species::ant;
    a.cell = place;
    a.caste = view.caste;
    a.colony = me ? view.colony : std::optional<Side>((type & 128) ? Side::red : Side::black);
    a.load = view.load;
    a.form = form;
    a.controlled = me;
    a.activity = view.activity;
    if (view.facing >= 0 && form != Form::fight)
        a.direction = static_cast<Heading>(view.facing.raw());
    if (me) {
        a.activity = Activity::idle;
        if (g.player.move) {
            switch (g.player.command.raw()) {
            case 0: a.activity = Activity::walking; break;
            case 1: a.activity = Activity::interacting; break;
            case 2: a.activity = Activity::digging; break;
            case 3: a.activity = Activity::attacking; break;
            case 4: a.activity = Activity::requesting_food; break;
            default: a.activity.reset(); break;
            }
        }
    }
    return a;
}

// recon: DoNestingB/R (src/simulation/black_nest.c, red_nest.c)
void follow(Simulation& g, Tag& t, Cause cause) {
    if (t.brood.id == IndividualId{}) return;
    if (t.body.load != Load::egg && t.body.form != Form::fight) {
        end(g, t.brood, Cause::overwrite);
        return;
    }
    auto cargo = t.brood;
    cargo.cell = t.body.cell;
    cargo.carrier = t.body.id;
    cargo.form = Form::carried;
    cargo.activity.reset();
    update(g, t.brood, cargo, cause);
}

// recon: DoAntSimA/B/R, DoFightA (src/simulation/surface_ants.c, black_nest.c, red_nest.c)
template<std::size_t N>
void project(Simulation& g, const AntList<N>& list, i16 row, i16 i, Cause cause) {
    if (i < 0 || i >= list.end) return;
    auto& t = extend(g, row, i);
    const i16 type = list.type[i];
    if (!type || (type & 0x78) == 0x68) {
        if (!type || t.body.id != IndividualId{}) retire(g, t, cause == Cause::none ? Cause::death : cause);
        return;
    }
    t.parent = {};
    const bool proxy = (type & 0x78) == 0x70;
    auto a = ant(g, cell(row, list.x[i], list.y[i]), type, list.mode[i], proxy ? Form::fight : Form::body);
    if (proxy) {
        a.activity = Activity::fighting;
        if (list.status[i] && (list.status[i] & 0x78) != 0x70) {
            const auto payload = scene::ant(g, list.status[i] & 0x7f, {});
            a.caste = payload.caste;
            a.load = payload.load;
        }
    }
    if (cause == Cause::none && t.body.id == IndividualId{}) cause = Cause::conversion;
    update(g, t.body, a, cause);
    follow(g, t, cause);
}

// recon: SimBird, SimCat, SimDog, SimKidInside/Outside (src/simulation/yard.c)
// recon: DoAntLions, DoPillar, DoSow (src/simulation/yard_creatures.c), MoveSpider (src/simulation/spider.c)
void creature(Simulation& g, i16 row, i16 i, Cause cause) {
    const auto& c = g.creatures;
    const auto& y = g.yard;
    bool active = true;
    Individual a{};
    i16 dir = -1;
    switch (row.raw()) {
    case pit.raw():
        if (i >= c.lions.end) return;
        a.kind = Species::antlion;
        a.cell = cell(surface, c.lions.x[i], c.lions.y[i]);
        a.activity = c.lions.mode[i] == 0 ? Activity::waiting :
                     c.lions.mode[i] == 1 ? Activity::emerging : Activity::retracting;
        break;
    case spider.raw(): {
        const auto& s = c.spider;
        active = s.enabled != 0;
        a.kind = Species::spider;
        a.cell = cell(surface, s.x >> 4, s.y >> 4);
        a.controlled = g.player.mode == 1;
        dir = s.direction;
        switch (s.mode.raw()) {
        case 0: a.activity = Activity::idle; break;
        case 1: a.activity = Activity::walking; break;
        case 2: a.activity = Activity::pursuing; break;
        case 3: a.activity = Activity::feeding; break;
        case 4: a.activity = Activity::fleeing; break;
        case 5: a.activity = Activity::dying; break;
        }
        break;
    }
    case pillar.raw():
        active = c.pillar_state != 0;
        a.kind = Species::caterpillar;
        a.cell = cell(surface, c.pillar_x, c.pillar_y);
        dir = c.pillar_direction * 2;
        break;
    case sow.raw():
        a.kind = Species::sowbug;
        a.cell = cell(surface, c.sow_x[i], c.sow_y[i]);
        dir = c.sow_direction[i];
        if (g.surface.terrain_set) a.activity = Activity::dormant;
        break;
    case boy.raw():
        a.kind = Species::human;
        a.cell = cell(0, y.boy_x, y.boy_y);
        dir = y.boy_direction * 2;
        if (y.mowing) a.activity = Activity::mowing;
        break;
    case dog.raw():
        a.kind = Species::dog;
        a.cell = cell(0, y.dog_x, y.dog_y);
        if (y.dog_direction < 4) dir = y.dog_direction * 2;
        break;
    case cat.raw():
        active = y.cat_on != 0;
        a.kind = Species::cat;
        a.cell = cell(0, y.cat_x, y.cat_y);
        dir = y.cat_direction;
        a.activity = y.cat_on == 1 ? Activity::walking :
                     y.cat_on == 2 ? Activity::sitting : Activity::fleeing;
        break;
    case bird.raw():
        active = y.bird_on != 0;
        a.kind = Species::bird;
        a.cell = cell(0, y.bird_x, y.bird_y);
        a.activity = y.bird_on == 1 ? Activity::flying : Activity::leaving;
        break;
    }
    if (dir >= 0 && dir < 8) a.direction = static_cast<Heading>(dir.raw());
    if (active) {
        auto& tag = extend(g, row, i);
        if (tag.body.id == IndividualId{} && cause == Cause::none) cause = Cause::arrival;
        update(g, tag.body, a, cause);
    } else {
        if (cause == Cause::none) cause = Cause::departure;
        remove(g, row, i, cause);
    }
}
}  // namespace

i16 plane(const Simulation& g, const Nest& nest) { return &nest == &g.black.nest ? black : red; }

void begin(Simulation& g) {
    g.identities.enabled = true;
}

void refresh(Simulation& g, i16 row, i16 index, Cause cause) {
    if (!g.identities.enabled) return;
    if (row == surface) project(g, g.surface.ants, row, index, cause);
    else if (row == black) project(g, g.black.nest.ants, row, index, cause);
    else if (row == red) project(g, g.red.nest.ants, row, index, cause);
    else if (row == player) {
        const auto& p = g.player;
        auto* t = slot(g, player, 0);
        if (!t || t->body.id == IndividualId{} || p.mode) return;
        update(g, t->body, ant(g, cell(p.plane, p.x, p.y), p.type, {}, Form::player), cause);
        follow(g, *t, cause);
    } else creature(g, row, index, cause);
}

Tag take(Simulation& g, i16 row, i16 index) {
    if (auto* t = slot(g, row, index)) return std::exchange(*t, Tag{});
    return {};
}

void retire(Simulation& g, Tag& t, Cause cause) {
    end(g, t.brood, cause);
    end(g, t.body, cause);
    t = {};
}

void remove(Simulation& g, i16 row, i16 index, Cause cause) {
    if (auto* t = slot(g, row, index)) retire(g, *t, cause);
}

void reset(Simulation& g, i16 first, i16 last, Cause cause) {
    if (!g.identities.enabled) return;
    for (i16 r = first; r <= last; ++r) {
        auto& entries = g.identities.rows[r];
        for (auto& t : entries) retire(g, t, cause);
        entries.clear();
    }
    auto& tiles = g.identities.tiles;
    std::erase_if(tiles, [&](Tile& tile) {
        const i16 r = i16::wrap(static_cast<int>(tile.tag.body.cell.plane));
        if (r < first || r > last) return false;
        retire(g, tile.tag, cause);
        return true;
    });
}

// recon: CompactListA/B/R, RemoveFromAList (src/simulation/ant_lists.c), KillAntLion (src/simulation/yard_creatures.c)
void shift(Simulation& g, i16 row, i16 from, i16 to) {
    if (!g.identities.enabled) return;
    auto moved = take(g, row, from);
    extend(g, row, to) = moved;
}

void truncate(Simulation& g, i16 row, i16 end_index) {
    if (g.identities.enabled) g.identities.rows[row].resize(static_cast<std::size_t>(end_index.raw()));
}

void prepare(Simulation& g, Tag t, Cause reason) {
    if (!g.identities.enabled) return;
    g.identities.pending = t;
    g.identities.reason = reason;
}

void cancel(Simulation& g, Cause cause) {
    retire(g, g.identities.pending, cause);
    g.identities.reason = {};
}

// recon: AddAntToAList/BList/RList (src/simulation/ant_lists.c)
void append(Simulation& g, i16 row, i16 i, Cause cause) {
    auto& ids = g.identities;
    if (!ids.enabled) return;
    if (ids.reason != Cause::none) {
        cause = std::exchange(ids.reason, Cause{});
        extend(g, row, i) = std::exchange(ids.pending, Tag{});
    }
    refresh(g, row, i, cause);
}

// recon: QueenMoveB/R, MakeNewTailB/R (src/simulation/black_nest.c, red_nest.c)
void link(Simulation& g, i16 row, i16 head, i16 tail) {
    auto* a = slot(g, row, head);
    auto* b = slot(g, row, tail);
    if (a && b && b->body.id == IndividualId{}) b->parent = a->body.id;
}

// recon: StartFightA, GetWinner (src/simulation/surface_ants.c), CheckNestFightB/R, DoNestAntB/R
void fight(Simulation& g, i16 row, i16 attacker, i16 target, bool first_won, bool attacker_stays) {
    if (!g.identities.enabled) return;
    if (!first_won) {
        remove(g, row, target, Cause::combat);
        if (!attacker_stays) extend(g, row, target) = take(g, row, attacker);
    } else if (!attacker_stays) remove(g, row, attacker, Cause::combat);
    refresh(g, row, target, Cause::combat);
}

// recon: PickupMyEgg, DropMyEgg (src/simulation/life_tiles.c), DoNestingB/R
void discard(Simulation& g, i16 row, i16 carrier) {
    if (auto* t = slot(g, row, carrier)) end(g, t->brood, Cause::overwrite);
}

void pickup(Simulation& g, i16 row, i16 egg, i16 holder, i16 carrier) {
    if (!g.identities.enabled) return;
    discard(g, holder, carrier);
    auto taken = take(g, row, egg);
    auto* t = slot(g, holder, carrier);
    if (t && t->body.id != IndividualId{}) {
        t->brood = std::exchange(taken.body, Individual{});
        auto cargo = t->brood;
        cargo.form = Form::carried;
        cargo.cell = t->body.cell;
        cargo.carrier = t->body.id;
        cargo.activity.reset();
        if (cargo.id != IndividualId{}) update(g, t->brood, cargo, Cause::custody);
    }
    retire(g, taken, Cause::custody);
}

void drop(Simulation& g, i16 row, i16 carrier) {
    if (auto* t = slot(g, row, carrier)) {
        Tag cargo;
        cargo.body = std::exchange(t->brood, Individual{});
        prepare(g, cargo, Cause::custody);
    }
}

// recon: DoLifeExchange (src/simulation/life_tiles.c)
// A head append with no room for its tail leaves Me unchanged on failure.
void outgoing(Simulation& g) {
    if (!g.identities.enabled) return;
    const auto& p = g.player;
    const i16 room = p.plane <= 1 ? ant_ids::surface_limit - g.surface.ants.end :
        ant_ids::nest_limit - (p.plane == 2 ? g.black : g.red).nest.ants.end;
    if (room > 0 && (p.type != 0x60 || room >= 2))
        prepare(g, take(g, player, 0), Cause::exchange);
}

// recon: DoLifeExchange (src/simulation/life_tiles.c)
// Called only after both queen appends have succeeded.
void released_queen(Simulation& g) {
    if (!g.identities.enabled) return;
    const auto row = g.player.plane <= 1 ? surface : g.player.plane;
    const auto bound = i16::wrap(static_cast<std::int64_t>(g.identities.rows[row].size()));
    link(g, row, bound - 2, bound - 1);
}

// recon: YellowDeath, YellowBirth (src/ui/yellow_commands.c), InitYelloAnt (src/simulation/world_generation.c)
void control(Simulation& g, Tag t, Cause cause) {
    if (!g.identities.enabled) return;
    remove(g, player, 0, cause);
    const auto& p = g.player;
    if (p.mode == 0) {
        if (auto* s = slot(g, spider, 0); s && s->body.controlled) refresh(g, spider);
        update(g, t.body, ant(g, cell(p.plane, p.x, p.y), p.type, {}, Form::player), cause);
        follow(g, t, cause);
        extend(g, player, 0) = t;
    } else retire(g, t, cause);
}

void keep_load(Simulation& g) {
    if (auto* t = slot(g, player, 0)) t->brood = g.identities.pending.body;
    g.identities.pending = {};
    g.identities.reason = {};
}

Tag found(Simulation& g, i16 row, i16 x, i16 y) {
    if (!g.identities.enabled) return {};
    Tag child;
    auto a = ant(g, cell(row, x, y), 1, {}, Form::tile);
    update(g, child.body, a, Cause::birth);
    return child;
}

// recon: RandWorld, AddBlackAnts, AddRedAnts (src/simulation/world_generation.c)
void regenerate(Simulation& g, i16 x, i16 y) {
    if (!g.identities.enabled) return;
    reset(g, player, pillar, Cause::generation);
    Individual world{};
    world.cell = cell(0, x, y);
    emit(g, world, Change::regenerated, Cause::generation, g.identities.patch);
    g.identities.patch = world.cell;
}

void seed(Simulation& g, i16 x, i16 y, Cause cause) {
    if (!g.identities.enabled) return;
    const auto stamp = g.surface.life[x][y];
    Tag t;
    update(g, t.body, ant(g, cell(surface, x, y), stamp, {}, Form::tile), cause);
    g.identities.tiles.push_back({t, stamp});
}

// recon: BuildAntListA (src/simulation/ant_lists.c)
void clear_surface(Simulation& g) {
    if (!g.identities.enabled) return;
    for (auto& t : g.identities.rows[surface]) retire(g, t, Cause::generation);
    truncate(g, surface, 0);
}

// recon: BuildAntListA (src/simulation/ant_lists.c)
// Only witnessed stamps can bind. Occupancy alone never matches an old list owner.
void bind_seed(Simulation& g, i16 index, Cause cause) {
    if (!g.identities.enabled) return;
    const auto& a = g.surface.ants;
    auto& tiles = g.identities.tiles;
    const auto here = cell(surface, a.x[index], a.y[index]);
    auto it = std::find_if(tiles.begin(), tiles.end(), [&](const Tile& t) {
        return t.tag.body.cell == here && t.stamp == a.type[index];
    });
    if (it != tiles.end() && g.identities.reason == Cause::none) {
        prepare(g, it->tag, cause);
        tiles.erase(it);
    }
    overwrite(g, surface, a.x[index], a.y[index]);
    append(g, surface, index, cause);
}

// recon: DoDigInR (src/simulation/red_nest.c)
void transfer_tile(Simulation& g, i16 x, i16 y, i16 type) {
    if (!g.identities.enabled) return;
    auto& t = g.identities.pending;
    if (t.body.id != IndividualId{}) {
        update(g, t.body, ant(g, cell(black, x, y), type, {}, Form::tile), Cause::capacity);
        follow(g, t, Cause::capacity);
        g.identities.tiles.push_back({t, u8(type)});
        t = {};
    }
    g.identities.reason = {};
}

void overwrite(Simulation& g, i16 row, i16 x, i16 y) {
    auto& tiles = g.identities.tiles;
    if (tiles.empty()) return;
    std::erase_if(tiles, [&](Tile& tile) {
        if (tile.tag.body.cell != cell(row, x, y)) return false;
        retire(g, tile.tag, Cause::overwrite);
        return true;
    });
}

// Only tile proxies depend on a Life byte. Match the destination itself,
// including aliased writes and replacement by an identical byte.
void overwrite(Simulation& g, const u8& destination) {
    std::erase_if(g.identities.tiles, [&](Tile& tile) {
        const auto place = tile.tag.body.cell;
        const auto x = i16::wrap(place.x);
        const auto y = i16::wrap(place.y);
        const auto& stamp = place.plane == Plane::surface ? g.surface.life[x][y] : g.black.nest.life[x][y];
        if (&stamp != &destination) return false;
        retire(g, tile.tag, Cause::overwrite);
        return true;
    });
}

// recon: YellowDeath (src/ui/yellow_commands.c)
void replacement(Simulation& g) {
    if (!g.identities.enabled) return;
    g.identities.reason = {};
    auto selected = std::exchange(g.identities.pending, Tag{});
    // Adult replacement copies T but no S. A carried egg has no continuation.
    end(g, selected.brood, Cause::overwrite);
    control(g, selected, Cause::replacement);
}

// recon: LoadGame (src/ui/save_load.c). DOS stores no lineage or carrier links.
void import_world(Simulation& g) {
    if (!g.identities.enabled) return;
    reset(g, player, bird, Cause::load);
    Individual world{};
    world.cell = cell(0, g.yard.patch[0], g.yard.patch[1]);
    emit(g, world, Change::regenerated, Cause::load, g.identities.patch);
    g.identities.patch = world.cell;
    auto row = [&](i16 r, i16 n) {
        for (i16 i = 0; i < n; ++i) refresh(g, r, i, Cause::load);
    };
    row(surface, g.surface.ants.end);
    row(black, g.black.nest.ants.end);
    row(red, g.red.nest.ants.end);
    row(pit, g.creatures.lions.end);
    for (i16 r = spider; r <= bird; ++r) row(r, r == sow ? i16{3} : i16{1});
    control(g, {}, Cause::load);
}

std::vector<Individual> individuals(const Simulation& g) {
    std::vector<Individual> result;
    auto add = [&](const Tag& t) {
        if (t.body.id != IndividualId{}) result.push_back(t.body);
        if (t.brood.id != IndividualId{}) result.push_back(t.brood);
    };
    for (const auto& row : g.identities.rows)
        for (const auto& t : row) add(t);
    for (const auto& tile : g.identities.tiles) add(tile.tag);
    return result;
}

std::vector<Transition> drain(Simulation& g) {
    return std::exchange(g.identities.events, {});
}

}  // namespace simant::identity
