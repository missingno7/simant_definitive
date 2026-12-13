#pragma once

#include <unordered_set>
#include "simant/simulation.hpp"

#ifdef SIMANT_TEST_VISITS
#include <iostream>
#include "../../engine/src/state_fields.hpp"
namespace simant::identity {
void visit(i16 row, i16 index) { std::cout << row.raw() << '.' << index.raw() << ' '; }
}
#endif

namespace simant_test {

// The previous set is advanced solely by the event stream. Independently
// walk the actual columns, including obscured records and excluding holes.
struct Roster {
    std::unordered_set<simant::IndividualId> live;
    std::uint64_t last{};
    void check(simant::Simulation& g) {
        using namespace simant;
#ifdef SIMANT_TEST_VISITS
        // Hash an isolated copy without the additional table. The usual
        // continuation hash and all the original anchor checks stay intact.
        Simulation copy(g);
        copy.identities = {};
        std::cout << "state " << detail::continuation_hash(copy, {}, {}, {}) << '\n';
#ifdef SIMANT_TEST_NO_IDENTITIES
        if (g.identities.enabled || !g.identities.events.empty()) throw Fault("tracker still active");
        if (!g.identities.enabled) return;  // always; spelled so MSVC does not report the rest unreachable
#endif
#endif
        for (const auto& event : g.identities.events) {
            if (event.change == Change::regenerated) continue;
            const auto id = event.subject;
            if (event.change == Change::created) {
                if (static_cast<std::uint64_t>(id) <= last || !live.insert(id).second)
                    throw Fault("identity reused");
                last = static_cast<std::uint64_t>(id);
            } else if (event.change == Change::removed) {
                if (live.erase(id) != 1) throw Fault("removal without owner");
            } else if (!live.contains(id)) throw Fault("event without owner");
        }
        g.identities.events.clear();
        const auto& ids = g.identities;
        if (!ids.enabled || ids.reason != Cause::none) throw Fault("incomplete identity operation");
        auto columns = [&](const auto& a, i16 row) {
            const auto& tags = ids.rows[row];
            if (tags.size() != static_cast<std::size_t>(a.end.raw())) throw Fault("wrong extent");
            for (i16 i = 0; i < a.end; ++i) {
                const auto& t = tags[static_cast<std::size_t>(i.raw())];
                const bool owns = a.type[i] && (a.type[i] & 0x78) != 0x68;
                if (owns != (t.body.id != IndividualId{})) throw Fault("slot ownership");
                if (owns && (t.body.cell.x != a.x[i].raw() || t.body.cell.y != a.y[i].raw() ||
                             static_cast<int>(t.body.cell.plane) != row.raw()))
                    throw Fault("owner at wrong cell");
                if (t.brood.id != IndividualId{} && (!owns || t.brood.carrier != t.body.id ||
                    t.brood.cell != t.body.cell)) throw Fault("detached cargo");
            }
        };
        columns(g.surface.ants, identity::surface);
        columns(g.black.nest.ants, identity::black);
        columns(g.red.nest.ants, identity::red);
        auto count = [&](i16 row, int expected) {
            int n = 0;
            for (const auto& t : ids.rows[row]) if (t.body.id != IndividualId{}) ++n;
            if (n != expected) throw Fault("wrong creature count");
        };
        count(identity::pit, g.creatures.lions.end.raw());
        count(identity::spider, g.creatures.spider.enabled != 0);
        count(identity::pillar, g.creatures.pillar_state != 0);
        count(identity::sow, 3);
        count(identity::boy, 1);
        count(identity::dog, 1);
        count(identity::cat, g.yard.cat_on != 0);
        count(identity::bird, g.yard.bird_on != 0);
        if (!g.over) count(identity::player, g.player.mode == 0);
        std::unordered_set<IndividualId> seen;
        int controlled = 0;
        for (const auto& a : identity::individuals(g)) {
            if (!seen.insert(a.id).second) throw Fault("duplicate owner");
            if (a.controlled) ++controlled;
        }
        if (controlled > 1 || (!g.over && controlled != (g.player.mode == 0 ||
            (g.player.mode == 1 && g.creatures.spider.enabled)))) throw Fault("wrong control");
        if (seen != live) throw Fault("missing lifecycle event");
    }
};

}  // namespace simant_test
