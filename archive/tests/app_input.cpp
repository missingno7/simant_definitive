#include "../reference/src/session_internal.hpp"
#include <algorithm>
#include <cstdlib>

#include "check.hpp"
#include "simant/oracle/scenario.hpp"
#include "panels.hpp"
#include "simant/tutorial.hpp"
#include "simant/observe.hpp"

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
    // AntMenu chooses a different WIN and command table for each player mode.
    auto context = [&](short id,std::size_t count) {
        const auto& pic = std::get<resources::Picture>(renderer.ui(2,id)).image;
        const auto& first = screen.buttons.at(0);
        const int x = first.left-3, y = first.y-3;
        CHECK(screen.buttons.size() == count);
        for (int j = 0; j < pic.height; ++j)
            for (int i = 0; i < pic.width; ++i) {
                const auto ink = pic.pixels.at(static_cast<std::size_t>(j*pic.width+i));
                if (ink != 255)
                    CHECK(screen.logical.at(static_cast<std::size_t>((y+j)*screen.logical_width+x+i)) ==
                          renderer.colour(ink));
            }
        CHECK(screen.buttons.back().cmd.window == Window::player_help);
    };
    context(4500,6);
    CHECK(screen.buttons.at(0).cmd.value == 5 && screen.buttons.at(1).cmd.value == 10);
    auto modified = [&](Modifiers mods) {
        const auto b = screen.buttons.at(1);
        queue.clear();
        screen.click(queue,b.left*screen.zoom,b.y*screen.zoom,false,false,mods);
        CHECK(queue.size() == 2);
        bind(queue.back());
        return queue.back();
    };
    auto recruit = modified({true,false,false});
    CHECK(recruit.kind == Kind::recruit && recruit.value == 1000);
    const auto player = g.player;
    g.player.type = 0x40;
    g.player.nest_started = 0;
    draw();
    click(410,410,true,true);
    draw();
    context(4502,3);
    CHECK(button(screen,Kind::queen_drop_or_lift).y < button(screen,Kind::queen_become_worker).y);
    g.player.mode = 1;
    draw();
    context(4504,4);
    CHECK(modified({false,true,false}).kind == Kind::spider_laser_toggle);
    g.player = player;
    draw();
    screen.click(queue,410,410,true,true,{false,false,true});
    draw();
    screen.menu.reset();
    draw();
    click(screen.map_x,screen.map_y);
    CHECK(queue.back().kind == Kind::center_tile);
    Panel panel;
    auto show = [&](Page page) {
        panel.page = page;
        if (page != Page::tools || !panel.submenu) panel.focus = 0;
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
    for (int i = 0; i < 6; ++i) {
        panel.column = i;
        show(Page::menu);
    }
    for (auto page : {Page::scents,Page::cheats,Page::decision,
                      Page::overwrite,Page::save,Page::load,Page::end,Page::score,Page::population,
                      Page::minimap,Page::history,Page::about}) show(page);
    CHECK_FAULT(show(Page::inspect)); // MagnifyMenu returns before win_Open on empty Life.
    g.schedule.inspection = Schedule::Inspection{1101,1,i16{3},1};
    show(Page::inspect);
    g.schedule.inspection.reset();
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
        CHECK(control_labels(g,window == Window::caste ? AllocationKind::caste : AllocationKind::behavior)[0] == 100);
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
    const auto content = WindowArt(renderer,5).box(2);
    auto link = panel.hit(panel.x+(content.x+40)*panel.scale,panel.y+(content.y+51)*panel.scale);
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
    for (i16 card = 127; card <= 179; ++card) {
        apply_command(g,{Kind::info_follow_link,card});
        show(Page::info);
        const auto article = information(g);
        CHECK(!article.title.text.empty());
        if (card == 129) {
            CHECK(!availability(g,{Kind::info_follow_link,2}).allowed());
            CHECK(std::ranges::any_of(article.links, [](const ArticleLink& option) {
                return option.command.kind == Kind::info_follow_link && option.command.value == 2 &&
                       option.label == "Missing encyclopedia card 2";
            }));
        }
        if (card == 160) {
            CHECK(article.illustrations.size() == 1 && article.illustrations.front().key == 21004);
            CHECK(article.paragraphs.size() == 1 && article.paragraphs.front().ref.key == 212);
        }
        std::vector<i16> popups;
        for (const auto& b : panel.buttons) {
            const auto& choice = b.choice.command;
            if (choice.kind == Kind::info_follow_link) CHECK(availability(g,choice).allowed());
            if (choice.kind == Kind::info_popup) popups.push_back(choice.value);
            if (choice.kind == Kind::window_close) continue;
            if (!std::ranges::any_of(article.links, [&](const ArticleLink& option) {
                    return option.command.kind == choice.kind && option.command.value == choice.value &&
                           (choice.kind != Kind::info_popup || (option.definition && !option.definition->text.empty()));
                }))
                throw Fault("missing semantic link on card " + std::to_string(card.raw()) +
                            " to " + std::to_string(choice.value.raw()));
        }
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
    CHECK(tools.size() == 8);
    for (int i = 1; i <= 6; ++i) {
        panel.focus = i;
        CHECK(panel.expand_tool());
        show(Page::tools);
        tools.insert(tools.end(),panel.buttons.begin()+8,panel.buttons.end());
    }
    CHECK(tools.size() == 23); // eight top-level choices and fifteen subtypes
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
    CHECK(g.yard.selected[0] == 4 && g.yard.selected[1] == 3);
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

// Compare complete menu glyphs and unobscured bitmap regions at WIN origins.
// Use the original bytes as expectations only, never as application inputs.
static void panels(Game& g,const render::Renderer& r) {
    Screen screen;
    screen.draw(g,r,1152,768);
    Panel p;
    const auto rng = g.sim.state();
    const auto tick = g.schedule.clock.tick;
    auto draw = [&](Page page,int ticks = 0) {
        p.page = page;
        p.draw(screen,g,r,ticks);
        CHECK(g.sim.state() == rng && g.schedule.clock.tick == tick);
    };
    auto match = [&](int x,int y,int w,int h,auto paint) {
        std::vector<render::Pixel> expected(static_cast<std::size_t>(w*h));
        paint(render::Canvas(w,h,expected));
        for (int j = 0; j < h; ++j) {
            for (int i = 0; i < w; ++i) {
                const int pos = (p.y+(y+j)*p.scale)*screen.width+p.x+(x+i)*p.scale;
                if (screen.frame.at(static_cast<std::size_t>(pos)) != expected.at(static_cast<std::size_t>(j*w+i))) {
                    std::fprintf(stderr,"page %d mismatch at %d,%d\n",static_cast<int>(p.page),x+i,y+j);
                    return false;
                }
            }
        }
        return true;
    };
    auto text = [&](int x,int y,const std::string& s,int ink,int paper,int font = 0) {
        CHECK(match(x,y,r.width(s,font),r.height(font),[&](render::Canvas c) {
            c.fill(0,0,c.width,c.height,r.colour(paper));
            r.text(c,0,0,s,r.colour(ink),font);
        }));
    };
    auto image = [&](short id,int x,int y,int w,int h) {
        CHECK(match(x,y,w,h,[&](render::Canvas c) { r.picture(c,0,0,id); }));
    };
    const auto& m = std::get<resources::Menu>(r.ui(6,0));
    CHECK(m.titles.strings.size() == 5 && r.width("M",0) == 8 && r.height(0) == 14);
    auto string = [](const resources::Bytes& b) { return std::string(b.begin(),b.end()); };
    const auto& o = g.controls;
    const std::array flags{o.autotrack,o.music,o.effects,o.picture_dialogs,o.messages,o.silly};
    int left = 0;
    for (std::size_t col = 0; col < 5; ++col) {
        draw(Page::menu);
        CHECK(p.column == static_cast<int>(col));
        text(left,1,string(m.titles.strings.at(col)),14,7);
        CHECK(p.menu_title(left*p.scale,p.scale));
        left += r.width(string(m.titles.strings.at(col)),0)+24;
        const auto& rows = m.items.at(col).strings;
        const int x = p.buttons.front().x;
        int n = 0;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            auto s = string(rows.at(i));
            const int y = 22+14*static_cast<int>(i);
            if (s == "---") {
                CHECK(!p.hit(x*p.scale,y*p.scale));
                text(x,y," "+std::string(static_cast<std::size_t>(p.buttons.front().w/8-2),'-')+" ",7,14);
                continue;
            }
            if (col == 3 && flags.at(i)) s[0] = 16;
            if (col == 4 && !i) s = g.clocks.paused ? " Unpause" : " Pause";
            if (col == 4 && i >= 2 && g.clocks.speed.raw() == static_cast<int>(i)-2) s[0] = 16;
            text(x,y,s,n == 0 ? 14 : 7,n == 0 ? 7 : 14);
            CHECK(p.hit(x*p.scale,y*p.scale) == n);
            ++n;
        }
        CHECK(static_cast<int>(p.buttons.size()) == n);
        p.next_title(1);
    }
    draw(Page::menu);
    CHECK(p.selected().page == Page::cheats);
    draw(Page::cheats);
    CHECK(p.buttons.size() == 30);
    text(0,1,string(m.titles.strings.front()),7,14);
    text(p.buttons.front().x,22," Add black ants",14,7);
    CHECK(p.buttons.back().choice.command.cheat == Cheat::colony_health_toggle);
    draw(Page::scents);
    image(6000,48,148,85,3);
    CHECK(p.buttons.size() == 6 && p.buttons.front().choice.command.value == -1);
    draw(Page::tools);
    image(5000,46,23,97,3);
    CHECK(p.buttons.at(1).choice.page == Page::tools);
    p.focus = 1;
    CHECK(p.expand_tool());
    draw(Page::tools);
    CHECK(match(139,43,49,29,[&](render::Canvas c) {
        r.picture(c,0,0,5001);
        for (int j = 0; j < 14; ++j)
            for (int i = 0; i < 48; ++i) r.invert(c,i,j);
    }));
    CHECK(p.selected().command.subtype == i16{0});
    p = Panel{};
    for (auto page : {Page::save,Page::load}) {
        p.occupied[3] = true;
        draw(page);
        CHECK(p.select_slot(3));
        draw(page);
        const int delta = page == Page::save ? 0 : 35;
        image(109,206,80-delta,15,13);
        image(111,206,197-delta,15,13);
        const auto& cancel = p.buttons.back();
        CHECK(cancel.x == 133 && cancel.y == 267-delta);
        text(133+(91-48)/2,267-delta+7,WindowArt(r,22).text(20),3,15);
        text(17,82-delta+3*14,"D.ANT",15,1);
        CHECK(p.buttons.at(16).choice.command.value == 3);
    }
    p.focus = 0;
    draw(Page::overwrite);
    text(8,14,"OVERWRITE",4,15);
    text(24,28,"D.ANT",4,15);
    CHECK(p.selected().command.value == 1);
    draw(Page::decision);
    text(7+(91-80)/2,139,WindowArt(r,33).text(3),7,14);
    const auto prompt = string(std::get<resources::Text>(r.ui(10,130)).text);
    text(39,9,prompt.substr(0,prompt.find(" game")),15,12,4);
    p.message = "SimAnt";
    draw(Page::message);
    text(16,14,p.message,4,15);
    text(8,42,"Continue",4,12);
    draw(Page::about);
    image(3000,1,1,320,61);
    image(3001,34,62,254,109);
    draw(Page::about,90);
    image(3000,1,1,320,61);
    CHECK(occurrences(p.pixels,322,r,ui_string(r,1700,0),15,12,4) == 1);
    screen.draw(g,r,1152,768,Window::map);
    draw(Page::population);
    CHECK(p.x == (30+515-2-185)*2);
    CHECK(p.y == ((screen.bar_y-324)/2+276-1-144)*2);
    image(14002,2,1,88,142);
    screen.draw(g,r,1152,768);
    draw(Page::score);
    image(13000,3,3,312,44);
    CHECK(occurrences(p.pixels,318,r,ui_string(r,1010,14),15,12,3) == 1);
    g.schedule.inspection = Schedule::Inspection{1101,1,i16{3},1};
    p.anchor = Box{200,100,16,16};
    draw(Page::inspect);
    CHECK(p.x == 216*p.scale && p.y == 84*p.scale);
    image(4510,1,1,3,85);
    CHECK(occurrences(p.pixels,83,r,ui_string(r,1102,3),6,12,2) == 1);
    p.anchor.reset();
    g.view.info_card = 128;
    draw(Page::info);
    image(150,6,48,102,116);
    image(21005,2,199,320,20);
    g.view.info_card = 130;
    p.popup = 910;
    draw(Page::popup);
    image(200,68,109,184,89);
    const auto definition = string(std::get<resources::Text>(r.ui(10,910)).text);
    CHECK(occurrences(p.pixels,324,r,definition.substr(0,definition.find(' ')),15,0,5) == 1);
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
        g.audio.clear();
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
    std::vector<Request> pictures;
    u16 notice(const Request& p) override {
        CHECK(p.kind == RequestKind::lesson && p.waits && !p.content.text.empty());
        CHECK(p.choices.size() == 1 && p.choices.front().meaning == Answer::proceed);
        pictures.push_back(p);
        return 2;
    }
    Command relocate(const Game&, const Request&) override { throw Fault("unexpected relocation"); }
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
        if (p.illustration.key == 17000) {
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
    CHECK(replies.pictures.size()==56 && (replies.pictures.front().content.ref.key >> 16) == 11000);
    CHECK((replies.pictures.back().content.ref.key >> 16) == 11112);
    panel.wait = Request{RequestKind::death};
    panel.wait.illustration.key = 9100;
    panel.wait.content = content_text(g, Topic::prompt, 1010, 23);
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
    const auto font4 = resources::read_font(assets, 4);
    const auto bios = resources::read_bios_font(assets);
    const render::Renderer renderer(data.graphics, data.shared, font, font2, font3, font4, bios);
    Game g;
    data.prepare(g);
    SessionSeeds seeds{12345, 305419896, {}};
    seeds.startup_ticks[0] = 2;
    seeds.startup_ticks[1] = 3;
    seeds.startup_ticks[2] = 4;
    start_quick(g, seeds);
    auto sample = std::make_unique<Game>(g);
    controls(*sample,renderer,argc > 1);
    // Shipped MENU has no disabled entries. Exercise both high-bit paths
    // on a private copy without changing the table used for catalogue coverage.
    {
        auto shared = data.shared;
        for (auto& record : shared.records) {
            if (record.key.kind != 6 || record.key.id != 0) continue;
            auto& m = std::get<resources::Menu>(record.value);
            m.titles.strings.at(1).front() |= 0x80;
            m.items.at(0).strings.at(2).front() |= 0x80;
        }
        const render::Renderer disabled(data.graphics,shared,font,font2,font3,font4,bios);
        Screen under;
        under.draw(g,disabled,1152,768);
        Panel menu;
        menu.page = Page::menu;
        menu.draw(under,g,disabled);
        CHECK(menu.buttons.size() == 5 && !menu.hit(16,100));
        CHECK(occurrences(menu.pixels,576,disabled," New",12,14,0) == 1);
        CHECK(!menu.menu_title(130,4));
        menu.next_title(1);
        CHECK(menu.column == 2);
    }
    *sample = g;
    panels(*sample,renderer);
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
    CHECK(queue.size() == 2 && queue[0].kind == Kind::walk && queue[1].kind == Kind::interact);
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
    screen.click(queue, 610, 415, true, true, {false,false,true});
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
