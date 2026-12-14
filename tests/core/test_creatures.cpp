#include "simant/lessons.hpp"
#include "simant/step.hpp"
#include "check.hpp"
#include "simant/creatures.hpp"
#include "simant/life_tiles.hpp"
#include "simant/spider.hpp"
#include "simant/yellow_ant.hpp"

using namespace simant;

// ant-model/fields.json MeHealth, MeHealthCntDwn, MeSteps, MeType.
// world-model/fields.json LifeB: head and tail markers override packed caste.
static void player() {
    Simulation g;
    auto& p = g.player;
    auto& nest = g.black.nest;
    set_player_life(g, 1, 64, 15, 0x60, 2, 0xff);
    p.drop_alarm = 1;
    enter_nest(g);
    CHECK(p.plane == 2 && p.x == 15 && p.y == 2 && p.direction == 4);
    CHECK(nest.life[15][2] == 255 && nest.life[15][1] == 254 && p.type == 0x60);
    CHECK(!g.surface.life[64][15] && !g.surface.life[63][15]);
    CHECK(!p.drop_alarm);

    set_player_life(g, 2, 15, 2, 16, 2, 0xff);
    set_player_health(g, 10);
    g.clocks.cycle = 64;
    nest.terrain[15][2] = 0x4e;
    do_ant_sim_y(g);
    CHECK(p.health == 8 && p.wants_food);
    set_player_health(g, 0);
    for (int i = 0; i < 99; ++i) do_ant_sim_y(g);
    CHECK(!p.health && p.health_countdown == 99);
    p.mode = 1;
    do_ant_sim_y(g);
    CHECK(p.health_countdown == 99);
    p.mode = 0;
    set_player_health(g, 75);
    CHECK(!p.health_countdown && !p.wants_food);
    p.goal_plane = 2;
    p.goal_x = 20;
    p.goal_y = 2;
    p.move = 1;
    p.crazy_count = -2;
    do_ant_move_y(g);
    CHECK(p.steps == 1 && p.health == 74);
    do_ant_move_y(g);
    CHECK(p.steps == 2 && p.health == 74);
}

// Rebirth retains the ordered stages and the player marker at the egg.
static void rebirth() {
    Simulation g;
    g.controls.picture_dialogs = 0;
    auto& p = g.player;
    p.type = 0x60;
    p.command = 3;
    p.move = 1;
    p.health_countdown = 100;
    yellow_birth(g, 2, 15, 5, 16, 0);
    CHECK(p.health == 100 && !p.health_countdown);
    i16 frame = 2;
    for (const auto& event : g.events)
        if (auto* brood = std::get_if<BroodDevelopment>(&event.data)) CHECK(brood->phase == (frame++).raw());
    CHECK(frame == 8);
    CHECK(p.plane == 2 && p.x == 15 && p.y == 5 && p.egg == 7 && p.direction == 2);
    CHECK(!p.mode && !p.command && !p.move && p.crazy_count == -2 && p.nest_started);
    CHECK(p.type == 16 && g.black.nest.life[15][5] == 255);
}

static void eating() {
    Simulation g;
    eat_player_food(g, 1);
    CHECK(g.player.health == 100);
    CHECK(!g.events.empty());
    const auto* prompt = std::get_if<Prompt>(&g.events.back().data);
    CHECK(prompt && prompt->message == PromptKey::fed && prompt->duration_ticks == 120);
}

// ant-model/fields.json MeCrazyCnt, MeCrazyDir, MeCrazyRot. No random
// draw is used even for a detour. The greedy-only sentinel never starts one.
static void steering() {
    Simulation g;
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
    Simulation g;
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
    move_spider(g);
    CHECK(s.mode == 0 && s.target == -2 && ants.type[0] == 0x1f);
    s.mode = 2;
    s.target = 0;
    s.target_life = 0x10;
    move_spider(g);
    CHECK(!ants.type[0] && !g.surface.life[65][32] && ants.end == 1);
    CHECK(g.black.eaten == 1 && s.mode == 3 && s.target == -2);
    kill_spider(g);
    for (int i = 0; i < 499; ++i) move_spider(g);
    CHECK(s.death_count == 1 && s.enabled);
    move_spider(g);
    CHECK(!s.death_count && !s.enabled && !s.mode);
}

