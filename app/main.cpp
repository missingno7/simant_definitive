#include "panels.hpp"
#include "sound.hpp"
#include "simant/view_commands2.hpp"
#include "simant/oracle/json.hpp"
#include "simant/oracle/scenario.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>

namespace simant::app {
namespace {

struct Options {
    std::string assets, script, dump, panel, audio_dump, snapshots;
    std::filesystem::path saves{"saves"};
    bool help{};
    std::optional<std::pair<u16, u32>> seeds;
    bool audio = true;
    std::uint32_t frames{};
    std::vector<std::uint32_t> cadence{1};
};

std::uint32_t number(std::string_view s, std::uint32_t max = UINT32_MAX) {
    std::uint32_t n{};
    const auto [end, ec] = std::from_chars(s.data(), s.data()+s.size(), n);
    if (ec != std::errc{} || end != s.data()+s.size() || n > max)
        throw Fault("invalid number: " + std::string(s));
    return n;
}

Options parse(int argc, char** argv) {
    Options o;
    if (const char* path = std::getenv("SIMANT_ASSETS")) o.assets = path;
    for (int i = 1; i < argc; ++i) {
        const std::string key = argv[i];
        if (key == "--no-audio") { o.audio = false; continue; }
        if (key == "--help") {
            o.help = true;
            return o;
        }
        if (++i == argc) throw Fault("missing value for " + key);
        std::string_view v = argv[i];
        if (key == "--assets") o.assets = v;
        else if (key == "--saves") o.saves = v;
        else if (key == "--script") o.script = v;
        else if (key == "--dump-frame") o.dump = v;
        else if (key == "--dump-panel") o.panel = v;
        else if (key == "--dump-audio") o.audio_dump = v;
        else if (key == "--snapshot") o.snapshots = v;
        else if (key == "--frames") {
            o.frames = number(v);
            if (!o.frames) throw Fault("--frames must be positive");
        } else if (key == "--seeds") {
            const auto comma = v.find(',');
            if (comma == v.npos) throw Fault("expected --seeds S,R");
            o.seeds.emplace(u16::wrap(number(v.substr(0, comma), UINT16_MAX)),
                            u32::wrap(number(v.substr(comma+1))));
        } else if (key == "--cadence") {
            o.cadence.clear();
            for (;;) {
                const auto comma = v.find(',');
                o.cadence.push_back(number(v.substr(0, comma)));
                if (comma == v.npos) break;
                v.remove_prefix(comma+1);
            }
            if (std::ranges::max(o.cadence) == 0) throw Fault("--cadence never advances");
        } else throw Fault("unknown option: " + key);
    }
    if (!o.audio_dump.empty() && (!o.audio || o.script.empty()))
        throw Fault("--dump-audio requires --script and cannot be combined with --no-audio");
    if (!o.panel.empty() && (o.dump.empty() || o.script.empty()))
        throw Fault("--dump-panel requires --script and --dump-frame");
    if (o.assets.empty()) throw Fault("missing SIMANT.CFG: supply --assets DIR or SIMANT_ASSETS");
    return o;
}

void check(bool ok) {
    if (!ok) throw Fault(std::string("SDL3: ") + SDL_GetError());
}

void key(std::vector<Command>& queue, const SDL_KeyboardEvent& e, bool yard) {
    if (!yard) switch (e.key) {
    case SDLK_LEFT: queue.push_back({Kind::scroll, -1}); return;
    case SDLK_RIGHT: queue.push_back({Kind::scroll, 1}); return;
    case SDLK_UP: queue.push_back({Kind::scroll, 0, -1}); return;
    case SDLK_DOWN: queue.push_back({Kind::scroll, 0, 1}); return;
    default: break;
    }
    if (e.repeat) return;
    if (e.key >= SDLK_1 && e.key <= SDLK_3)
        queue.push_back({Kind::plane, i16::wrap(e.key-SDLK_1+1)});
    if (e.key >= SDLK_F1 && e.key <= SDLK_F4)
        queue.push_back({Kind::speed, i16::wrap(e.key-SDLK_F1)});
    if (e.key == SDLK_TAB) queue.push_back({Kind::switch_primary});
    if (e.key == SDLK_SPACE) queue.push_back({Kind::pause});
    if (e.key == SDLK_HOME) queue.push_back({Kind::focus_player, 1});
    if (e.key == SDLK_Y) queue.push_back({yard ? Kind::return_patch : Kind::yard_mode});
    if (!yard && e.key == SDLK_B) queue.push_back({Kind::open_view, 0, 0, Window::behavior});
    if (!yard && e.key == SDLK_C) queue.push_back({Kind::open_view, 0, 0, Window::caste});
    if (e.key == SDLK_S) queue.push_back({Kind::silly});
}

void present(SDL_Window* window, Screen& screen, const Game& g, const render::Renderer& renderer,
             Panel* panel = nullptr, int ticks = 0) {
    auto* surface = SDL_GetWindowSurface(window);
    check(surface != nullptr);
    if (panel) {
        screen.width = surface->w;
        screen.height = surface->h;
        screen.frame.resize(static_cast<std::size_t>(surface->w)*static_cast<unsigned>(surface->h));
        panel->draw(screen,g,renderer,ticks);
    } else {
        const auto title = caption(g,renderer);
        if (title != SDL_GetWindowTitle(window)) check(SDL_SetWindowTitle(window,title.c_str()));
        screen.draw(g, renderer, surface->w, surface->h);
    }
    check(SDL_LockSurface(surface));
    const bool ok = SDL_ConvertPixels(surface->w, surface->h, SDL_PIXELFORMAT_RGBA32,
        screen.frame.data(), surface->w*4, surface->format, surface->pixels, surface->pitch);
    SDL_UnlockSurface(surface);
    check(ok);
    check(SDL_UpdateWindowSurface(window));
}

void dump(const Screen& screen, const std::string& path) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << screen.width << ' ' << screen.height << "\n255\n";
    for (const auto& pixel : screen.frame) out.write(reinterpret_cast<const char*>(&pixel), 3);
    out.close();
    if (!out) throw Fault("cannot write frame " + path);
}

constexpr double ticks_per_ns = 14318180.0 / (12*65536*1e9);

struct CloseApplication {};

struct Dialogs final : SessionInput {
    SDL_Window* window;
    Screen& screen;
    const render::Renderer& renderer;
    Game& game;
    const Options& options;
    const SessionSeeds& seeds;
    bool live;
    Sound* sound{};
    bool captured{};
    bool interrupted{};
    u16 elapsed{};
    bool requested_quit{};

