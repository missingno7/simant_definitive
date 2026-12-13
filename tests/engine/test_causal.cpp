#include <algorithm>
#include <cstdlib>
#include <memory>
#include "check.hpp"
#include "simant/persistence.hpp"
#include "simant/surface_ants.hpp"
#include "compare.hpp"
#include "roster.hpp"
#include "policies.hpp"
#include "../../reference/src/session_view.hpp"

using namespace simant;
using namespace simant_test;

namespace {
// Test-only adapter. DOS startup and finish_pass are real reference services.
// The comparison drives DoAntSim directly, without access to Engine internals.
struct Changes {
    bool clock{}, redraw{}, tracking{}, frames{}, dialogs{}, birth{}, expiry{}, plane{};
};
constexpr Changes product_time{true, true, true, true, true, true, true, true};
struct Lane final : Game {
    Changes change;

    Lane(const Game& ready, Rules chosen) : Game(ready) { rules_ = chosen; identity::begin(*this); }

    void install_seeds() {
        sim.seed(schedule.first_sim);
        runtime = RuntimeRng(schedule.first_runtime);
        schedule.first_step = false;
    }

    i32 animal_time(StepTime time) const override {
        if (change.clock) return i32(u32(clocks.iteration) * 9);
        return Game::animal_time(time);
    }
    i32 lesson_time(StepTime time) const override {
        return change.clock ? animal_time(time) : Game::lesson_time(time);
    }
    u32 audio_tick() const override {
        if (change.clock) return u32(clocks.iteration) * 3;
        return Game::audio_tick();
    }
    void on_theme(StepTime t) override {
        if (!change.clock) return Game::on_theme(t);
        rotate_theme(view.last_theme_time, view.last_theme, [&] { return i32(audio_tick()); });
    }
    bool showing_plane(i16 p) const override { return !change.plane && Game::showing_plane(p); }
    void on_track(StepTime t) override { if (!change.tracking) Game::on_track(t); }
    void on_edit(StepTime t) override { if (!change.tracking) Game::on_edit(t); }
    void on_fight(StepInput a, i16 b, i16 c) override { if (!change.frames) Game::on_fight(a, b, c); }
    void on_insanity(StepInput a) override { if (!change.frames) Game::on_insanity(a); }
    void on_predator(StepInput a, i16 c) override { if (!change.dialogs) Game::on_predator(a, c); }
    void on_yellow_notice(StepInput a, i16 p, i16 m) override {
        if (!change.dialogs) Game::on_yellow_notice(a, p, m);
    }
    void on_eating(StepInput a) override { if (!change.dialogs) Game::on_eating(a); }
    void on_picture(StepInput a, i16 p, i16 t, i16 f) override {
        if (!change.dialogs) Game::on_picture(a, p, t, f);
    }
    void on_forced_picture(i16 t) override { if (!change.dialogs) Game::on_forced_picture(t); }
    void death_exposure(StepInput a) override { if (!change.dialogs) Game::death_exposure(a); }
    void birth_delay(StepInput a) override { if (!change.birth) Game::birth_delay(a); }
    void birth_song(StepInput a, bool closing) override { if (!change.birth) Game::birth_song(a, closing); }
    void birth_frame(StepInput a, i32 t) override { if (!change.birth) Game::birth_frame(a, t); }
    void on_result(const EndGameInput* e) override { if (!change.dialogs) Game::on_result(e); }

    bool advance() {
        auto& s = schedule;
        s.deadline = s.clock.mac() + 7;
        auto action = inputs(*this);
        YardInput yard_input{action};
        ++clocks.iteration;
        yard_input.action.time.mac = animal_time(yard_input.action.time);
        do_ant_sim(*this, yard_input);
        if (change.expiry && yard.boy_message && yard_input.action.time.mac > yard.boy_message_count)
            yard.boy_message = 0;
        if (!over) {
            if (!change.redraw) finish_pass(*this);
            else {
                do { s.clock.advance(); } while (s.clock.mac() < *s.deadline);
                s.deadline.reset();
                s.clock.charged = 0;
            }
        }
        return true;
    }
};

// DOS policy on the step clock is a comparison fixture, never an Engine option.
struct Bare : Simulation {
    i32 stamp;
    i16 theme;