// A muted effect consumes the same draws as an audible one. Feeding rolls
// pitch only after a successful ten-tick check. A pit rolls once per catch.
static void feeding_sounds() {
    for (int enabled : {0, 1}) {
        for (int seed : {1, 0x8000}) {
            for (int initial : {11, 12}) {
                const auto count = i16::wrap(initial);
                Simulation g;
                g.controls.effects = i16::wrap(enabled);
                auto& spider = g.creatures.spider;
                spider.enabled = 1;
                spider.mode = 3;
                spider.target = -2;
                spider.eat_count = count;
                spider.x = spider.y = 256;
                g.surface.terrain_set = 1;
                g.sim.seed(u16::wrap(seed));
                auto expected = g.sim;
                const bool sound = count == 11 && expected.rand2();
                if (sound) expected.rand256();
                move_spider(g);
                CHECK(spider.eat_count == count - 1 && g.sim == expected);
                CHECK(g.audio.size() == (sound && enabled ? 1u : 0u));
                if (!g.audio.empty()) CHECK(g.audio.front().cue == AudioCue::eat);
            }
        }
        Simulation g;
        g.controls.effects = i16::wrap(enabled);
        auto& pits = g.creatures.lions;
        pits.end = 1;
        pits.x[0] = pits.y[0] = 9;
        auto& ants = g.surface.ants;
        ants.end = 1;
        ants.x[0] = ants.y[0] = 9;
        ants.type[0] = g.surface.life[9][9] = 16;
        auto expected = g.sim;
        expected.rand8();
        do_ant_lions(g);
        CHECK(g.sim == expected && !ants.end && g.black.eaten == 1);
        CHECK(pits.hold[0] == 50 && g.audio.empty());
    }
}

// yard-model/fields.json LionListT, AntsEatenByLions, PillarMap.
// The terrain ring follows the movement axis and retains the old ground.
static void yard_creatures() {
    Simulation g;
    auto& c = g.creatures;
    auto& lions = c.lions;
    lions.end = 1;
    lions.x[0] = 7;
    lions.y[0] = 9;
    lions.mode[0] = 2;
    lions.frame[0] = 1;
    set_ant_lion(g, 0);
    CHECK(g.surface.terrain[7][9] == 0x39);
    do_ant_lions(g);
    CHECK(!lions.frame[0] && lions.mode[0] == 2 && !lions.eaten);
    do_ant_lions(g);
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
    Simulation g;
    g.tutor_count = 1023;
    g.lesson = 56;
    g.lesson_given = 1;
    StepInput input{};
    run_tutor(g, input);
    CHECK(g.tutor_count == 1024 && g.lesson == 57 && !g.lesson_given);
    run_tutor(g, input);
    CHECK(!g.tutor_count && g.lesson_given && !g.lesson_wait);
    input.mac = 300;
    g.lesson_wait = 15;
    g.lesson_threshold = 300;
    for (int i = 0; i < 8; ++i) run_tutor(g, input);
    CHECK(g.lesson_given && g.lesson_wait == 16);
    input.mac = 303;
    for (int i = 0; i < 8; ++i) run_tutor(g, input);
    CHECK(!g.lesson_given && g.lesson_wait == 17);
    g.player.drop_alarm = 1;
    CHECK(!lesson_done(g, 30, input));
    CHECK(!g.player.drop_alarm);
    give_lesson(g, 7, input);
    CHECK(g.lesson_threshold == 903);
    give_lesson(g, 9, input);
    CHECK(!lesson_done(g, 9, input));
    input.lesson.navigation = 1;
    CHECK(lesson_done(g, 9, input));
}

// MoveSpider.invalid-house, YellowDeath.experimental-empty.
static void exits_and_rebirth() {
    Simulation g;
    auto& s = g.creatures.spider;
    g.type = game_type::full;
    g.surface.terrain_set = 1;
    g.surface.terrain[63][63] = 3;
    s.enabled = s.mode = 1;
    s.x = 1024;
    s.y = s.direction = 0;
    g.sim.seed(7686);
    move_spider(g);
    CHECK(!s.enabled && s.x == 1024 && s.y == -4 && g.sim.state() == 30744);

    g.type = game_type::experimental;
    g.controls.picture_dialogs = 0;
    auto& p = g.player;
    p.reborn_x = 32;
    p.reborn_y = 12;
    set_player_life(g, 2, 32, 12, 16, 2, 255);
    yellow_death(g, 0);
    CHECK(g.type == game_type::experimental && p.mode == 2 && !g.over);
    CHECK(!p.move && !g.black.nest.life[32][12]);
}


int main() {
    exits_and_rebirth();
    player();
    rebirth();
    eating();
    steering();
    spider();
    feeding_sounds();
    yard_creatures();
    tutorial();
    return simant_test::result();
}
