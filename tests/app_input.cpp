#include <algorithm>
#include <cstdlib>

#include "check.hpp"
#include "simant/oracle/scenario.hpp"
#include "panels.hpp"
#include "simant/tutorial.hpp"

using namespace simant;
using namespace simant::app;

static const Screen::Button& button(const Screen& screen, Kind kind, i16 value = 0) {
    for (const auto& b : screen.buttons)
        if (b.cmd.kind == kind && b.cmd.value == value) return b;
    throw Fault("missing control for command " + std::to_string(static_cast<int>(kind)));
}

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
        const auto t = screen.triangle;
        click((t.x+t.w/2)*screen.zoom,t.y*screen.zoom);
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
    g.black.stored_queens = 1;
    apply_command(g,{Kind::yard_queen_placement_mode,1});
    draw();
    const auto& place = button(screen,Kind::yard_place_queen);
    click(place.left*screen.zoom,place.y*screen.zoom);
    CHECK(queue.empty() && screen.queen);
    patch(false,Kind::yard_place_queen);
    g.schedule.relocating = true;
    draw();
    patch(false,Kind::yard_relocate_after_death);
}

// Count complete occurrences of a text raster, including every row of the glyphs.
static int occurrences(const std::vector<render::Pixel>& pixels, int width, const render::Renderer& r,
                       std::string_view text, int ink, int paper, int font) {
    const int w = r.width(text,font), h = r.height(font);
    std::vector<render::Pixel> expected(static_cast<std::size_t>(w*h),r.colour(paper));
    r.text({w,h,expected},0,0,text,r.colour(ink),font);
    int count = 0;
    const int height = static_cast<int>(pixels.size())/width;
    for (int y = 0; y <= height-h; ++y) {
        for (int x = 0; x <= width-w; ++x) {
            int row = 0;
            while (row < h && std::equal(expected.begin()+row*w,expected.begin()+(row+1)*w,
                                         pixels.begin()+(y+row)*width+x)) ++row;
            if (row == h) ++count;
        }
    }
    return count;
}

