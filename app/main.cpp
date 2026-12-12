#include "view.hpp"
#include "sound.hpp"
#include "simant/oracle/json.hpp"
#include "simant/oracle/scenario.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>

namespace simant::app {
namespace {

struct Options {
    std::string assets, script, dump, snapshots;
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
        if (++i == argc) throw Fault("missing value for " + key);
        std::string_view v = argv[i];
        if (key == "--assets") o.assets = v;
        else if (key == "--script") o.script = v;
        else if (key == "--dump-frame") o.dump = v;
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
    if (e.key == SDLK_SPACE) queue.push_back({Kind::pause});
    if (e.key == SDLK_HOME) queue.push_back({Kind::focus_player, 1});
    if (e.key == SDLK_Y) queue.push_back({yard ? Kind::return_patch : Kind::yard_mode});
    if (!yard && e.key == SDLK_B) queue.push_back({Kind::open_view, 0, 0, Window::behavior});
    if (!yard && e.key == SDLK_C) queue.push_back({Kind::open_view, 0, 0, Window::caste});
    if (e.key == SDLK_S) queue.push_back({Kind::silly});
}

void present(SDL_Window* window, Screen& screen, const Game& g, const render::Renderer& renderer) {
    auto* surface = SDL_GetWindowSurface(window);
    check(surface != nullptr);
    screen.draw(g, renderer, surface->w, surface->h);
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

void play(const Options& o) {
    const oracle::Data data(o.assets);
    const auto font = resources::read_font(o.assets, 1);
    const render::Renderer renderer(data.graphics, data.shared, font);
    oracle::Scenario script;
    oracle::PassCommands commands;
    if (!o.script.empty()) {
        const auto json = oracle::read_json(o.script);
        if (std::holds_alternative<oracle::Json::Array>(json.value))
            commands = oracle::read_pass_commands(json);
        else script = oracle::read_scenario(json);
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
    oracle::start(g, script);
    oracle::Run run{script};
    std::ofstream snapshots;
    if (!o.snapshots.empty()) {
        snapshots.open(o.snapshots);
        if (!snapshots) throw Fault("cannot open snapshot " + o.snapshots);
    }
    check(SDL_Init(SDL_INIT_VIDEO | (sound ? SDL_INIT_AUDIO : 0u)));
    if (sound) sound->open(g);
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("SimAnt Definitive  |  Quick Game", 1152, 768, SDL_WINDOW_RESIZABLE),
        SDL_DestroyWindow);
    check(window != nullptr);
    Screen screen;
    std::vector<Command> queue;
    const bool live = o.script.empty() && !o.frames;
    bool done = false;
    std::size_t next = 0, pass = 0;
    int drag_x = 0, drag_y = 0, edge_x = 0, edge_y = 0;
    Uint64 next_scroll = 0;
    auto last = SDL_GetTicksNS();
    double credit = 0;
    for (std::size_t frame = 0; !done && (!o.frames || frame < o.frames); ++frame) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (screen.menu && e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE) {
                screen.menu.reset();
                continue;
            }
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE)) done = true;
            if (!live || !screen.width) continue;
            if (e.type == SDL_EVENT_KEY_DOWN) key(queue, e.key, screen.yard);
            if (e.type == SDL_EVENT_WINDOW_MOUSE_LEAVE || e.type == SDL_EVENT_WINDOW_FOCUS_LOST ||
                e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_MOTION)
                edge_x = edge_y = 0;
            if (e.type == SDL_EVENT_MOUSE_MOTION && !e.motion.state && !screen.yard && !screen.menu) {
                const int x = static_cast<int>(e.motion.x), y = static_cast<int>(e.motion.y);
                edge_x = (x >= screen.width-5) - (x < 5);
                edge_y = (y >= screen.height-5) - (y < 5);
            }
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                if (e.button.button == SDL_BUTTON_MIDDLE) {
                    drag_x = static_cast<int>(e.button.x);
                    drag_y = static_cast<int>(e.button.y);
                } else if (e.button.button == SDL_BUTTON_LEFT || e.button.button == SDL_BUTTON_RIGHT) {
                    screen.click(queue, static_cast<int>(e.button.x), static_cast<int>(e.button.y),
                                 e.button.button == SDL_BUTTON_RIGHT || e.button.clicks >= 2,
                                 e.button.button == SDL_BUTTON_RIGHT && (SDL_GetModState() & SDL_KMOD_SHIFT));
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
        if (done) break;
        // INT 08h, IBM PIT / 65536. Charge the actual tick delta, including
        // input waits and zero-tick Ultra passes. Never drop time on a slow frame.
        const auto now = SDL_GetTicksNS();
        if (live && (edge_x || edge_y) && !screen.menu && !screen.yard && now >= next_scroll) {
            queue.push_back({Kind::scroll, i16::wrap(edge_x), i16::wrap(edge_y)});
            next_scroll = now + 90000000;
        }
        credit += static_cast<double>(now-last) * (14318180.0 / (12*65536*1e9));
        last = now;
        auto passes = o.cadence[frame % o.cadence.size()];
        while (live ? credit >= 0 : passes > 0) {
            const auto before = g.schedule.clock.tick;
            while (next < commands.size() && commands[next].first == pass)
                apply_command(g, commands[next++].second);
            dispatch(g, queue);
            queue.clear();
            done = run.pass(g, snapshots.is_open() ? &snapshots : nullptr);
            if (sound) sound->submit(g);
            g.audio.requests.clear();
            ++pass;
            if (!commands.empty() && next == commands.size() && !o.frames) done = true;
            if (done) break;
            credit -= (g.schedule.clock.tick-before).raw();
            if (!live) --passes;
        }
        present(window.get(), screen, g, renderer);
        if (live) SDL_Delay(8);
    }
    if (snapshots.is_open()) {
        snapshots.close();
        if (!snapshots) throw Fault("cannot write snapshot " + o.snapshots);
    }
    if (sound) sound->shutdown(g);
    if (!o.dump.empty()) dump(screen, o.dump);
}

}  // namespace
}  // namespace simant::app

int main(int argc, char** argv) {
    try {
        simant::app::play(simant::app::parse(argc, argv));
        SDL_Quit();
        return 0;
    } catch (const std::exception& e) {
        SDL_Quit();
        std::cerr << "simant: " << e.what() << '\n';
        return 1;
    }
}