    Bare(i16 kind, EngineSeeds seeds, const Game& ready) {
        identity::begin(*this);
        sine = ready.sine;
        trail_neighbours = ready.trail_neighbours;
        seed_runtime(*this, seeds.generation, seeds.generation);
        generate_game(*this, kind);
        sim.seed(seeds.simulation);
        runtime = RuntimeRng(seeds.runtime);
    }
    u32 audio_tick() const override { return u32(clocks.iteration) * 3; }
    i32 animal_time(StepTime) const override { return i32(audio_tick() * 3); }
    i32 lesson_time(StepTime t) const override { return animal_time(t); }
    void on_theme(StepTime) override {
        rotate_theme(stamp, theme, [&] { return i32(audio_tick()); });
    }
    void step() {
        ++clocks.iteration;
        YardInput in{};
        in.action.modifiers = u8{0};
        in.action.time.mac = animal_time({});
        do_ant_sim(*this, in);
        if (yard.boy_message && animal_time({}) > yard.boy_message_count) yard.boy_message = 0;
    }
};

struct Trial {
    Rules rules{};
    Changes changes{};
    bool bare{}, bridge{}, intervention{}, first_draw{};
};

struct Run {
    const Game& ready;
    const Array<i16, 64>& sine;
    i16 type;
    EngineSeeds seeds;
    unsigned limit;