static void presentation(Game& g, const render::Renderer& r) {
    Screen screen;
    Panel page;
    auto draw = [&] { screen.draw(g,r,1152,768); };
    auto open = [&](Window w) { apply_command(g,{Kind::open_view,0,0,w}); };
    auto click = [&](int x, int y) {
        std::vector<Command> queue;
        screen.click(queue,x*screen.zoom,y*screen.zoom,false);
        return queue;
    };
    // Compare every pixel against the actual view with just the hidden object
    // exposed at its WIN offset, including all transparent callout pixels.
    auto overlay = [&](Window window, short id, int x, int y) {
        auto expected = screen.frame;
        const auto& image = std::get<resources::Picture>(r.ui(2,id)).image;
        int changed = 0;
        for (int j = 0; j < image.height; ++j) {
            for (int i = 0; i < image.width; ++i) {
                const auto ink = image.pixels.at(static_cast<std::size_t>(j*image.width+i));
                if (ink == 255) continue;
                for (int dy = 0; dy < 2; ++dy)
                    for (int dx = 0; dx < 2; ++dx) {
                        auto& p = expected.at(static_cast<std::size_t>((y+2*j+dy)*1152+x+2*i+dx));
                        if (p != r.colour(ink)) ++changed;
                        p = r.colour(ink);
                    }
            }
        }
        CHECK(changed > 100);
        page.page = Page::help;
        page.help = window;
        page.draw(screen,g,r);
        CHECK(screen.frame == expected);
        CHECK(page.buttons.size() == 1 && page.selected().command.kind == Kind::dialog_continue);
    };
    // HCEGANT 0/0. The left 48 pixels are a bitmap, with independent
    // type-1 targets for the mini-map, help, tools, planes, focus and gauges.
    apply_command(g,{Kind::plane,1});
    draw();
    const auto& ribbon = std::get<resources::Picture>(r.ui(2,15000)).image;
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < ribbon.width; ++x)
            CHECK(screen.logical.at(static_cast<std::size_t>((y+1)*576+x)) ==
                  r.colour(ribbon.pixels.at(static_cast<std::size_t>(y*48+x))));
    CHECK(click(21,8).at(0).kind == Kind::minimap);
    CHECK(click(11,30).at(0).kind == Kind::help);
    CHECK(click(10,78).at(0).value == 2);
    CHECK(click(30,78).at(0).value == 3);
    CHECK(click(10,96).at(0).kind == Kind::focus_player);
    CHECK(click(30,96).at(0).kind == Kind::focus_spider);
    CHECK(click(10,115).at(0).kind == Kind::focus_black_queen);
    CHECK(click(30,115).at(0).kind == Kind::focus_red_queen);
    CHECK(click(20,135).at(0).kind == Kind::pause);
    CHECK(click(10,177).at(0).value == 100);
    CHECK(click(22,208).at(0).kind == Kind::colony_health_warning);
    overlay(Window::edit,15001,20,0);
    CHECK(click(20,153).empty() && screen.popup == 6);
    draw();
    CHECK(click(60,172).at(0).kind == Kind::edit_scent);
    draw();
    CHECK(click(30,30).empty() && screen.popup == 10);
    draw();
    CHECK(click(60,30).at(0).kind == Kind::experiment_enter);
    {
        auto experiment = std::make_unique<Game>(g);
        apply_command(*experiment,{Kind::experiment_enter});
        auto draw_tools = [&] { screen.draw(*experiment,r,1152,768); };
        draw_tools();
        CHECK(click(30,30).empty() && screen.popup == 9);
        draw_tools();
        CHECK(click(60,50).empty() && screen.popup == 12);
        draw_tools();
        const auto cmd = click(150,50).at(0);
        CHECK(cmd.kind == Kind::experiment_select_tool && cmd.value == 1 && cmd.subtype == i16{0});
    }
    open(Window::map);
    draw();
    CHECK(click(50,312).at(0).kind == Kind::yard_mode);
    CHECK(click(235,303).at(0).value == 8);
    CHECK(click(305,330).at(0).window == Window::behavior);
    CHECK(click(412,330).at(0).kind == Kind::help);
    overlay(Window::map,14001,screen.map_x,screen.map_y+2*(211-44));
    const auto center = click(100,100);
    CHECK(center.size() == 1 && center[0].kind == Kind::center_tile && !center[0].double_click);
    for (int plane : {2,3,1}) {
        const auto queue = click(plane == 1 ? 90 : plane == 2 ? 130 : 160,312);
        CHECK(queue.size() == 1 && queue.front().kind == Kind::plane);
        dispatch(g,queue);
        draw();
        CHECK(screen.large_map && screen.plane.raw() == plane);
        if (plane != 1) {
            CHECK(screen.map_x == 2*(30+2+128));
            const auto row = static_cast<std::size_t>(screen.map_y*screen.width);
            CHECK(screen.frame.at(row+64) == r.colour(15));
            CHECK(screen.frame.at(row+1087) == r.colour(15));
        }
    }
    for (auto window : {Window::behavior,Window::caste}) {
        open(window);
        draw();
        if (window == Window::behavior) overlay(window,4601,2*(56+42),2*(6+22));
        else overlay(window,4621,2*(56+37),2*(6+19));
    }
    open(Window::history);
    draw();
    page.page = Page::history;
    page.draw(screen,g,r);
    overlay(Window::history,16001,page.x+2*47,page.y+2*40);
    apply_command(g,{Kind::window_close});
    open(Window::info);
    page.page = Page::info;
    page.draw(screen,g,r);
    const auto card = screen.frame;
    page.page = Page::help;
    page.help = Window::info;
    page.draw(screen,g,r);
    CHECK(screen.frame == card);
    apply_command(g,{Kind::window_close});
    open(Window::edit);
    // YellowHelp has three self-contained pictures in WIN 26.
    page.help = Window::player_help;
    for (int id : {4501,4503,4505}) {
        auto player = std::make_unique<Game>(g);
        player->player.mode = i16::wrap(id == 4505 ? 1 : 0);
        player->player.type = i16::wrap(id == 4503 ? 0x40 : 0);
        page.draw(screen,*player,r);
        const auto& image = std::get<resources::Picture>(r.ui(2,static_cast<short>(id))).image;
        const int w = image.width+4;
        CHECK(page.scale == 2 && page.pixels.size() == static_cast<std::size_t>(w*(image.height+4)));
        for (int j = 0; j < image.height; ++j)
            for (int i = 0; i < image.width; ++i) {
                const auto ink = image.pixels.at(static_cast<std::size_t>(j*image.width+i));
                if (ink != 255)
                    CHECK(page.pixels.at(static_cast<std::size_t>((j+2)*w+i+2)) == r.colour(ink));
            }
    }
    for (int mode = 0; mode < 4; ++mode) {
        apply_command(g,{Kind::yard_mode,i16::wrap(mode)});
        const auto token = g.view.advice.first+3;
        g.view.edit_message = token;
        g.view.map_message = token;
        draw();
        CHECK(occurrences(screen.logical,576,r,ui_string(r,1020,3),15,0,2) == 1);
        overlay(Window::yard,7011,2*(screen.left-3),2*(screen.top+213));
    }
}

