#include <cstdlib>

#include "check.hpp"
#include "simant/oracle/scenario.hpp"
#include "view.hpp"

using namespace simant;
using namespace simant::app;

int main() {
    const auto* assets = std::getenv("SIMANT_ASSETS");
    if (!assets || !*assets) return 77;
    const oracle::Data data(assets);
    const auto font = resources::read_font(assets, 1);
    const render::Renderer renderer(data.graphics, data.shared, font);
    Game g;
    data.prepare(g);
    SessionSeeds seeds{12345, 305419896, {}};
    seeds.startup_ticks[0] = 2;
    seeds.startup_ticks[1] = 3;
    seeds.startup_ticks[2] = 4;
    start_quick(g, seeds);
    Screen screen;
    screen.draw(g, renderer, 960, 640);
    auto small = screen.cells;
    screen.draw(g, renderer, 1337, 891);
    CHECK(screen.cells.columns > small.columns && screen.cells.rows > small.rows);
    std::vector<Command> queue;
    screen.click(queue, 0, 0, false);
    screen.click(queue, 1336, 0, true);
    CHECK(queue.size() == 2 && queue[0].kind == Kind::walk && queue[1].kind == Kind::dig);
    CHECK(queue[0].value == screen.cells.x && queue[0].plane == g.view.plane);
    CHECK(queue[1].value == screen.cells.x + screen.cells.columns - 1);
    CHECK(queue[1].value >= g.view.origin[0] + g.view.columns);
    dispatch(g, queue);
    CHECK(queue[1].value < g.view.origin[0] + g.view.columns);
    queue.clear();
    screen.click(queue, screen.map_x, screen.map_y + 63*screen.map_cell, false);
    dispatch(g, queue);
    CHECK(g.view.origin[0] == 0 && g.view.origin[1] + g.view.rows == 64);
    CHECK(g.schedule.windows.front() == Window::edit);
    screen.draw(g, renderer, 701, 493);
    queue.clear();
    screen.click(queue, 0, screen.bar_y*screen.zoom-1, false);
    CHECK(queue.at(0).value == 0 && queue.at(0).y == 63);
    dispatch(g, queue);
    queue.clear();
    screen.click(queue, screen.buttons.front().left*screen.zoom, screen.height-1, false);
    dispatch(g, queue);
    CHECK(g.view.plane == 1);
    auto press = [&](std::size_t index) {
        screen.draw(g, renderer, 1152, 768);
        queue.clear();
        screen.click(queue, screen.buttons.at(index).left*screen.zoom, screen.height-1, false);
        dispatch(g, queue);
        CHECK(begin_pass(g));
        finish_pass(g);
    };
    press(3);
    CHECK(g.schedule.open(Window::yard));
    press(2);
    CHECK(g.view.yard_mode == 1);
    press(3);
    CHECK(g.view.yard_mode == 2);
    press(0);
    CHECK(g.schedule.open(Window::map) && g.schedule.windows.front() == Window::edit);
    for (auto window : {Window::behavior, Window::caste}) {
        apply_command(g, {Kind::open_view, 0, 0, window});
        screen.draw(g, renderer, 1152, 768);
        queue.clear();
        screen.click(queue, 93*screen.zoom, 63*screen.zoom, false);
        dispatch(g, queue);
        const auto& a = window == Window::behavior ? g.controls.activity : g.controls.caste;
        CHECK(!a.automatic && a.levels[0] == u16{65535});
        queue.clear();
        screen.click(queue, 33*screen.zoom, 133*screen.zoom, false);
        dispatch(g, queue);
        CHECK(a.levels[1] == u16{65535});
        queue.clear();
        screen.click(queue, 93*screen.zoom, 112*screen.zoom, false);
        dispatch(g, queue);
        CHECK(u32(a.levels[0])+a.levels[1]+a.levels[2] == 65535);
        CHECK(a.levels[0] && a.levels[1] && a.levels[2]);
    }
    queue.clear();
    screen.click(queue, 610, 415, true, true);
    CHECK(queue.empty() && screen.menu.has_value());
    screen.draw(g, renderer, 1152, 768);
    const auto target = screen.menu->tile;
    for (const auto& b : screen.buttons) {
        if (b.cmd.kind != Kind::attack) continue;
        screen.click(queue, b.left*screen.zoom, b.y*screen.zoom, false);
        break;
    }
    CHECK(queue.size() == 2 && queue.back().kind == Kind::attack);
    CHECK(queue.back().plane == target.plane && queue.back().value == target.value &&
          queue.back().y == target.y && !screen.menu);
    dispatch(g, queue);

    // Expanded surface tiles can include an active spider outside PreDrawSpider's
    // logical rectangle. The app must not request or invent another palp draw.
    auto& spider = g.creatures.spider;
    spider.enabled = 1;
    spider.mode = 2;
    spider.x = (g.view.origin[0]+g.view.columns+1)*16;
    spider.y = (g.view.origin[1]+4)*16;
    g.view.palp_variant.reset();
    const auto before = g.sim.state();
    screen.draw(g, renderer, 1920, 1080);
    CHECK_FAULT(scene::edit(g, 1, screen.cells));
    CHECK(before == g.sim.state());
    return simant_test::result();
}
