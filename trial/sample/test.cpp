#include "output.hpp"
#include "world.hpp"
#include <algorithm>
#include <iostream>

using namespace trial;
using namespace simant;

namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

// Replay the input timeline using a minimal world hit target. The other
// controls are local to the candidate and must have no simulation effect.
Session through_input(Moment m) {
    Session s;
    const auto plan = script(m, shots[0]);
    require(plan.strings.long_text == (m == Moment::long_text), "Wrong locale");
    for (const auto& action : plan.actions) {
        if (auto run = std::get_if<RunTo>(&action)) s.run_to(run->step);
        auto mouse = std::get_if<Mouse>(&action);
        if (!mouse || mouse->region != Region::worker || mouse->event != Pointer::release) continue;
        const auto a = worker(s);
        Hit hit;
        for (auto d : shots) {
            const auto view = camera(s, d.width, d.height, d.scale);
            hit = pick(s, view, 1, project(view, a.cell));
            require(hit.cell == a.cell && hit.individual == a.id, "Worker obscured");
        }
        s.pin(hit.individual.value());
    }
    return s;
}

std::uint64_t hash(const Session& s) {
    auto h = s.engine().state_hash();
    const auto view = camera(s, 640, 360, 100);
    std::vector<std::uint8_t> pixels(view.width*view.height*4);
    render(s, view, shot_fraction, pixels);
    for (auto byte : pixels) h = (h ^ byte)*1099511628211ULL;
    return h;
}

void check(Moment m) {
    const auto a = at(m), b = through_input(m);
    const auto digest = hash(a);
    require(digest == hash(b), "Different replay hashes");
    require(a.step() == step_of(m) && a.step() == a.engine().state().step, "Wrong step");
    require(std::ranges::equal(a.transitions(), b.transitions()), "Different transitions");
    require(bool(a.pinned()) == (m != Moment::start) && bool(a.pinned()) == bool(b.pinned()), "Wrong selection");
    std::cout << name(m) << " " << digest << '\n';
    if (!a.pinned()) return;
    const auto& p = *a.pinned();
    const auto& q = *b.pinned();
    require(p.last == q.last && p.gone == q.gone && p.cause == q.cause &&
            p.death == q.death && p.recent == q.recent && p.recent.size() == 8, "Pin mismatch");
    require(p.last.colony == Side::black && p.last.caste == Caste::worker, "Wrong worker");
    require(a.history().size() > 32 && a.history().size() == b.history().size(), "Missing history");
    for (std::size_t i = 0; i < a.history().size(); ++i)
        for (auto key : series)
            require(value(a.history()[i], key) == value(b.history()[i], key), "History mismatch");
    if (m == Moment::gone) {
        require(p.gone && p.recent.back().change == Change::removed &&
                p.cause == p.recent.back().cause && p.cause == Cause::combat &&
                !a.engine().individual(p.last.id), "Missing death");
        return;
    }
    require(!p.gone && a.engine().individual(p.last.id) == p.last, "Lost live body");
    require(a.engine().can(Attack{p.last.id}) == Admission::ineligible_individual, "Expected refusal");
    const auto view = camera(a, 801, 451, 125);
    auto move = std::ranges::find_if(a.transitions(), [&](const Transition& t) {
        return t.subject == p.last.id && t.change == Change::moved;
    });
    require(move != a.transitions().end() && move->from != move->to, "Stationary worker");
    const auto from = project(view, move->from), to = project(view, move->to);
    require(pick(a, view, 0, from).individual == p.last.id &&
            pick(a, view, 1, to).individual == p.last.id &&
            pick(a, view, .5, {(from.x+to.x)/2, (from.y+to.y)/2}).individual == p.last.id,
            "Interpolation mismatch");
}
} // namespace

int main() try {
    for (auto m : moments) check(m);
    for (int i = 0; i <= int(Admission::requires_experiment); ++i) {
        const auto key = Admission(i);
        require(!Strings{}(key).empty() && Strings{}(key) != Strings{true}(key), "Missing admission");
    }
    auto s = at(Moment::pinned);
    const auto id = s.pinned()->last.id;
    const auto before = hash(s);
    require(s.apply(Attack{id}) == Admission::ineligible_individual && hash(s) == before,
            "Refused order affected the session");
    bool entered_nest = false;
    std::vector<std::uint8_t> pixels(321*201*4);
    for (int i = 0; i < frame_count; ++i) {
        if (i % frames_per_step == 0) s.advance();
        const auto view = camera(s, 321, 201, 125);
        entered_nest |= view.plane == Plane::black_nest;
        const double f = (i % frames_per_step + 1.) / frames_per_step;
        render(s, view, f, pixels);
        if (f == 1) {
            const auto cell = s.pinned()->last.cell;
            require(pick(s, view, f, project(view, cell)).individual == id, "Benchmark lost its subject");
        }
    }
    require(entered_nest && !s.pinned()->gone, "Missing live nest crossing");
    s.run_to(step_of(Moment::gone));
    const auto last = s.pinned()->last;
    s.advance();
    require(s.pinned()->gone && s.pinned()->last == last, "Removal did not persist");
    s.unpin();
    require(!s.pinned(), "Unpin failed");
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
