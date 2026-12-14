#include "check.hpp"
#include "simant/surface_ants.hpp"
#include "simant/experiment.hpp"
#include "simant/observations.hpp"
#include "simant/orders.hpp"
#include "simant/world_generation.hpp"

using namespace simant;

namespace {
struct Counts {
    int meals{}, fights{}, deaths{}, births{}, outcomes{};
};

void issue_order(Simulation& g, const Counts& seen) {
    // Ask a nestmate for food, then challenge red soldiers. After the first
    // death, attack any available enemy in the red nest.
    const auto& ants = seen.meals ? g.red.nest.ants : g.black.nest.ants;
    const i16 plane = seen.meals ? i16{3} : i16{2};
    for (i16 i = 0; i < ants.end; ++i) {
        const i16 x = ants.x[i], y = ants.y[i];
        const auto goal = tile_action(g, plane, x, y);
        if (seen.meals && !seen.deaths && (goal.life & 0x78) != 0x30) continue;
        if (goal.command == (seen.meals ? i16{3} : i16{4}) && goal.target >= 0) {
            order_player(g, plane, x, y, true);
            return;
        }
    }
}

void generate(Simulation& g, i16 type) {
    // Controlled table input as in test_world_generation.
    for (i16 i = 0; i < 64; ++i) g.sine[i] = i * 512;
    g.runtime = RuntimeRng(424242);
    generate_game(g, type);
}

void ordinary_steps() {
    Simulation g;
    generate(g, game_type::quick);
    const auto initial = g.sim;
    for (i16 i = 1; i <= 128; ++i) {
        g.clocks.iteration = i;
        StepInput input{};
        input.mac = i * 9;
        do_ant_sim(g, input);
        CHECK(g.clocks.game_time == i);
    }
    CHECK(g.sim != initial);
    CHECK(g.history.count > 0);
}

void quick_game() {
    Simulation g;
    Counts seen;
    identity::begin(g);
    generate(g, game_type::quick);
    CHECK(g.black.queens && g.red.queens);
    const auto initial = g.sim;
    for (i32 i = 1; i <= 10000 && !g.over; ++i) {
        if (!g.player.move) issue_order(g, seen);
        g.clocks.iteration = i;
        StepInput input{};
        input.mac = i * 9;
        do_ant_sim(g, input);
        for (const auto& event : g.events) {
            if (std::holds_alternative<Meal>(event.data)) ++seen.meals;
            if (std::holds_alternative<Death>(event.data)) ++seen.deaths;
            if (std::holds_alternative<Birth>(event.data) && !std::get<Birth>(event.data).founded_nest) ++seen.births;
            if (std::holds_alternative<Result>(event.data)) ++seen.outcomes;
        }
        g.events.clear();
        // Observe an actual loss by the controlled body in combat.
        for (const auto& event : identity::drain(g))
            if (event.change == Change::released_control && event.cause == Cause::combat) ++seen.fights;
        CHECK(g.clocks.game_time == i);
    }
    CHECK(seen.meals && seen.fights && seen.deaths && seen.births);
    CHECK(g.over && seen.outcomes == 1);
    CHECK(g.sim != initial);
    CHECK(g.history.count > 0);
    const auto before = g.sim;
    const auto runtime = g.runtime;
    const auto audio = g.audio.size();
    CHECK(colony_status(g, Side::black).adults == g.black.adults);
    CHECK(overview(g)[g.yard.patch[0]][g.yard.patch[1]].current);
    CHECK(g.sim == before && g.runtime == runtime && g.audio.size() == audio);
}

void commands() {
    Simulation g;
    generate(g, game_type::quick);
    CHECK(mating_flight(g) == 15);
    set_preset(g, AllocationKind::caste, 1);
    auto shares = g.controls.caste.levels;
    const auto details = allocation_details(g, AllocationKind::caste);
    CHECK(details.presets[1] == shares && details.counts[0] == g.black.castes[3] + g.black.castes[4]);
    set_weights(g, AllocationKind::behavior, shares);
    CHECK(g.controls.activity.levels == shares);
    set_automatic(g, AllocationKind::behavior, 1);
    CHECK(g.controls.activity.automatic);

    experiment::enter(g);
    experiment::set_tool(g, 5);
    experiment::set_subtype(g, 5, 4);
    const auto alarm = cell_state(g, 1, 120, 60).alarm;
    experiment::process(g, 1, 120, 60, {}, false);
    CHECK(cell_state(g, 1, 120, 60).alarm > alarm);
    experiment::leave(g, 2);
    CHECK(g.type == game_type::quick);

    generate(g, game_type::tutorial);
    give_lesson(g, 8, {});
    CHECK(!lesson_done(g, 8, {}));
    record_lesson_action(g);
    CHECK(lesson_done(g, 8, {}));
    give_lesson(g, 14, {});
    CHECK(g.player.wants_food);

    generate(g, game_type::full);
    set_queen_mode(g, 1);
    special_command(g, SpecialAction::black_queen_stock, 0, {});
    const auto stock = g.black.stored_queens;
    const i16 x = g.yard.patch[0] - 1, y = g.yard.patch[1];
    CHECK(place_queen(g, x, y));
    CHECK(!g.controls.lay_down_queen && g.black.stored_queens == stock - 1);
    CHECK(overview(g)[x][y].selected);
    CHECK(place_queen(g, x, y + 1));
    StepInput yard{};
    do_sim_yard(g, yard); // Advance to the first colony census before transfer.
    begin_relocation(g);
    CHECK(relocate(g, g.yard.patch[0], y) != 0);
    CHECK(!relocate(g, x, y));
    CHECK(overview(g)[x][y].current);
}

}  // namespace

int main() {
    ordinary_steps();
    quick_game();
    commands();
    return simant_test::result();
}