static void history(Game& g, const render::Renderer& r) {
    for (int i = 0; i < 600; ++i) {
        CHECK(begin_pass(g));
        finish_pass(g);
        g.audio.requests.clear();
    }
    CHECK(g.history.count > 1);
    Screen screen;
    screen.draw(g,r,1152,768);
    apply_command(g,{Kind::open_view,0,0,Window::history});
    Panel page;
    page.page = Page::history;
    page.draw(screen,g,r);
    for (int id : {0,1,2,4}) {
        const auto& b = page.buttons.at(static_cast<std::size_t>(id));
        const auto hit = page.hit(page.x+page.scale*(b.x+b.w/2),page.y+page.scale*(b.y+b.h/2));
        CHECK(hit && *hit == id);
        apply_command(g,b.choice.command);
    }
    // graphColors in selection order, HistGraphStrs in the original paired order.
    constexpr int inks[] = {3,6,9,5};
    constexpr int labels[] = {0,5,1,2};
    for (bool held : {false,true}) {
        page.inspecting = held;
        page.draw(screen,g,r);
        // Original slot order matters. Later lines may overpaint an earlier
        // endpoint or part of its label. Compare the entire last segment.
        std::vector<render::Pixel> expected(324*201,r.colour(0));
        render::Canvas c(324,201,expected);
        for (int i = 3; i >= 0; --i) {
            const auto series = g.history.graphs[3-i16::wrap(i)];
            const auto plot = history_plot(g,series,111);
            const auto name = held ? std::to_string(plot.values[63].raw()) :
                                     ui_string(r,1050,static_cast<std::size_t>(labels[i]));
            const int x = 6+63*247/64+3-i, y = 143-plot.heights[63].raw();
            const auto ink = r.colour(inks[i]);
            c.line(6+62*247/64+3-i,143-plot.heights[62].raw(),x,y,ink);
            const int w = r.width(name,3);
            c.fill(x-1,y-5,w+2,11,ink);
            c.fill(x,y-4,w,9,r.colour(0));
            r.text(c,x,y-4,name,ink,3);
        }
        for (int y = 24; y < 151; ++y) {
            const int start = y*324+248;
            CHECK(std::equal(expected.begin()+start,expected.begin()+start+69,page.pixels.begin()+start));
        }
    }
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
        if (p.bitmap == 17000) {
            const auto& picture = std::get<resources::Picture>(renderer.ui(2,17000)).image;
            const auto& control = panel.buttons.at(0);
            const int w = control.w+3;
            CHECK(panel.scale == 2 && panel.x == (screen.width-2*w)/2);
            CHECK(w == renderer.width(ui_string(renderer,11002,2),4)+8+9);
            CHECK(control.y == picture.height+3*renderer.height(4)+5);
            CHECK(panel.hit(panel.x+10,panel.y+control.y*2) == 0);
            CHECK(occurrences(panel.pixels,w,renderer,ui_string(renderer,1010,14),15,12,3) == 1);
            for (int y = 0; y < picture.height; ++y)
                for (int x = 0; x < picture.width; ++x) {
                    const auto ink = picture.pixels.at(static_cast<std::size_t>(y*picture.width+x));
                    const int px = panel.x+2*((w-9-picture.width)/2+5+x), py = panel.y+2*(4+y);
                    for (int j : {0,1}) for (int i : {0,1})
                        CHECK(screen.frame.at(static_cast<std::size_t>((py+j)*1152+px+i)) == renderer.colour(ink));
                }
        }
    }
    CHECK(replies.pictures.size()==56 && replies.pictures.front().strings == 11000);
    CHECK(replies.pictures.back().strings == 11112);
    panel.wait = {9100,1010,23,0};
    panel.draw(screen,g,renderer);
    CHECK(panel.pixels.size() == 204*165);
    CHECK(occurrences(panel.pixels,204,renderer,ui_string(renderer,1010,23),1,14,4) == 1);
    g.input = nullptr;
}

