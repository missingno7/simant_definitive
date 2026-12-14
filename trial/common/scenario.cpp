#include "scenario.hpp"
#include <simant/decode_content.hpp>
#include <cstdlib>

namespace trial {
using namespace simant;

namespace {
SineTable sine() {
    const auto* path = std::getenv("SIMANT_ASSETS");
    if (!path || !*path) throw std::runtime_error("Set SIMANT_ASSETS to the directory containing SHARED.DAT and SHARED.NDX");
    return resources::decode_sine(resources::read_database(path, "SHARED"));
}

void track(Pin& pin, const Transition& t) {
    if (pin.recent.size() == 8) pin.recent.erase(pin.recent.begin());
    pin.recent.push_back(t);
    if (t.change == Change::removed) {
        pin.gone = true;
        pin.cause = t.cause;
        return;
    }
    // A final turn, load change or move can precede removal in the same step.
    const bool controlled = t.change == Change::took_control ||
        (pin.last.controlled && t.change != Change::released_control);
    pin.last = {t.subject, t.kind, t.colony, t.caste, t.to, t.direction, t.load,
                t.activity, t.form, t.carrier, controlled, t.brood_phase};
}
} // namespace

Session::Session() : game_(GameType::quick, {2, 12345, 305419896}, sine()) {
    drain();
}

void Session::drain() {
    auto next = game_.take_transitions();
    const auto events = game_.take_events();
    game_.take_audio();
    if (pin_ && !pin_->gone) {
        auto& p = *pin_;
        for (const auto& t : next)
            if (t.subject == p.last.id) track(p, t);
        for (const auto& e : events)
            if (e.subject == p.last.id)
                if (auto death = std::get_if<Death>(&e.data)) p.death = death->cause;
        if (!p.gone) p.last = game_.individual(p.last.id).value();
    }
    if (changes_.empty()) changes_ = std::move(next);
    else changes_.insert(changes_.end(), next.begin(), next.end());
    history_ = game_.statistics().history;
}

void Session::pin(IndividualId id) {
    auto live = game_.individual(id);
    if (!live) throw std::invalid_argument("Cannot pin a missing individual");
    pin_.emplace();
    pin_->last = *live;
}

Admission Session::apply(const Command& command) {
    const auto result = game_.apply(command);
    if (result == Admission::allowed) {
        if (std::holds_alternative<NewGame>(command)) {
            unpin();
            changes_.clear();
            step_ = 0;
        }
        drain();
    }
    return result;
}

void Session::advance() {
    changes_.clear();
    // Alternate nest destinations when the player is free, as in the soak script.
    if (step_ % 128 == 0 && !game_.state().player.destination) {
        Walk order{{Plane::black_nest, 32, step_ % 256 ? 6 : 10}};
        if (game_.can(order) == Admission::allowed && game_.apply(order) != Admission::allowed)
            throw std::logic_error("Walk admission changed");
    }
    if (!game_.step()) throw std::runtime_error("Trial step interrupted or game stopped");
    ++step_;
    drain();
}

void Session::run_to(std::uint32_t target) {
    if (target < step_) throw std::invalid_argument("Cannot rewind a session");
    while (step_ < target) advance();
}

Individual worker(const Session& session) {
    if (session.step() != selection_step) throw std::logic_error("Wrong worker selection step");
    std::optional<Individual> selected;
    for (const auto& a : session.engine().individuals())
        if (a.kind == Species::ant && a.colony == Side::black && a.caste == Caste::worker &&
            !a.controlled && a.cell.plane == Plane::surface && (!selected || a.id > selected->id))
            selected = a;
    if (!selected) throw std::runtime_error("No eligible surface worker");
    return *selected;
}

std::string_view name(Moment m) {
    switch (m) {
    case Moment::start: return "start";
    case Moment::pinned: return "pinned";
    case Moment::refused: return "refused";
    case Moment::gone: return "gone";
    case Moment::long_text: return "long";
    case Moment::focus: return "focus";
    }
    throw std::invalid_argument("Unknown trial moment");
}

std::uint32_t step_of(Moment m) {
    switch (m) {
    case Moment::start: return 0;
    case Moment::pinned:
    case Moment::long_text:
    case Moment::focus: return 3950;
    case Moment::refused: return 3960;
    case Moment::gone: return 4119;
    }
    throw std::invalid_argument("Unknown trial moment");
}

Session at(Moment m) {
    Session session;
    if (m != Moment::start) {
        session.run_to(selection_step);
        session.pin(worker(session).id);
        session.run_to(step_of(m));
    }
    return session;
}
} // namespace trial
