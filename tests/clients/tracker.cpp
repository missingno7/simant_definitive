#include <simant/engine.hpp>
#include <iostream>
#include <stdexcept>
#include <unordered_map>

using namespace simant;

void run(const SineTable& sine) {
    Engine game(GameType::quick, {15, 12345, 305419896}, sine);
    const auto pin = game.state().player.body;
    const auto origin = game.individual(pin).value().cell;
    struct History {
        std::vector<Transition> changes;
        std::vector<Event> events;
    };
    std::unordered_map<IndividualId, History> history;
    std::unordered_map<IndividualId, Individual> live;
    IndividualId retired{};
    int births = 0, deaths = 0, fights = 0, crossings = 0, carried = 0, lost = 0;
    int away = 0, gone = 0, phases = 0;
    for (unsigned n = 0; n <= 512; ++n) {
        for (const auto& t : game.take_transitions()) {
            if (t.change == Change::regenerated) continue;
            const auto id = t.subject;
            auto& past = history[id].changes;
            if (t.change == Change::created) {
                if (!past.empty() || !live.try_emplace(id).second)
                    throw std::runtime_error("ID reused");
            }
            past.push_back(t);
            auto& a = live.at(id);
            if (t.change == Change::removed) {
                if (a.cell != t.from) throw std::runtime_error("Lost individual at wrong place");
                if (id == retired) ++lost;
                live.erase(id);
                continue;
            }
            if (t.change == Change::moved || t.change == Change::relocated || t.change == Change::changed_plane) {
                if (a.cell != t.from) throw std::runtime_error("Broken track");
                crossings += t.change == Change::changed_plane;
            }
            carried += t.form == Form::carried && t.carrier != IndividualId{};
            phases += a.brood_phase && t.brood_phase && a.brood_phase != t.brood_phase;
            const bool controlled = t.change == Change::took_control ||
                                    (a.controlled && t.change != Change::released_control);
            a = {id, t.kind, t.colony, t.caste, t.to, t.direction, t.load, t.activity,
                 t.form, t.carrier, controlled, t.brood_phase};
        }
        for (const auto& event : game.take_events()) {
            if (event.subject != IndividualId{}) history.at(event.subject).events.push_back(event);
            if (auto* fight = std::get_if<Fight>(&event.data)) {
                ++fights;
                if (fight->opponent && fight->opponent->id != IndividualId{})
                    history.at(fight->opponent->id).events.push_back(event);
            }
            births += std::holds_alternative<Birth>(event.data);
            deaths += std::holds_alternative<Death>(event.data);
        }
        game.take_audio();
        const auto pinned = game.individual(pin);
        if (pinned.has_value() != live.contains(pin) || (pinned && *pinned != live.at(pin)))
            throw std::runtime_error("Pinned inspector disagrees with timeline");
        if (!pinned) ++gone;
        else if (pinned->cell != origin) ++away; // inspector watches a single cell
        if (n == 512) break;
        if (!n) {
            for (const auto& a : game.individuals()) {
                if (a.colony == Side::red && game.can(Attack{a.id}) == Admission::allowed) {
                    if (game.apply(Attack{a.id}) != Admission::allowed)
                        throw std::runtime_error("Attack refused");
                    break;
                }
            }
        }
        if (n == 480) {
            // Converting to the editor ends the replacement's identity without a death.
            retired = game.state().player.body;
            if (retired == pin || game.apply(EnterExperiment{}) != Admission::allowed)
                throw std::runtime_error("Cannot test retiring the replacement");
        }
        if (!game.step()) throw std::runtime_error("Tracker step interrupted");
    }
    const auto roster = game.individuals();
    if (roster.size() != live.size()) throw std::runtime_error("Wrong population");
    for (const auto& a : roster) {
        if (live.at(a.id) != a) throw std::runtime_error("Tracked individual differs");
        live.erase(a.id);
    }
    std::cout << history.size() << " histories, births " << births << ", deaths " << deaths
              << ", fights " << fights << ", crossings " << crossings << ", carried " << carried
              << ", lost " << lost << ", away " << away << ", gone " << gone
              << ", phases " << phases << std::endl;
    if (!births || !deaths || !fights || !crossings || !carried || lost != 1 || !away || !gone || !phases)
        throw std::runtime_error("Incomplete tracking coverage");
}
