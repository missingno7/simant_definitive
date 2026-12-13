#include "check.hpp"
#include "simant/creatures.hpp"
#include "simant/life_tiles.hpp"
#include "simant/spider.hpp"
#include "simant/tutorial.hpp"
#include "simant/yellow_ant.hpp"

using namespace simant;

// ant-model/fields.json MeHealth, MeHealthCntDwn, MeSteps, MeType.
// world-model/fields.json LifeB: head and tail markers override packed caste.
static void player() {
    ActionInput action{};
    Game g;
    auto& p = g.player;
    auto& nest = g.black.nest;
    set_player_life(g, 1, 64, 15, 0x60, 2, 0xff);
    p.drop_alarm = 1;
    g.view.scent_layer = 3;
    const i32 ticks[] = {100};
    EditInput edit{false, ticks};
    enter_nest(g, edit);
    CHECK(p.plane == 2 && p.x == 15 && p.y == 2 && p.direction == 4);
    CHECK(nest.life[15][2] == 255 && nest.life[15][1] == 254 && p.type == 0x60);
    CHECK(!g.surface.life[64][15] && !g.surface.life[63][15]);
    CHECK(!p.drop_alarm && g.view.scent_layer == -1);

    set_player_life(g, 2, 15, 2, 16, 2, 0xff);
    set_player_health(g, 10);
    g.clocks.cycle = 64;
    nest.terrain[15][2] = 0x4e;
    do_ant_sim_y(g, action);
    CHECK(p.health == 8 && p.wants_food);
    set_player_health(g, 0);
    for (int i = 0; i < 99; ++i) do_ant_sim_y(g, action);
    CHECK(!p.health && p.health_countdown == 99);
    p.mode = 1;
    do_ant_sim_y(g, action);
    CHECK(p.health_countdown == 99);
    p.mode = 0;
    set_player_health(g, 75);
    CHECK(!p.health_countdown && !p.wants_food);
    p.goal_plane = 2;
    p.goal_x = 20;
    p.goal_y = 2;
    p.move = 1;
    p.crazy_count = -2;
    do_ant_move_y(g, action);
    CHECK(p.steps == 1 && p.health == 74);
    do_ant_move_y(g, action);
    CHECK(p.steps == 2 && p.health == 74);
}

// logical-ops/operations.json birth-animation. Each egg frame observes
// a new deadline. Ordinary rebirth leaves the player marker at the egg.
static void rebirth() {
    Game g;
    g.controls.picture_dialogs = 0;
    auto& p = g.player;
    p.type = 0x60;
    p.command = 3;
    p.move = 1;
    p.health_countdown = 100;
    const i32 ticks[] = {0, 4, 5, 9, 10, 14, 15, 19, 20, 24, 25, 29};
    ActionInput input{};
    input.edit.ticks = ticks;
    yellow_birth(g, 2, 15, 5, 16, 0, input);
    CHECK(input.edit.ticks.empty() && p.health == 100 && !p.health_countdown);
    CHECK(p.plane == 2 && p.x == 15 && p.y == 5 && p.egg == 7 && p.direction == 2);
    CHECK(!p.mode && !p.command && !p.move && p.crazy_count == -2 && p.nest_started);
    CHECK(p.type == 16 && g.black.nest.life[15][5] == 255);
}

// EditMessage and DoEditUpdateDraw share a clock stream. An admitted
// redraw expires the previous message before the new pair of deadlines.
static void eating() {
    Game g;
    g.view.prompts = {1, 26};
    g.view.edit_message = 7;
    g.view.edit_deadline = 40;
    const i32 ticks[] = {41, 44, 49};
    const i16 draws[] = {1};
    ActionInput input{};
    input.edit = {true, ticks};
    input.modal_edit_draws = draws;
    eat_player_food(g, 1, input);
    CHECK(input.modal_edit_draws.empty() && input.edit.ticks.empty());
    CHECK(g.view.edit_deadline == 44 + 180 && g.view.map_deadline == 49 + 180);
}

