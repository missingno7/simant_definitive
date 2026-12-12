#include <cstdlib>

#include "check.hpp"
#include "simant/oracle/scenario.hpp"
#include "panels.hpp"
#include "simant/tutorial.hpp"

using namespace simant;
using namespace simant::app;


// Enumerate the live hit regions, including modes where a tile has a different meaning.
static void controls(Game& g, const render::Renderer& renderer, bool report) {
    auto bind = [&](const Command& cmd) {
        if (report) std::printf("binding %d %d %d\n",static_cast<int>(cmd.kind),
            static_cast<int>(cmd.window),static_cast<int>(cmd.cheat));
    };
    Screen screen;
    std::vector<Command> queue;
    auto draw = [&] {
        screen.draw(g,renderer,1152,768);
        for (const auto& b : screen.buttons) bind(b.cmd);
    };
    auto click = [&](int x, int y, bool action = false, bool context = false) {
        queue.clear();
        screen.click(queue,x,y,action,context);
        for (const auto& c : queue) bind(c);
    };
    draw();
    click(1150,766);
    CHECK(screen.show_menu && queue.empty());
    screen.show_menu = false;
    click(410,410,true,true);
    draw();
    CHECK(screen.menu.has_value());
    screen.menu.reset();
    draw();
    click(screen.map_x,screen.map_y);
    CHECK(queue.back().kind == Kind::center_tile);
    Panel panel;
    auto show = [&](Page page) {
        panel.page = page;
        panel.focus = 0;
        const auto rng = g.sim.state();
        panel.draw(screen,g,renderer);
        CHECK(g.sim.state() == rng);
        CHECK(!panel.buttons.empty());
        for (const auto& b : panel.buttons) {
            if (b.choice.page == Page::quit && report) std::puts("quit");
            bind(b.choice.command);
        }
        bind(panel.escape().command);
    };
    show(Page::chooser);
    bind(panel.move(-1));
    CHECK(panel.selected().command.kind == Kind::cancel_new_game);
    panel.move(1);
    CHECK(panel.selected().command.kind == Kind::new_game && !panel.selected().command.value);
    for (int i = 0; i < 6; ++i) {
        const auto& icon = panel.buttons.at(static_cast<std::size_t>(6+i));
        auto hit = panel.hit(panel.x+(icon.x+5)*panel.scale,panel.y+(icon.y+5)*panel.scale);
        CHECK(hit && *hit == i+6);
        CHECK(icon.choice.page == panel.selected().page);
        CHECK(icon.choice.command.kind == panel.selected().command.kind);
        CHECK(icon.choice.command.value == panel.selected().command.value);
        panel.move(1);
    }
    CHECK(!panel.hit(0,0));
    for (auto page : {Page::menu,Page::options,Page::views,Page::scents,Page::cheats,Page::decision,
                      Page::overwrite,Page::save,Page::load,Page::end,Page::score,Page::population,
                      Page::minimap,Page::history,Page::about,Page::inspect}) show(page);
    panel.offset = 1;
    show(Page::about);
    panel.offset = 0;
    for (auto page : {Page::save,Page::load}) {
        show(page);
        CHECK(!panel.select_slot(-1) && !panel.select_slot(8));
        for (int i = 0; i < 8; ++i) {
            CHECK(panel.select_slot(i));
            const auto cmd = panel.selected().command;
            CHECK(cmd.kind == (page == Page::save ? Kind::save : Kind::load) && cmd.value.raw() == i);
            const auto& b = panel.buttons.at(static_cast<std::size_t>(i));
            CHECK(panel.hit(panel.x+b.x*panel.scale,panel.y+b.y*panel.scale) == i);
        }
        panel.move(-1);
        CHECK(panel.selected().command.value == 6);
        CHECK(panel.escape().command.kind == Kind::cancel_popup);
    }
    if (report) std::puts("slots");
    for (auto window : {Window::edit,Window::map,Window::yard,Window::history,Window::behavior,
                        Window::caste,Window::player_help}) {
        panel.help = window;
        show(Page::help);
    }
    for (auto window : {Window::behavior,Window::caste}) {
        apply_command(g,{Kind::open_view,0,0,window});
        draw();
        click(186,126);
        CHECK(queue.size()==1 && (queue[0].kind==Kind::behavior_weights || queue[0].kind==Kind::caste_weights));
        dispatch(g,queue);
        CHECK(control_labels(g,window)[0] == 100);
    }
    apply_command(g,{Kind::open_view,0,0,Window::history});
    auto previous = g.history;
    g.history.start = 1;
    g.history.count = 2;
    g.history.black_population[63] = 9;
    g.history.red_population[0] = 20;
    const auto black = history_plot(g,0,100);
    const auto red = history_plot(g,1,100);
    CHECK(black.label == 0 && black.values[62] == 9 && black.heights[62] == 36);
    CHECK(red.label == 5 && red.values[63] == 20 && red.heights[63] == 80);
    CHECK(history_plot(g,1,8).heights[63] == 6);
    apply_command(g,{Kind::history_toggle_series,1});
    show(Page::history);
    CHECK(g.history.shown[1]);
    g.history = previous;
    apply_command(g,{Kind::window_close});
    apply_command(g,{Kind::open_view,0,0,Window::info});
    show(Page::info);
    auto link = panel.hit(panel.x+52*panel.scale,panel.y+106*panel.scale);
    CHECK(link && panel.buttons.at(static_cast<std::size_t>(*link)).choice.command.kind == Kind::info_follow_link);
    if (!link) throw Fault("missing card link");
    apply_command(g,panel.buttons.at(static_cast<std::size_t>(*link)).choice.command);
    CHECK(g.view.info_card == 130);
    show(Page::info);
    bool glossary = false;
    for (const auto& b : panel.buttons)
        if (b.choice.command.kind == Kind::info_popup && b.choice.command.value == 910) glossary = true;
    CHECK(glossary);
    apply_command(g,{Kind::info_back});
    CHECK(g.view.info_card == 128);
    for (i16 card = 128; card <= 179; ++card) {
        apply_command(g,{Kind::info_follow_link,card});
        show(Page::info);
        std::vector<i16> popups;
        for (const auto& b : panel.buttons)
            if (b.choice.command.kind == Kind::info_popup) popups.push_back(b.choice.command.value);
        for (auto id : popups) {
            panel.popup = id;
            show(Page::popup);
        }
    }
    apply_command(g,{Kind::window_close});
    apply_command(g,{Kind::open_view,0,0,Window::edit});
    apply_command(g,{Kind::experiment_enter});
    show(Page::menu);
    show(Page::tools);
    auto tools = panel.buttons;
    CHECK(tools.size() == 18);
    for (const auto& b : tools) {
        const auto& c = b.choice.command;
        if (c.kind != Kind::experiment_select_tool) continue;
        apply_command(g,c);
        CHECK(caption(g,renderer).find("Tool") != std::string::npos);
        draw();
        click(450,410,true);
        CHECK(queue.size() == 1 && queue.back().kind == screen.tool && queue.back().reverse);
        if (c.subtype) CHECK(g.controls.experiment_subtypes[c.value] == *c.subtype);
    }
    apply_command(g,{Kind::experiment_leave});
    g.controls.tool = game_tool::life_transfer;
    draw();
    click(450,410,true);
    CHECK(queue.back().kind == Kind::exchange && queue.back().allow_special_exchange);
    g.controls.tool = game_tool::normal;
    g.player.mode = 1;
    draw();
    click(450,410);
    CHECK(queue.back().kind == Kind::spider_walk);
    click(450,410,true);
    CHECK(queue.back().kind == Kind::spider_target);
    apply_command(g,{Kind::yard_mode,3});
    draw();
    auto patch = [&](bool action, Kind expected) {
        click((screen.left+169+28*4-10*3+6)*screen.zoom,(screen.top+67+10*3+4)*screen.zoom,action);
        CHECK(queue.size() == 1 && queue.back().kind == expected);
        CHECK(queue.back().value == 4 && queue.back().y == 3);
    };
    patch(false,Kind::yard_select_patch);
    patch(true,Kind::yard_transfer_patch);
    dispatch(g,std::array{Command{Kind::window_lower}});
    dispatch(g,std::array{Command{Kind::yard_select_patch,4,3}});
    CHECK(g.view.yard[0] == 4 && g.view.yard[1] == 3);
    dispatch(g,std::array{Command{Kind::yard_mating_flight}});
    CHECK(scene::edit_ribbon(g,{0,0,32,1}).has_value());
    apply_command(g,{Kind::yard_queen_placement_mode,1});
    draw();
    patch(false,Kind::yard_place_queen);
    g.schedule.relocating = true;
    draw();
    patch(false,Kind::yard_relocate_after_death);
}