int main(int argc, char**) try {
    const auto* assets = std::getenv("SIMANT_ASSETS");
    if (!assets || !*assets) return 77;
    const oracle::Data data(assets);
    const auto font = resources::read_font(assets, 1);
    const auto font2 = resources::read_font(assets, 2);
    const auto font3 = resources::read_font(assets, 3);
    const render::Renderer renderer(data.graphics, data.shared, font, font2, font3);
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
    presentation(*sample,renderer);
    *sample = g;
    history(*sample,renderer);
    *sample = g;
    lessons(*sample,renderer);
    Screen screen;
    screen.draw(g, renderer, 960, 640);
    auto small = screen.cells;
    screen.draw(g, renderer, 1337, 891);
    CHECK(screen.cells.columns > small.columns && screen.cells.rows > small.rows);
    std::vector<Command> queue;
    screen.click(queue, screen.edit_left*screen.zoom, 0, false);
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
    screen.click(queue, screen.edit_left*screen.zoom, screen.bar_y*screen.zoom-1, false);
    CHECK(queue.at(0).value == 0 && queue.at(0).y == 63);
    dispatch(g, queue);
    queue.clear();
    const auto& surface = button(screen,Kind::plane,1);
    screen.click(queue,surface.left*screen.zoom,surface.y*screen.zoom,false);
    dispatch(g, queue);
    CHECK(g.view.plane == 1);
    auto press = [&](Kind kind, i16 value = 0) {
        screen.draw(g, renderer, 1152, 768);
        queue.clear();
        const auto& b = button(screen,kind,value);
        screen.click(queue,b.left*screen.zoom,b.y*screen.zoom,false);
        CHECK(queue.size() == 1 && queue.front().kind == kind && queue.front().value == value);
        dispatch(g, queue);
        CHECK(begin_pass(g));
        finish_pass(g);
    };
    press(Kind::yard_mode);
    CHECK(g.schedule.open(Window::yard));
    press(Kind::yard_mode,1);
    CHECK(g.view.yard_mode == 1);
    press(Kind::yard_mode,2);
    CHECK(g.view.yard_mode == 2);
    press(Kind::return_patch);
    CHECK(g.schedule.open(Window::map) && g.schedule.windows.front() == Window::edit);
    for (auto window : {Window::behavior, Window::caste}) {
        apply_command(g, {Kind::open_view, 0, 0, window});
        screen.draw(g, renderer, 1152, 768);
        queue.clear();
        const auto t = screen.triangle;
        screen.click(queue,(t.x+t.w/2)*screen.zoom,t.y*screen.zoom,false);
        dispatch(g, queue);
        const auto& a = window == Window::behavior ? g.controls.activity : g.controls.caste;
        CHECK(!a.automatic && a.levels[0] == u16{65535});
        queue.clear();
        screen.click(queue,t.x*screen.zoom,(t.y+t.h-1)*screen.zoom,false);
        dispatch(g, queue);
        CHECK(a.levels[1] == u16{65535});
        queue.clear();
        screen.click(queue,(t.x+t.w/2)*screen.zoom,(t.y+t.h*2/3)*screen.zoom,false);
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