    Dialogs(SDL_Window* w, Screen& s, const render::Renderer& r, Game& g,
            const Options& o, const SessionSeeds& start, bool interactive)
        : window(w), screen(s), renderer(r), game(g), options(o), seeds(start), live(interactive) {}

    Choice ask(Panel& panel, u16 limit = 0, const Progress& advance = {}) {
        if (sound) sound->submit(game);
        const auto start = SDL_GetTicksNS();
        std::uint32_t played = 0;
        interrupted = true;
        elapsed = 0;
        bool redraw = true;
        for (;;) {
            auto ticks = static_cast<std::uint32_t>(static_cast<double>(SDL_GetTicksNS()-start)*ticks_per_ns);
            if (live) {
                if (limit) ticks = std::min(ticks, static_cast<std::uint32_t>(limit.raw()));
                if (advance) {
                    advance(u16::wrap(ticks));
                    if (sound) sound->submit(game);
                } else if (sound) sound->wait(game, u32::wrap(ticks-played), limit != 0);
                played = ticks;
            }
            if (redraw || ((limit || panel.page == Page::about) && ticks != elapsed.raw())) {
                present(window,screen,game,renderer,&panel,static_cast<int>(ticks));
                if (!captured && ((options.panel == "picture" && panel.page == Page::picture && panel.wait.illustration.key) ||
                                  (options.panel == "end" && panel.page == Page::end))) {
                    dump(screen, options.dump);
                    captured = true;
                }
                redraw = false;
            }
            if (!live || (limit && ticks >= limit.raw())) {
                elapsed = limit;
                return panel.escape();
            }
            elapsed = u16::wrap(std::min(ticks,65535u));
            SDL_Event e;
            if (!SDL_WaitEventTimeout(&e, 16)) continue;
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                if (panel.page == Page::chooser && (!game.schedule.started || game.schedule.end_chooser))
                    return panel.escape();
                requested_quit = true;
                return panel.escape();
            }
            if (e.type == SDL_EVENT_WINDOW_RESIZED || e.type == SDL_EVENT_WINDOW_EXPOSED) redraw = true;
            if (e.type == SDL_EVENT_MOUSE_BUTTON_UP) {
                if (panel.page == Page::help && panel.help != Window::player_help) return panel.escape();
                if (panel.inspecting) {
                    panel.inspecting = false;
                    redraw = true;
                }
            }
            if (e.type == SDL_EVENT_KEY_DOWN) {
                const auto k = e.key.key;
                if (k == SDLK_ESCAPE) return panel.escape();
                if (k == SDLK_DOWN || k == SDLK_RIGHT || k == SDLK_TAB || k == SDLK_UP || k == SDLK_LEFT) {
                    if ((k == SDLK_LEFT || k == SDLK_RIGHT) && !panel.titles.empty()) {
                        panel.next_title(k == SDLK_LEFT ? -1 : 1);
                        redraw = true;
                        continue;
                    }
                    const auto step = panel.move(k == SDLK_LEFT || k == SDLK_UP ? -1 : 1);
                    if (panel.page != Page::picture && game.schedule.started && !game.schedule.deadline && !modal_window(game))
                        submit(game,step);
                    redraw = true;
                    continue;
                }
                if (e.key.repeat) continue;
                if (k >= SDLK_A && k <= SDLK_H && panel.select_slot(static_cast<int>(k-SDLK_A))) {
                    redraw = true;
                    continue;
                }
                if (panel.page == Page::chooser && k >= SDLK_1 && k <= SDLK_4) {
                    panel.focus = static_cast<int>(k-SDLK_1);
                    return panel.selected();
                }
                if (k == SDLK_RETURN || k == SDLK_SPACE) {
                    if (panel.expand_tool()) { redraw = true; continue; }
                    return panel.selected();
                }
                if (limit) return panel.escape();
            }
            if (e.type == SDL_EVENT_MOUSE_MOTION) {
                if (panel.menu_title(static_cast<int>(e.motion.x),static_cast<int>(e.motion.y))) {
                    redraw = true;
                    continue;
                }
                const auto hit = panel.hit(static_cast<int>(e.motion.x),static_cast<int>(e.motion.y));
                if (hit && *hit != panel.focus) {
                    panel.focus = *hit;
                    redraw = true;
                }
            }
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                const int px = static_cast<int>(e.button.x), py = static_cast<int>(e.button.y);
                if (panel.menu_title(px,py)) { redraw = true; continue; }
                if (auto hit = panel.hit(px,py)) {
                    panel.focus = *hit;
                    if (panel.expand_tool()) { redraw = true; continue; }
                    return panel.selected();
                }
                if (panel.page == Page::minimap) {
                    const int w = game.view.plane == 1 ? 512 : 256;
                    const int x = (px-panel.x)/panel.scale - (536-w)/2;
                    const int y = (py-panel.y)/panel.scale - 46;
                    if (x >= 0 && x < w && y >= 0 && y < 256) {
                        Command c{Kind::center_tile,i16::wrap(x/4),i16::wrap(y/4)};
                        c.plane = game.view.plane;
                        return {Page::play,c};
                    }
                }
                if (panel.page == Page::menu || panel.page == Page::tools || panel.page == Page::scents ||
                    panel.page == Page::cheats || limit || e.button.button == SDL_BUTTON_RIGHT) return panel.escape();
            }
        }
    }

    u16 notice(const Request& p) override { return animation(p, {}); }

    u16 animation(const Request& p, const Progress& advance) override {
        Panel panel;
        panel.page = Page::picture;
        panel.wait = p;
        if (!live) std::cout << "picture " << p.illustration.key.raw() << " strings " << (p.content.ref.key >> 16).raw()
                             << " ticks " << p.ticks.raw() << '\n';
        ask(panel,p.ticks,advance);
        if (!live) return p.ticks;
        return std::max(elapsed,u16{1});
    }

    Command relocate(const Game& g, const Request& request) override {
        if (request.kind != RequestKind::relocate || !live)
            throw Fault("SpecialXfer requires a scripted patch selection");
        interrupted = true;
        screen.menu.reset();
        for (;;) {
            present(window,screen,g,renderer);
            SDL_Event e;
            if (!SDL_WaitEvent(&e)) check(false);
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
                throw CloseApplication{};
            if (e.type != SDL_EVENT_MOUSE_BUTTON_DOWN) continue;
            std::vector<Command> q;
            screen.click(q,static_cast<int>(e.button.x),static_cast<int>(e.button.y),false);
            if (!q.empty() && q.back().kind == Kind::yard_relocate_after_death) return q.back();
        }
    }

    void message(std::string text,bool saved = false) {
        Panel panel;
        panel.page = Page::message;
        panel.message = std::move(text);
        panel.saved = saved;
        ask(panel);
    }

    std::filesystem::path file(int index) const {
        if (index < 0 || index >= 8) throw Fault("invalid save slot");
        return options.saves/(std::string(1,static_cast<char>('A'+index))+".ANT");
    }

    void transfer(Command c, bool answered) {
        namespace fs = std::filesystem;
        const auto path = file(c.value.raw());
        SaveBytes bytes;
        c.buffer = &bytes;
        c.file_select = true;
        c.prompt_answered = answered;
        // A short read can partially replace the recipient. Publish a candidate
        // only after the transfer and, for Save, the disk write both succeed.
        auto candidate = std::make_unique<Game>(game);
        if (c.kind == Kind::load) {
            if (!candidate->schedule.started) c.startup = seeds;
            std::ifstream in(path,std::ios::binary);
            if (!in) throw Fault("Cannot open "+path.string());
            bytes.assign(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());
            if (in.bad()) throw Fault("Cannot read "+path.string());
            submit(*candidate,c);
        } else {
            submit(*candidate,c);
            fs::create_directories(options.saves);
            auto temp = path;
            temp += ".tmp";
            std::ofstream out(temp,std::ios::binary);
            out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
            out.close();
            if (!out) throw Fault("Cannot write "+temp.string());
            fs::rename(temp,path);
        }
        game = std::move(*candidate);
        interrupted = true;
        if (live && c.kind == Kind::save) message(path.filename().string()+"\nSaved correctly",true);
    }

    bool files(Page which, bool answered = false) {
        for (;;) {
            try {
                Panel p;
                p.page = which;
                for (int i = 0; i < 8; ++i)
                    p.occupied[static_cast<std::size_t>(i)] = std::filesystem::exists(file(i));
                auto c = ask(p).command;
                if (c.kind == Kind::cancel_popup) return false;
                if (c.kind == Kind::save && p.occupied.at(static_cast<std::size_t>(c.value.raw()))) {
                    open_prompt(game,Prompt::yes_no);
                    p.page = Page::overwrite;
                    p.slot = c.value.raw();
                    p.focus = 0;
                    const auto request = pending_request(game).value();
                    const auto reply = ask(p).command;
                    submit(game, reply);
                    if (request.meaning(reply) != Answer::yes) continue;
                }
                transfer(c,answered);
                return true;
            } catch (const std::exception& e) {
                message(e.what());
            }
        }
    }

    bool confirm(bool quitting = false) {
        const auto request = confirm_changes(game, quitting);
        if (!request) return true;
        Panel panel;
        panel.page = Page::decision;
        panel.wait = *request;
        const auto reply = ask(panel).command;
        submit(game, reply);
        const auto answer = request->meaning(reply);
        if (answer == Answer::save) return files(Page::save);
        return answer == Answer::discard;
    }

    void chooser(const Command* supplied = nullptr) {
        for (;;) {
            Panel p;
            p.page = Page::chooser;
            auto selection = ask(p);
            if (selection.page == Page::load) {
                if (!files(Page::load,true)) continue;
                return;
            }
            Command c = selection.command;
            if (supplied) c = *supplied;
            if (!live && !supplied) c = {Kind::new_game,game_type::quick};
            if (!game.schedule.started) c.startup = seeds;
            submit(game,c);
            if (!live) std::cout << "chooser " << game.type.raw() << '\n';
            if (game.schedule.cancelled) throw CloseApplication{};
            return;
        }
    }

    u16 end_dialog(const Request& request, u16, const Progress& advance) override {
        Panel panel;
        panel.page = Page::end;
        ask(panel,request.ticks,advance);
        if (!live) std::cout << "end " << game.black_won.raw() << " score "
                             << score_dialog(game).total.raw() << '\n';
        return elapsed;
    }

    void end(const Command* next) {
        submit(game,{Kind::end_game_continue});
        chooser(next);
    }

    void show(Page page, Window help = Window::other, std::optional<Box> anchor = {}) {
        Panel panel;
        panel.page = page;
        panel.help = help;
        panel.anchor = anchor;
        while (true) {
            u16 timeout = 0;
            if (help == Window::player_help) timeout = pending_request(game).value().ticks;
            auto c = ask(panel,timeout).command;
            if (c.kind == Kind::window_focus_step) {
                panel.offset = std::max(0,panel.offset+c.value.raw());
                panel.focus = 0;
                continue;
            }
            panel.inspecting = c.kind == Kind::history_inspect;
            if (timeout) c.elapsed = elapsed;
            if (modal_window(game) || page == Page::history || page == Page::info) submit(game,c);
            if (c.kind == Kind::help) show(Page::help,c.window);
            if (c.kind == Kind::info_popup) {
                Panel popup;
                popup.page = Page::popup;
                popup.popup = c.value;
                const auto& b = panel.buttons.at(static_cast<std::size_t>(panel.focus));
                popup.anchor = Box{b.x,b.y,b.w,b.h};
                ask(popup);
            }
            if (c.kind == Kind::info_follow_link || c.kind == Kind::info_back) {
                panel.focus = 0;
                panel.offset = 0;
            }
            if (c.kind == Kind::window_close || c.kind == Kind::dialog_continue || c.kind == Kind::open_view)
                break;
        }
    }

    void execute(Command c) {
        if (c.kind == Kind::new_game) {
            if (!live) chooser(&c);
            else if (confirm()) chooser();
            return;
        }
        if (live && c.kind == Kind::cheat) {
            // A cheat can open a synchronous picture. Its requests and
            // elapsed polls must belong to the game observed by ask().
            auto backup = std::make_unique<Game>(game);
            try {
                const auto result = dispatch(game,std::span(&c,1));
                if (!result.allowed()) throw Fault(std::string(result.reason));
            } catch (const Fault& e) {
                game = std::move(*backup);
                return message(e.what());
            }
        } else {
            const auto result = dispatch(game,std::span(&c,1));
            if (!result.allowed()) {
                if (!live) throw Fault(std::string(result.reason));
                return message(std::string(result.reason));
            }
        }
        if (c.kind == Kind::score) show(Page::score);
        if (c.kind == Kind::population) show(Page::population);
        if (c.kind == Kind::about) show(Page::about);
        if (c.kind == Kind::help && (c.window != Window::player_help || modal_window(game)))
            show(Page::help,c.window);
        if (c.kind == Kind::minimap && modal_window(game)) show(Page::minimap);
        if (c.kind == Kind::experiment_inspect && game.schedule.inspection)
            show(Page::inspect, Window::other, Box{screen.left+(c.value-screen.cells.x).raw()*16,
                                                 screen.top+(c.y-screen.cells.y).raw()*16,16,16});
        if (c.kind == Kind::open_view || c.kind == Kind::window_lower || c.kind == Kind::window_close) {
            const auto front = game.schedule.windows.front();
            if (front == Window::history) show(Page::history);
            if (front == Window::info) show(Page::info);
        }
    }

    void menu() {
        screen.menu.reset();
        Choice action{Page::menu};
        while (action.page != Page::play) {
            if (action.page == Page::quit) { requested_quit = true; return; }
            if (action.page == Page::load) {
                if (confirm()) files(Page::load,true);
                return;
            }
            if (action.page == Page::save) { files(Page::save); return; }
            Panel panel;
            panel.page = action.page;
            if (panel.page == Page::scents) panel.focus = game.view.scent_layer.raw()+1;
            if (panel.page == Page::tools) panel.focus = game.controls.experimental_tool.raw();
            action = ask(panel);
        }
        execute(action.command);
    }
};