    // First unequal step, including the semantic command issued just before it.
    // The pair is generated independently. No state/draw is copied across lanes.
    unsigned compare(const char* label, Trial t = {}) const {
        const auto& [rules, changes, bare, bridge, intervention, first_draw] = t;
        const bool product = bridge && !bare;
        auto left = std::make_unique<Lane>(ready, bridge ? rules : Rules{});
        auto& a = *left;
        start_session(a, type, seeds);
        if (bridge) a.change = product_time;

        // The DOS pass installs a new R object on first admission. Install
        // the same inputs before attaching both observers. Check the first
        // pass against untouched DOS startup as well, including its reseed.
        std::unique_ptr<Game> pristine;
        if (!bridge && !intervention && !first_draw) pristine = std::make_unique<Game>(a);
        a.install_seeds();
        std::unique_ptr<Lane> lane;
        std::unique_ptr<Bare> plain;
        std::unique_ptr<Engine> engine;
        if (product) {
            engine = std::make_unique<Engine>(type, seeds, sine);
            engine->simulation().trail_neighbours = ready.trail_neighbours;
        } else if (bare) plain = std::make_unique<Bare>(type, seeds, ready);
        else {
            lane = std::make_unique<Lane>(ready, rules);
            start_session(*lane, type, seeds);
            lane->install_seeds();
            lane->change = changes;
        }
        Simulation& other = engine ? engine->simulation() : plain ? static_cast<Simulation&>(*plain) : *lane;
        Roster left_ids, right_ids;
        Trace x, y;
        x.attach(a);
        y.attach(other);
        auto different = [&](unsigned n) {
            left_ids.check(a);
            right_ids.check(other);
            if (first_draw && std::equal(x.draws.begin(), x.draws.end(), y.draws.begin(), y.draws.end(), same))
                return false;
            if (engine) {
                const auto hash = detail::continuation_hash(a, a.view.last_theme_time, a.view.last_theme, {});
                if (engine->state_hash() != hash) {
                    std::cerr << "product continuation differs at step " << n << '\n';
                    CHECK(false);
                }
            }
            Difference diff;
            if (lane) {
                diff.field("theme_time", a.view.last_theme_time, lane->view.last_theme_time);
                diff.field("theme", a.view.last_theme, lane->view.last_theme);
            } else if (plain) {
                diff.field("theme_time", a.view.last_theme_time, plain->stamp);
                diff.field("theme", a.view.last_theme, plain->theme);
            }
            return divergence(label, n, a, other, diff, x, y, intervention);
        };
        if (different(0)) return 0;
        for (unsigned n = 0; n < limit && !a.over; ++n) {
            play(static_cast<Game&>(a), n);
            if (lane) play(static_cast<Game&>(*lane), n);
            else play(other, n);
            if (bridge) CHECK(a.advance());
            else {
                CHECK(begin_pass(a));
                if (!a.over) finish_pass(a);
            }
            if (pristine && !n) {
                Roster first_pass;
                first_pass.check(*pristine);
                play(*pristine, n);
                CHECK(begin_pass(*pristine));
                if (!pristine->over) finish_pass(*pristine);
                first_pass.check(*pristine);
                Difference diff;
                diff.compare<Simulation>(*pristine, a);
                CHECK(!diff);
            }
            if (engine) CHECK(engine->step());
            else if (plain) plain->step();
            else CHECK(lane->advance());
            if (different(n + 1)) {
                std::cout << "  T " << a.schedule.clock.tick.raw() << " cat " << a.yard.cat_delay.raw()
                          << '/' << other.yard.cat_delay.raw() << " bark " << a.yard.dog_bark_delay.raw()
                          << '/' << other.yard.dog_bark_delay.raw() << " player " << a.player.plane.raw()
                          << ':' << a.player.x.raw() << ',' << a.player.y.raw() << " swarms "
                          << a.black.swarm_delay.raw() << '/' << other.black.swarm_delay.raw() << std::endl;
                return n + 1;
            }
            a.audio.clear();
            other.audio.clear();
            x.draws.clear();
            y.draws.clear();
            x.s = x.r = y.s = y.r = 0;
        }
        return limit + 1;
    }
};

void inspect(const Run& run) {
    std::cout << "seed " << run.seeds.generation.raw() << " type " << run.type.raw() << std::endl;
    CHECK(run.compare("anchor") > run.limit);
    CHECK(run.compare("baseline", {.bare=true}) == 1);
    CHECK(run.compare("clock", {.changes={.clock=true}}) == 1);
    run.compare("redraw", {.changes={.redraw=true}});
    CHECK(run.compare("tracking", {.changes={.tracking=true}}) <= run.limit);
    run.compare("frames", {.changes={.frames=true}});
    CHECK(run.compare("dialogs", {.changes={.dialogs=true}}) <= run.limit);
    if (run.type == game_type::full)
        CHECK(run.compare("birth", {.changes={.birth=true}}) <= run.limit);
    run.compare("plane", {.changes={.plane=true}});
    run.compare("first draw baseline", {.bare=true, .first_draw=true});
    run.compare("first draw clock", {.changes={.clock=true}, .first_draw=true});
    CHECK(run.compare("first draw queen", {.rules={.automatic_queens=true},
                                           .intervention=true, .first_draw=true}) == 1);
    CHECK(run.compare("expiry", {.changes={.expiry=true}}) <= run.limit);
    CHECK(run.compare("bridge", {.bare=true, .bridge=true}) > run.limit);
    const auto product = Engine(run.type, run.seeds, run.sine).simulation().rules();
    CHECK(run.compare("product", {.rules=product, .bridge=true}) > run.limit);
    for (const auto& policy : policies) {
        Rules single;
        single.*policy.member = true;
        auto n = run.compare(policy.name, {.rules=single, .intervention=true});
        if (policy.member == &Rules::automatic_queens) CHECK(n == 0);
        if (policy.member == &Rules::always_try_meow || policy.member == &Rules::emit_bark_request)
            CHECK(n > 0 && n <= run.limit);
    }
}
void admission(const Run& run) {
    auto game = std::make_unique<Game>(run.ready);
    auto& g = *game;
    identity::begin(g);
    start_session(g, run.type, run.seeds);
    Engine engine(run.type, run.seeds, run.sine);
    auto& e = engine.simulation();
    Roster dos_ids, product_ids;
    dos_ids.check(g);
    product_ids.check(e);
    set_queen_mode(e, 0); // Keep the first yard visit identical for the pause test.
    CHECK(g.schedule.first_step && e.sim.state() == run.seeds.simulation);
    CHECK(e.runtime.state() == run.seeds.runtime);
    // An idle DOS pass advances iteration even before admission. No first
    // step seeds, world cycle, or bird opportunity are spent in that pass.
    pause_game(g, 1);
    pause_game(e, 1);
    const auto tick = g.schedule.clock.tick;
    CHECK(!begin_pass(g));
    finish_pass(g);
    CHECK(!engine.step());
    CHECK(g.schedule.clock.tick > tick && g.schedule.first_step);
    CHECK(g.clocks.iteration == 1 && !e.clocks.iteration);
    CHECK(!g.clocks.game_time && !e.clocks.game_time);
    pause_game(g, 0);
    pause_game(e, 0);
    CHECK(begin_pass(g) && engine.step());
    dos_ids.check(g);
    product_ids.check(e);
    CHECK(g.yard.bird_delay == 22 && e.yard.bird_delay == 21);
    CHECK(g.yard.cat_delay == i32(tick + 1) * 3 + 200 && e.yard.cat_delay == 209);
    CHECK(g.sim == e.sim && g.runtime == e.runtime);
}

// SaveGame:170-229, DoPreLoadInits:573-580 and LoadGame:113-162.
// Loading identical columns does not identify any body from the previous world.
void unpaired_load(const Game& ready) {
    auto g = std::make_unique<Lane>(ready, Rules{});
    start_session(*g, game_type::quick, {123, 12345, 424242});
    Roster roster;
    roster.check(*g);
    const auto old = roster.live;
    const auto bytes = save(*g);
    load(*g, bytes);
    const auto& events = g->identities.events;
    CHECK(std::ranges::count(events, Change::regenerated, &Transition::change) == 1);
    for (const auto& event : events) CHECK(event.cause == Cause::load);
    roster.check(*g);
    for (auto id : old) CHECK(!roster.live.contains(id));
}

void witnesses(const Game& ready, const Array<i16, 64>& sine) {
    // Reproducers from the generated corpus. No expected state, trajectory
    // or draw result is taken from a previous run.
    auto witness = [&](i16 type, u32 seed, const char* name, Trial t) {
        const Run run{ready, sine, type, {seed, u16(seed), seed}, 4096};
        const auto n = run.compare(name, t);
        CHECK(n > 0 && n <= run.limit);
        return n;
    };
    witness(game_type::full, 3859429410u, "palps", {.changes={.redraw=true}});
    const auto fight = witness(game_type::full, 4203543429u, "fight",
                               {.rules={.omit_fight_frames=true}, .intervention=true});
    CHECK(fight == witness(game_type::full, 4203543429u, "fight hook", {.changes={.frames=true}}));
    const auto insane = witness(game_type::quick, 3950853277u, "insanity",
                                {.rules={.omit_insanity_frames=true}, .intervention=true});
    CHECK(insane == witness(game_type::quick, 3950853277u, "insanity hook", {.changes={.frames=true}}));
}

}  // namespace

