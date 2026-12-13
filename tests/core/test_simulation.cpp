#include "check.hpp"
#include "simant/surface_ants.hpp"
#include "simant/experiment.hpp"
#include "simant/observations.hpp"
#include "simant/orders.hpp"
#include "simant/world_generation.hpp"

using namespace simant;

namespace {
// No presentation, waits or choices. Observe the actual operation boundaries
// without writing game state or supplying any combat or replacement outcome.
struct QuickGame final : Simulation {
    int meals{}, fights{}, deaths{}, births{}, outcomes{};
    void on_eating(StepInput) override { ++meals; }
    void on_fight(StepInput, i16, i16 cause) override { if (!cause) ++fights; }
    void death_exposure(StepInput) override { ++deaths; }
    void on_yellow_notice(StepInput, i16, i16 mode) override { if (mode == 1) ++births; }
    void on_result(const EndGameInput*) override { ++outcomes; }
};

void issue_order(QuickGame& g) {
    // Ask a nestmate for food, then challenge red soldiers. After the first
    // death, attack any available enemy in the red nest.
    const auto& ants = g.meals ? g.red.nest.ants : g.black.nest.ants;
    const i16 plane = g.meals ? i16{3} : i16{2};
    for (i16 i = 0; i < ants.end; ++i) {
        const i16 x = ants.x[i], y = ants.y[i];
        const auto goal = tile_action(g, plane, x, y);
        if (g.meals && !g.deaths && (goal.life & 0x78) != 0x30) continue;
        if (goal.command == (g.meals ? i16{3} : i16{4}) && goal.target >= 0) {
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
        YardInput input{};
        input.action.time.mac = i * 9;
        do_ant_sim(g, input);
        CHECK(g.clocks.game_time == i);
    }
    CHECK(g.sim != initial);
    CHECK(g.history.count > 0);
}

void quick_game() {
    QuickGame g;
    generate(g, game_type::quick);
    CHECK(g.black.queens && g.red.queens);
    const auto initial = g.sim;
    for (i32 i = 1; i <= 10000 && !g.over; ++i) {
        if (!g.player.move) issue_order(g);
        g.clocks.iteration = i;
        YardInput input{};
        input.action.time.mac = i * 9;
        input.action.modifiers = u8{0};
        do_ant_sim(g, input);
        CHECK(g.clocks.game_time == i);
    }
    CHECK(g.meals && g.fights && g.deaths && g.births);
    CHECK(g.over && g.outcomes == 1);
    CHECK(g.sim != initial);
    CHECK(g.history.count > 0);
    const auto before = g.sim;
    const auto runtime = g.runtime;
    const auto audio = g.audio.size();
    CHECK(player_status(g).health == g.player.health);
    CHECK(colony_status(g, Side::black).adults == g.black.adults);
    CHECK(overview(g)[g.yard.patch[0]][g.yard.patch[1]].current);
    CHECK(history_samples(g, 0).values[63] == g.history.black_population[(g.history.start - 1) & 63]);
    CHECK_FAULT(standing(g)); // Text is a required input for a localized rating.
    auto data = std::make_shared<Content>();
    data->lists[1900].resize(10, "Rating");
    data->articles[128].title = "Introduction";
    g.content = data;
    CHECK(standing(g).score.total == score_dialog(g).total);
    CHECK(information_card(g, 128).title.text == "Introduction");
    CHECK(g.sim == before && g.runtime == runtime && g.audio.size() == audio);
}

void commands() {
    Simulation g;
    generate(g, game_type::quick);
    set_preset(g, AllocationKind::caste, 1);
    auto shares = allocation(g, AllocationKind::caste).shares;
    set_weights(g, AllocationKind::behavior, shares);
    CHECK(allocation(g, AllocationKind::behavior).shares == shares);
    set_automatic(g, AllocationKind::behavior, 1);
    CHECK(allocation(g, AllocationKind::behavior).automatic);

    experiment::enter(g);
    experiment::set_tool(g, 5);
    experiment::set_subtype(g, 5, 4);
    const auto alarm = cell_state(g, 1, 120, 60).alarm;
    experiment::process(g, 1, 120, 60, {}, false, {});
    CHECK(cell_state(g, 1, 120, 60).alarm > alarm);
    experiment::leave(g, 2);
    CHECK(!tools(g).experimental);

    generate(g, game_type::tutorial);
    give_lesson(g, 8, {});
    CHECK(!lesson_done(g, 8, {}));
    record_lesson_action(g);
    CHECK(lesson_done(g, 8, {}));
    give_lesson(g, 14, {});
    CHECK(player_status(g).hungry);

    generate(g, game_type::full);
    set_queen_mode(g, 1);
    special_command(g, Cheat::black_queen_stock, 0, {});
    const auto stock = g.black.stored_queens;
    const i16 x = g.yard.patch[0] - 1, y = g.yard.patch[1];
    CHECK(place_queen(g, x, y));
    CHECK(!tools(g).automatic_queen_release && g.black.stored_queens == stock - 1);
    CHECK(overview(g)[x][y].selected);
    CHECK(place_queen(g, x, y + 1));
    YardInput yard{};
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