void play(const Options& o) {
    const oracle::Data data(o.assets);
    const auto font = resources::read_font(o.assets, 1);
    const auto font2 = resources::read_font(o.assets, 2);
    const auto font3 = resources::read_font(o.assets, 3);
    const auto font4 = resources::read_font(o.assets, 4);
    const auto bios = resources::read_bios_font(o.assets);
    const render::Renderer renderer(data.graphics, data.shared, font, font2, font3, font4, bios);
    oracle::Scenario script;
    oracle::PassCommands commands;
    if (!o.script.empty()) {
        const auto json = oracle::read_json(o.script);
        if (std::holds_alternative<oracle::Json::Array>(json.value))
            commands = oracle::read_pass_commands(json);
        else script = oracle::read_scenario(json, data);
        if (!script.steps && commands.empty() && !o.frames)
            throw Fault("empty command list requires --frames");
    }
    if (!script.steps) {
        // Default to the logical-v2 Quick Game startup samples.
        script.seeds = {12345, 305419896, {}};
        script.seeds.startup_ticks[0] = 2;
        script.seeds.startup_ticks[1] = 3;
        script.seeds.startup_ticks[2] = 4;
    }
    if (o.seeds) {
        script.seeds.simulation = o.seeds->first;
        script.seeds.runtime = o.seeds->second;
    }
    Game g;
    data.prepare(g);
    std::optional<Sound> sound;
    if (o.audio) sound.emplace(o.assets, g);
    oracle::Run run{script};
    std::ofstream snapshots;
    if (!o.snapshots.empty()) {
        snapshots.open(o.snapshots);
        if (!snapshots) throw Fault("cannot open snapshot " + o.snapshots);
    }
    check(SDL_Init(SDL_INIT_VIDEO | (sound && o.audio_dump.empty() ? SDL_INIT_AUDIO : 0u)));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("SimAnt Definitive", 1152, 768, SDL_WINDOW_RESIZABLE),
        SDL_DestroyWindow);
    check(window != nullptr);
    check(SDL_SetWindowMinimumSize(window.get(), 600, 400));
    Screen screen;
    std::vector<Command> queue;
    const bool live = o.script.empty() && !o.frames;
    bool done = false;
    std::size_t next = 0, pass = 0;
    Dialogs ui(window.get(),screen,renderer,g,o,script.seeds,live);
    g.input = &ui;
    if (live) ui.chooser();
    else if (!o.script.empty() || o.seeds) {
        Command fresh{Kind::new_game,script.game};
        if (!commands.empty() && !commands.front().first &&
            (commands.front().second.kind == Kind::new_game || commands.front().second.kind == Kind::load))
            fresh = commands[next++].second;
        if (fresh.kind == Kind::load) ui.transfer(fresh,false);
        else ui.chooser(&fresh);
    } else {
        Panel title;
        title.page = Page::chooser;
        ui.ask(title);
        done = true;
    }
    if (sound) {
        sound->open(g, o.audio_dump);
        ui.sound = &*sound;
    }
    if (!done) present(window.get(), screen, g, renderer);
    // Ultra may simulate several steps between logical redraws. Keep the
    // presentation inputs together, including the last admitted actor frames.
    auto displayed = std::make_unique<Game>(g);
    ui.interrupted = false;
    int drag_x = 0, drag_y = 0, edge_x = 0, edge_y = 0;
    Uint64 next_scroll = 0;
    auto last = SDL_GetTicksNS();
    double credit = 0;
    for (std::size_t frame = 0; !done && (!o.frames || frame < o.frames); ++frame) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if ((screen.menu || screen.popup || screen.queen) && e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE) {
                screen.menu.reset();
                screen.popup = 0;
                screen.queen = false;
                queue.push_back({Kind::cancel_popup});
                continue;
            }
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE)) ui.requested_quit = true;
            if (!live || !screen.width) continue;
            if (e.type == SDL_EVENT_KEY_DOWN) {
                if (e.key.key == SDLK_M) screen.show_menu = true;
                else if (!screen.menu) key(queue, e.key, screen.yard);
            }
            if (e.type == SDL_EVENT_MOUSE_MOTION && screen.yard)
                screen.hover = screen.patch(static_cast<int>(e.motion.x),static_cast<int>(e.motion.y));
            if (e.type == SDL_EVENT_WINDOW_MOUSE_LEAVE || e.type == SDL_EVENT_WINDOW_FOCUS_LOST ||
                e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_MOTION)
                edge_x = edge_y = 0;
            if (e.type == SDL_EVENT_MOUSE_MOTION && !e.motion.state && !screen.yard && !screen.large_map &&
                !screen.menu && !screen.popup) {
                const int x = static_cast<int>(e.motion.x), y = static_cast<int>(e.motion.y);
                edge_x = (x >= screen.width-5) - (x >= screen.edit_left*screen.zoom && x < screen.edit_left*screen.zoom+5);
                edge_y = (y >= screen.height-5) - (y < 5);
            }
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                if (e.button.button == SDL_BUTTON_MIDDLE) {
                    drag_x = static_cast<int>(e.button.x);
                    drag_y = static_cast<int>(e.button.y);
                } else if (e.button.button == SDL_BUTTON_LEFT || e.button.button == SDL_BUTTON_RIGHT) {
                    const auto mods = SDL_GetModState();
                    const Modifiers keys{(mods & SDL_KMOD_SHIFT) != 0,(mods & SDL_KMOD_ALT) != 0,
                                         (mods & SDL_KMOD_CTRL) != 0};
                    screen.click(queue, static_cast<int>(e.button.x), static_cast<int>(e.button.y),
                                 e.button.button == SDL_BUTTON_RIGHT || e.button.clicks >= 2,
                                 e.button.button == SDL_BUTTON_RIGHT && (keys.shift || keys.control),keys);
                }
            }
            if (!screen.yard && e.type == SDL_EVENT_MOUSE_MOTION && (e.motion.state & SDL_BUTTON_MMASK)) {
                const int size = 16*screen.zoom;
                const int dx = (drag_x-static_cast<int>(e.motion.x))/size;
                const int dy = (drag_y-static_cast<int>(e.motion.y))/size;
                if (dx || dy) queue.push_back({Kind::scroll, i16::wrap(dx), i16::wrap(dy)});
                drag_x -= dx*size;
                drag_y -= dy*size;
            }
        }
        if (ui.requested_quit && !live) break;
        // INT 08h, IBM PIT / 65536. Charge the actual tick delta, including
        // input waits and zero-tick Ultra passes. Never drop time on a slow frame.
        const auto now = SDL_GetTicksNS();
        if (live && (edge_x || edge_y) && !screen.menu && !screen.yard && now >= next_scroll) {
            queue.push_back({Kind::scroll, i16::wrap(edge_x), i16::wrap(edge_y)});
            next_scroll = now + 90000000;
        }
        credit += static_cast<double>(now-last) * ticks_per_ns;
        last = now;
        auto passes = o.cadence[frame % o.cadence.size()];
        while (live ? credit >= 0 : passes > 0) {
            const auto before = g.schedule.clock.tick;
            ui.interrupted = false;
            while (next < commands.size() && commands[next].first == pass) {
                const auto c = commands[next++].second;
                if (c.kind == Kind::save || c.kind == Kind::load) ui.transfer(c,false);
                else if (c.kind == Kind::score || c.kind == Kind::new_game ||
                         c.kind == Kind::help || c.kind == Kind::population) ui.execute(c);
                else submit(g,c);
            }
            for (const auto& c : queue) ui.execute(c);
            queue.clear();
            if (screen.show_menu) {
                screen.show_menu = false;
                ui.menu();
            }
            if (ui.requested_quit) {
                ui.requested_quit = false;
                if (ui.confirm(true)) throw CloseApplication{};
            }
            done = run.pass(g, snapshots.is_open() ? &snapshots : nullptr,
                            [&](const Command* answer) { ui.end(answer); });
            if (sound) sound->finish_pass(g);
            g.audio.requests.clear();
            if (run.redrawn) *displayed = g;
            ++pass;
            if (!commands.empty() && next == commands.size() && !o.frames) done = true;
            if (done) break;
            credit -= (g.schedule.clock.tick-before).raw();
            if (!live) --passes;
            else if (ui.interrupted) {
                edge_x = edge_y = 0;
                credit = 0;
                last = SDL_GetTicksNS();
                break;
            }
        }
        present(window.get(), screen, *displayed, renderer);
        if (live) SDL_Delay(8);
    }
    if (snapshots.is_open()) {
        snapshots.close();
        if (!snapshots) throw Fault("cannot write snapshot " + o.snapshots);
    }
    if (sound) sound->shutdown(g);
    if (!o.dump.empty() && !ui.captured) {
        if (!o.panel.empty()) draw_panel_sample(o.panel, screen, *displayed, renderer);
        dump(screen, o.dump);
    }
}

}  // namespace
}  // namespace simant::app