int main(int argc, char** argv) {
    const auto* assets = std::getenv("SIMANT_ASSETS");
    if (!assets) return 77;
    Game ready;
    resources::prepare_session(ready, assets);
    Array<i16, 64> sine;
    for (std::size_t i = 0; i < sine.size(); ++i) sine[i] = ready.sine[i].value();
    unpaired_load(ready);
    witnesses(ready, sine);
    const bool survey = argc == 2 && std::string_view(argv[1]) == "--survey";
    const bool isolate = argc == 2 && std::string_view(argv[1]) == "--isolate";
    if (argc != 1 && !survey && !isolate) return 2;
    const unsigned games = survey || isolate ? 200 : 1;
    for (unsigned i = 1; i <= games; ++i) {
        const u32 seed = u32::wrap(2654435761u * i);
        for (i16 type : {game_type::quick, game_type::full}) {
            const Run run{ready, sine, type, {seed, u16(seed), seed}, 4096};
            if (isolate) {
                std::cout << "seed " << seed.raw() << " type " << type.raw() << std::endl;
                for (const auto& policy : policies) {
                    Rules single;
                    single.*policy.member = true;
                    run.compare(policy.name, {.rules=single, .intervention=true});
                }
                continue;
            }
            if (!survey) {
                admission(run);
                inspect(run);
                continue;
            }
            std::cout << "seed " << seed.raw() << " type " << type.raw() << std::endl;
            CHECK(run.compare("anchor") > run.limit);
            CHECK(run.compare("bridge", {.bare=true, .bridge=true}) > run.limit);
            const auto product = Engine(type, run.seeds, sine).simulation().rules();
            CHECK(run.compare("product", {.rules=product, .bridge=true}) > run.limit);
            const auto first = run.compare("first draw baseline", {.bare=true, .first_draw=true});
            const auto clock = run.compare("first draw clock", {.changes={.clock=true}, .first_draw=true});
            const auto redraw = run.compare("redraw", {.changes={.redraw=true}});
            const auto frames = run.compare("frames", {.changes={.frames=true}});
            CHECK(first == std::min({clock, redraw, frames}));
        }
    }
    return result();
}