// ant-model/fields.json MeCrazyCnt, MeCrazyDir, MeCrazyRot. No random
// draw is used even for a detour. The greedy-only sentinel never starts one.
static void steering() {
    Game g;
    auto& p = g.player;
    const auto seed = g.sim.state();
    const auto runtime = g.runtime.state();
    for (i16 y = 9; y <= 11; ++y) g.surface.terrain[11][y] = 0x54;
    p.crazy_count = -1;
    CHECK(get_my_best_dir(g, 1, 10, 10, 12, 10) == -2 && p.crazy_count == -1);
    p.crazy_count = -2;
    CHECK(get_my_best_dir(g, 1, 10, 10, 12, 10) == 4);
    CHECK(p.crazy_count == 16 && p.crazy_rotation == 1 && p.crazy_direction == 2);
    g.surface.terrain[11][10] = 0;
    CHECK(get_my_best_dir(g, 1, 10, 10, 12, 10) == 2);
    CHECK(p.crazy_count == -2 && g.sim.state() == seed && g.runtime.state() == runtime);
}

// yard-model/fields.json Starg, StargLife, DeathCnt. A change to the low
// nibble does not invalidate prey. The death countdown survives InitSpider.
static void spider() {
    ActionInput action{};
    Game g;
    g.type = game_type::quick;
    auto& s = g.creatures.spider;
    auto& ants = g.surface.ants;
    kill_spider(g);
    init_spider(g);
    CHECK(s.death_count == 500 && s.target == -2 && s.target_life == -1);
    s.direction = 2;
    g.surface.life[65][32] = 255;
    CHECK(spider_found_ant(g) == -1);
    ants.end = 1;
    ants.x[0] = 65;
    ants.y[0] = 32;
    ants.type[0] = g.surface.life[65][32] = 0x1f;
    CHECK(spider_found_ant(g) == 0);
    s.mode = 2;
    s.target = 0;
    s.target_life = 0x90;
    move_spider(g, action);
    CHECK(s.mode == 0 && s.target == -2 && ants.type[0] == 0x1f);
    s.mode = 2;
    s.target = 0;
    s.target_life = 0x10;
    move_spider(g, action);
    CHECK(!ants.type[0] && !g.surface.life[65][32] && ants.end == 1);
    CHECK(g.black.eaten == 1 && s.mode == 3 && s.target == -2);
    kill_spider(g);
    for (int i = 0; i < 499; ++i) move_spider(g, action);
    CHECK(s.death_count == 1 && s.enabled);
    move_spider(g, action);
    CHECK(!s.death_count && !s.enabled && !s.mode);
}

// yard-model/fields.json LionListT, AntsEatenByLions, PillarMap.
// The terrain ring follows the movement axis and retains the old ground.
static void yard_creatures() {
    ActionInput action{};
    Game g;
    auto& c = g.creatures;
    auto& lions = c.lions;
    lions.end = 1;
    lions.x[0] = 7;
    lions.y[0] = 9;
    lions.mode[0] = 2;
    lions.frame[0] = 1;
    set_ant_lion(g, 0);
    CHECK(g.surface.terrain[7][9] == 0x39);
    do_ant_lions(g, action);
    CHECK(!lions.frame[0] && lions.mode[0] == 2 && !lions.eaten);
    do_ant_lions(g, action);
    CHECK(!lions.mode[0] && lions.eaten == 1 && g.surface.terrain[7][9] == 0x38);

    c.pillar_direction = 1;
    store_pillar_map(g, 7, 9);
    CHECK(c.pillar_map[1] == 0x38);
    c.pillar_direction = 2;
    g.surface.terrain[7][9] = 7;
    store_pillar_map(g, 7, 9);
    CHECK(c.pillar_map[3] == 7);
    pill_food_tile(g, 7, 9);
    CHECK(g.surface.terrain[7][9] == 0x4b && !g.surface.food);
    c.pillar_direction = 1;
    pill_food_tile(g, 7, 9);
    CHECK(g.surface.terrain[7][9] == 0x38);
    CHECK(!pill_get_life(g, -1, 9));
}