struct Replies final : SessionInput {
    std::vector<PictureWait> pictures;
    u16 picture(PictureWait p) override {
        pictures.push_back(p);
        return 2;
    }
    Command relocate(const Game&) override { throw Fault("unexpected relocation"); }
};

static void lessons(Game& g, const render::Renderer& renderer) {
    Replies replies;
    g.input = &replies;
    apply_command(g,{Kind::new_game,game_type::tutorial});
    Screen screen;
    screen.width = 1152;
    screen.height = 768;
    screen.frame.resize(1152*768);
    Panel panel;
    panel.page = Page::picture;
    for (i16 lesson = 1; lesson <= 56; ++lesson) {
        ActionInput input{u8{0},{true,{},&g.schedule.clock}, Window::edit};
        auto start = g.schedule.clock.tick;
        give_lesson(g,lesson,input);
        const auto p = replies.pictures.back();
        CHECK(p.ticks == 270 && g.schedule.clock.tick - start == 2);
        panel.wait = p;
        panel.draw(screen,g,renderer);
    }
    CHECK(replies.pictures.size()==56 && replies.pictures.front().strings == 11000);
    CHECK(replies.pictures.back().strings == 11112);
    g.input = nullptr;
}

int main(int argc, char**) try {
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
    auto sample = std::make_unique<Game>(g);
    controls(*sample,renderer,argc > 1);
    *sample = g;
    lessons(*sample,renderer);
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
} catch (const std::exception& e) {
    std::fprintf(stderr,"test_app_input: %s\n",e.what());
    return 1;
}
