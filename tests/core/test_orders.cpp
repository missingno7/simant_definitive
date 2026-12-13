#include <array>
#include "check.hpp"
#include "simant/life_tiles.hpp"
#include "simant/orders.hpp"
#include "simant/observations.hpp"
#include "simant/yellow_ant.hpp"

using namespace simant;

static Simulation world() {
    Simulation g;
    g.type = game_type::quick;
    g.controls.tool = game_tool::normal;
    set_player_life(g, 1, 10, 10, 16, 2, 255);
    return g;
}

static void cross_plane_walk() {
    for (int offset : {0, 160, 1000, 1001, 2001, 2002, 3002, 3003, 4003, 4004, 4095}) {
        for (int plane : {2, 3}) {
            for (int value : {0, 253, 254, 255}) {
                auto g = world();
                auto& p = g.player;
                p.plane = i16::wrap(plane);
                const i16 x = 64 + i16::wrap(offset / 64), y = i16::wrap(offset % 64);
                auto& a = g.surface.ants;
                std::array fields = {&a.x, &a.y, &a.mode, &a.type, &a.status};
                auto& cell = plane == 2 ? g.red.nest.life[x - 64][y] :
                            (*fields.at(static_cast<std::size_t>(offset / 1001)))[i16::wrap(offset % 1001)];
                cell = u8::wrap(value);
                CHECK(get_life(g, p.plane, x, y) == -1);
                CHECK(!is_player_at(g, p.plane, x, y));
                order_player(g, 1, x, y, false);
                CHECK(cell.raw() == value);
                CHECK(p.move && !p.command && p.goal_plane == 1 && p.goal_x == x && p.goal_y == y);
                CHECK(!g.lesson_temp);
            }
        }
    }
}

static void deferred_drop() {
    auto g = world();
    g.water_table = 64;
    g.player.health = 100;
    g.player.type = 24;
    g.clocks.paused = 1;
    order_player(g, 1, 11, 10, true);
    CHECK(!g.surface.food && g.player.move);
    do_ant_move_y(g);
    CHECK(g.surface.food == 1 && g.surface.terrain[11][10] == 0x48);
    CHECK(!(g.player.type & 8));
}

enum class Action { pick_up, eat, enter_nest };
static void deferred_actions() {
    for (auto verb : {Action::pick_up, Action::eat, Action::enter_nest}) {
        auto g = world();
        g.water_table = 64;
        g.clocks.paused = 1;
        set_health_warning(g, false, 30);
        set_player_health(g, verb == Action::eat ? i16{20} : i16{90});
        g.surface.terrain[11][10] = verb == Action::enter_nest ? u8{0x50} : u8{0x48};
        g.surface.food = 1;
        if (verb != Action::enter_nest) {
            const auto goal = interaction_at(g, 1, 11, 10);
            CHECK(goal == (verb == Action::eat ? CellVerb::eat : CellVerb::pick_up));
        }
        order_player(g, 1, 11, 10, true);
        CHECK(g.player.move);
        do_ant_move_y(g);
        if (verb == Action::enter_nest) CHECK(g.player.plane == 2 && g.player.x == 10);
        else if (verb == Action::eat) CHECK(!g.surface.food && g.player.health == 100 && g.player.type == 16);
        else CHECK(!g.surface.food && g.player.type == 24);
    }
}

static void queen() {
    auto g = world();
    set_player_life(g, 2, 10, 3, 64, 2, 255);
    g.black.castes[4] = 1;
    queen_drop_or_lift(g);
    CHECK(g.player.type == 64);
    queen_become_worker(g);
    CHECK(g.player.type == 16 && g.player.nest_started && g.black.castes[5] == 1);
}

static void spider() {
    auto g = world();
    g.player.mode = 1;
    auto& s = g.creatures.spider;
    process_spider(g, 12, 11, 0);
    CHECK(s.user_x == 12 && s.user_y == 11 && s.target == -2);
    stop_player(g);
    CHECK(s.user_x == 10 && s.user_y == 10);
    target_ant(g);
    process_spider(g, 11, 11, 1);
    CHECK(g.clocks.paused && g.controls.tool == game_tool::spider_target);
    auto& a = g.surface.ants;
    a.end = 1;
    a.x[0] = a.y[0] = 11;
    g.surface.life[11][11] = a.type[0] = 16;
    process_spider(g, 11, 11, 1);
    CHECK(!g.clocks.paused && s.target == 0 && s.command == 6 && s.mode == 2);
    toggle_spider(g, true);
    CHECK(s.command == 7);
    toggle_spider(g, false);
    CHECK(s.command == 8);
    toggle_spider(g, false);
    CHECK(!s.command);
}

int main() {
    cross_plane_walk();
    deferred_drop();
    deferred_actions();
    queen();
    spider();
    return simant_test::result();
}