int main(int argc, char** argv) {
    try {
        const auto options = simant::app::parse(argc, argv);
        if (options.help) {
            std::cout << "SimAnt Definitive\n"
                "  --assets DIR       Original data (or SIMANT_ASSETS)\n"
                "  --saves DIR        A.ANT through H.ANT (default saves)\n"
                "  --script FILE      logical-v2 scenario or after_pass array\n"
                "  --seeds S,R        First simulation seeds (decimal)\n"
                "  --frames N         Limit unpaced frames\n"
                "  --cadence N,...    Pass counts per unpaced frame\n"
                "  --snapshot FILE    One JSON observation per step\n"
                "  --dump-frame FILE  Last frame as binary PPM\n"
                "  --dump-panel NAME  Select a scripted panel for --dump-frame (tools/screens.py)\n"
                "  --dump-audio FILE  Script audio as unsigned 8-bit mono WAV (no device)\n"
                "  --no-audio         Do not load SOUND or open a playback device\n"
                "  --help             Show options\n";
            return 0;
        }
        try {
            simant::app::play(options);
        } catch (const simant::app::CloseApplication&) {}
        SDL_Quit();
        return 0;
    } catch (const std::exception& e) {
        SDL_Quit();
        std::cerr << "simant: " << e.what() << '\n';
        return 1;
    }
}