// yard-model/fields.json TutorCnt, TutHowLong. Poll on both 1024 and 0.
// logical-ops/operations.json tutorial-observations: deadline is strict.
static void tutorial() {
    Game g;
    g.tutor_count = 1023;
    g.lesson = 56;
    g.lesson_given = 1;
    ActionInput input{};
    run_tutor(g, input);
    CHECK(g.tutor_count == 1024 && g.lesson == 57 && !g.lesson_given);
    run_tutor(g, input);
    CHECK(!g.tutor_count && g.lesson_given && !g.lesson_wait);
    const i32 ticks[] = {100, 101};
    input.edit.ticks = ticks;
    g.lesson_wait = 15;
    g.lesson_threshold = 300;
    for (int i = 0; i < 8; ++i) run_tutor(g, input);
    CHECK(g.lesson_given && g.lesson_wait == 16);
    for (int i = 0; i < 8; ++i) run_tutor(g, input);
    CHECK(!g.lesson_given && g.lesson_wait == 17 && input.edit.ticks.empty());
    g.player.drop_alarm = 1;
    g.view.scent_layer = 3;
    CHECK(!lesson_done(g, 30, input));
    CHECK(!g.player.drop_alarm && g.view.scent_layer == -1);
    CHECK_FAULT(give_lesson(g, 7, input));
    CHECK_FAULT(special_transfer(g));
}

// MoveSpider.invalid-house, YellowDeath.experimental-empty.
static void exits_and_rebirth() {
    Game g;
    ActionInput action{};
    auto& s = g.creatures.spider;
    g.type = game_type::full;
    g.surface.terrain_set = 1;
    g.surface.terrain[63][63] = 3;
    s.enabled = s.mode = 1;
    s.x = 1024;
    s.y = s.direction = 0;
    g.sim.seed(7686);
    move_spider(g, action);
    CHECK(!s.enabled && s.x == 1024 && s.y == -4 && g.sim.state() == 30744);

    g.type = game_type::experimental;
    g.controls.picture_dialogs = 0;
    g.view.plane = 2;
    auto& p = g.player;
    p.reborn_x = 32;
    p.reborn_y = 12;
    set_player_life(g, 2, 32, 12, 16, 2, 255);
    const i16 draws[] = {0, 0};
    action.modal_edit_draws = draws;
    yellow_death(g, 0, action);
    CHECK(g.type == game_type::experimental && !p.mode && p.health == 100);
    CHECK(p.type == 40 && p.direction == 2 && g.black.nest.life[32][12] == 42);
    CHECK(action.modal_edit_draws.empty());
}

// YellowDialog.eating. An outside click exposes Edit before the second
// effect, leaves the translated event pending and suppresses the overlay.
static void eating_exposure() {
    Game g;
    auto& v = g.view;
    v.plane = 1;
    v.edit_rect[2] = 320;
    v.edit_rect[3] = 192;
    v.prompts = {1, 26};
    auto& b = v.balloons;
    b.egg.count = b.egg.plane = 1;
    b.eggs.messages = {30, 15};
    b.fight.pending.fill(-1);
    b.queen.pending.fill(-1);
    b.rest.pending.fill(-1);
    g.controls.silly = 1;
    g.schedule.windows = {Window::edit};
    g.sim.seed(1);
    const auto runtime = g.runtime;
    ActionInput action{u8{0}, {true, {}, &g.schedule.clock}};
    const EatingEvent events[] = {EatingEvent::outside};
    action.eating = {true, events};
    eat_player_food(g, 1, action);
    CHECK(!v.eating_overlay && v.eating_offset[0] == 40 && v.eating_offset[1] == 35);
    CHECK(g.sim.state() == 4 && g.runtime == runtime && b.eggs.deadline == 173);
    CHECK(g.schedule.clock.tick == 2 && g.player.health == 100);
    g.schedule.clock.dialog_delay = 5400;
    action.eating = {};
    eating_dialog(g, action);
    CHECK(v.eating_overlay && v.eating_offset[0] == 40 && v.eating_offset[1] == 35);
    CHECK(g.schedule.clock.tick == 32 && g.sim.state() == 4);
}

int main() {
    exits_and_rebirth();
    eating_exposure();
    player();
    rebirth();
    eating();
    steering();
    spider();
    yard_creatures();
    tutorial();
    return simant_test::result();
}
