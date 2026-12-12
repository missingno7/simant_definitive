// Private bridge for tools/design_kit.py. One decoded resource or pass-head
// observation per JSON line. Large rendered buffers go straight to disk.
#include "simant/experiment_commands.hpp"
#include "simant/life_tiles.hpp"
#include "simant/oracle/catalogue.hpp"
#include "simant/oracle/json.hpp"
#include "simant/oracle/scenario.hpp"
#include "simant/oracle/snapshot.hpp"
#include "simant/render.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>

namespace {
using namespace simant;
using namespace simant::oracle;
using std::cout;
namespace fs = std::filesystem;
namespace res = resources;

void bytes(res::View data) {
    constexpr char digits[] = "0123456789abcdef";
    std::string hex;
    hex.reserve(2 * data.size());
    for (auto v : data) {
        hex += digits[v >> 4];
        hex += digits[v & 15];
    }
    cout << '"' << hex << '"';
}

template<class Range, class Write>
void array(const Range& range, Write write) {
    cout << '[';
    bool first = true;
    for (const auto& item : range) {
        if (!first) cout << ',';
        first = false;
        write(item);
    }
    cout << ']';
}

void numbers(const auto& range) {
    array(range, [](auto n) { cout << +n.raw(); });
}

void records(const res::Database& db) {
    for (const auto& record : db.records) {
        const auto& key = record.key;
        const auto& value = record.value;
        const auto* pic = std::get_if<res::Picture>(&value);
        const auto* cursor = std::get_if<res::Cursor>(&value);
        cout << "[\"" << key.database << "\"," << +key.kind << ',' << key.id << ',';
        if (pic || cursor) {
            const auto& image = pic ? pic->image : cursor->image;
            cout << '[' << image.width << ',' << image.height << ',' << +image.depth << ',';
            bytes(image.pixels);
            cout << ']';
        } else if (auto* bank = std::get_if<res::Tiles>(&value)) {
            array(bank->tiles, [](const res::Tile& tile) {
                cout << '[';
                bytes(tile.pixels);
                cout << ',';
                bytes(tile.replace);
                cout << ',';
                bytes(tile.prefix);
                cout << ']';
            });
        } else if (auto* palette = std::get_if<res::Palette>(&value)) {
            bytes(palette->values);
        } else if (auto* list = std::get_if<res::Strings>(&value)) {
            array(list->strings, bytes);
        } else if (auto* title = std::get_if<res::CardTitle>(&value)) {
            bytes(title->text);
        } else if (auto* body = std::get_if<res::Text>(&value)) {
            bytes(body->text);
        } else if (auto* menu = std::get_if<res::Menu>(&value)) {
            cout << '[';
            array(menu->titles.strings, bytes);
            for (const auto& items : menu->items) {
                cout << ',';
                array(items.strings, bytes);
            }
            cout << ']';
        } else if (auto* win = std::get_if<res::Window>(&value)) {
            array(win->objects, [](const res::Object& o) {
                if (o.text) bytes(*o.text);
                else cout << "null";
            });
        } else if (auto* card = std::get_if<res::Card>(&value)) {
            array(card->chunks, [](const res::CardChunk& chunk) {
                if (auto* p = std::get_if<res::CardPicture>(&chunk.body)) {
                    cout << "{\"picture\":" << p->bitmap << ",\"links\":";
                    array(p->links, [](const res::Link& link) { cout << link.target; });
                } else {
                    cout << "{\"frames\":";
                    array(std::get<res::CardText>(chunk.body).frames, [](auto id) { cout << id; });
                }
                cout << '}';
            });
        } else cout << "null";
        cout << "]\n";
    }
}

using Kind = Command::Kind;

// recon: processEdit (src/ui/yellow_commands.c), MagnifyMenu (src/ui/editor_menus.c)
// Existence of targets in the current selection area. Do not execute a
// command, wait for a click or predict whether the moving ant will arrive.
struct Targets {
    bool inspect{}, attack{}, request{}, lift{}, dig{}, transfer{};
    explicit Targets(const Game& g) {
        const auto& v = g.view;
        const auto& p = g.player;
        const bool map = g.schedule.windows.front() == Window::map;
        const i16 plane = v.plane;
        const i16 width = plane <= 1 ? i16{128} : i16{64};
        for (i16 x = 0; x < width; ++x) {
            for (i16 y = 0; y < 64; ++y) {
                if (!map && (x < v.origin[0] || x >= v.origin[0] + v.columns ||
                             y < v.origin[1] || y >= v.origin[1] + v.rows)) continue;
                const i16 life = get_life(g, plane, x, y);
                if (life >= 0 && (g.type == game_type::experimental || !is_yellow_ant(life)))
                    inspect = true;
                if (life >= 0 && (life & 0x7f) >= 8 && !is_yellow_ant(life)) {
                    if (find_ant_index(g, plane, x, y, life) >= 0) {
                        if ((p.color ^ life) & 0x80) attack = true;
                        else request = true;
                    }
                } else if (plane >= 2 && is_diggable(g, plane, x, y) == 1) dig = true;
                else if (is_liftable(g, plane, x, y)) lift = true;
                else if (plane >= 2 && !(p.type & 8)) dig = true;
            }
        }
        // recon: XferPatch (src/ui/view_commands.c)
        if (g.type != game_type::full || (g.yard.black_colonies <= 1 && g.black.adults <= 1)) return;
        for (i16 x = 0; x < 12; ++x)
            for (i16 y = 0; y < 16; ++y)
                if ((x != g.yard.patch[0] || y != g.yard.patch[1]) &&
                    (g.yard.black[x][y] || (p.type == 0x40 && !p.nest_started))) transfer = true;
    }
};

// Non-modal pass heads in this collection. These are command-level gates,
// before any individual parameter, click, file choice or deferred action.
// Mirrors apply_command and the *_command handlers, not a second dispatcher.
bool available(const Game& g, const Targets& t, const Command& c) {
    const auto front = g.schedule.windows.front();
    const bool edit = front == Window::edit, map = front == Window::map, yard = front == Window::yard;
    const auto& p = g.player;
    const bool exp = g.type == game_type::experimental;
    const bool normal = g.controls.tool == game_tool::normal;
    const bool tile = !exp && (map || g.schedule.open(Window::edit));
    const bool ant = tile && !p.mode && normal;
    const bool queen = p.mode == 0 && p.type == 0x40 && !p.nest_started;
    const bool spider = tile && p.mode == 1 && g.view.plane <= 1;
    const auto k = c.kind;
    switch (k) {
    case Kind::new_game: case Kind::load: case Kind::save: case Kind::speed: case Kind::pause:
    case Kind::option_toggle: case Kind::open_view: case Kind::score: case Kind::about:
    case Kind::switch_primary: case Kind::plane: case Kind::yard_mode: case Kind::focus_player:
    case Kind::focus_black_queen: case Kind::focus_red_queen: case Kind::help:
    case Kind::window_move: case Kind::window_close: case Kind::window_lower:
    case Kind::window_focus_step: case Kind::window_focus_or_dismiss: return true;
    case Kind::cancel_new_game: case Kind::dialog_save_decision: case Kind::dialog_choose:
    case Kind::dialog_continue: case Kind::end_game_continue: case Kind::cancel_popup:
    case Kind::yard_relocate_after_death: return false;
    case Kind::population: case Kind::map_traces_toggle: case Kind::center_tile: return map;
    case Kind::map_mode: return g.schedule.open(Window::map);
    case Kind::return_patch: return !g.schedule.open(Window::map);
    case Kind::focus_spider: return g.creatures.spider.enabled != 0;
    case Kind::scroll: return g.schedule.open(Window::edit);
    case Kind::minimap: case Kind::edit_scent: case Kind::window_zoom: case Kind::window_resize:
    case Kind::health_warning: case Kind::colony_health_warning: return edit;
    case Kind::behavior_automatic: case Kind::behavior_preset: case Kind::behavior_weights:
    case Kind::behavior_display_toggle: return front == Window::behavior;
    case Kind::caste_automatic: case Kind::caste_preset: case Kind::caste_weights:
    case Kind::caste_display_toggle: return front == Window::caste;
    case Kind::history_toggle_series: case Kind::history_inspect: return front == Window::history;
    case Kind::info_back: return front == Window::info && g.view.info_index;
    case Kind::info_follow_link: case Kind::info_popup: return front == Window::info;
    case Kind::walk: return ant;
    case Kind::dig: return ant && t.dig;
    case Kind::pick_up: return ant && !(p.type & 8) && (t.lift || (queen && p.plane == 1));
    case Kind::drop: return ant && (p.type & 8);
    case Kind::attack: return ant && t.attack;
    case Kind::request_food: return ant && t.request;
    case Kind::stop: case Kind::center: case Kind::recruit: case Kind::release:
    case Kind::exchange_begin_or_cancel: return p.mode <= 1;
    case Kind::alarm_toggle: return p.mode <= 1 && (p.drop_alarm || (!p.mode && p.plane == 1));
    case Kind::exchange: return tile && g.controls.tool == game_tool::life_transfer;
    case Kind::queen_drop_or_lift: return queen && p.plane == 1;
    case Kind::queen_become_worker: return queen && p.plane == 2 && p.y >= 3;
    case Kind::spider_walk: return spider && normal;
    case Kind::spider_target: return spider && (normal || g.controls.tool == game_tool::spider_target)
                                    && (t.attack || t.request);
    case Kind::spider_target_begin_or_cancel: case Kind::spider_hunt_toggle:
    case Kind::spider_laser_toggle: return p.mode == 1;
    case Kind::yard_select_patch: case Kind::yard_queen_placement_mode: return yard;
    case Kind::yard_transfer_patch: return yard && t.transfer;
    case Kind::yard_place_queen: return yard && g.black.stored_queens >= 1;
    // recon: ProcYardEvent (src/ui/yard_window.c)
    case Kind::yard_mating_flight:
        return yard && g.type == game_type::full &&
               g.black.castes[3] + g.black.castes[4] > (p.type == 0x40 || p.type == 0x20 ? i16{1} : i16{0});
    case Kind::experiment_enter: return (edit || map) && g.type == game_type::quick;
    case Kind::experiment_leave: case Kind::experiment_select_tool: return (edit || map) && exp;
    case Kind::experiment_inspect:
        if (!exp) return t.inspect && normal && (edit || (yard && !g.view.plane))
                         && g.schedule.open(Window::edit);
        if (!t.inspect) return false;
        [[fallthrough]];
    case Kind::experiment_wall: case Kind::experiment_dig: case Kind::experiment_add_ant:
    case Kind::experiment_add_food: case Kind::experiment_scent: case Kind::experiment_kill: {
        constexpr std::array tools{Kind::experiment_inspect, Kind::experiment_wall,
            Kind::experiment_dig, Kind::experiment_add_ant, Kind::experiment_add_food,
            Kind::experiment_scent, Kind::experiment_kill};
        return (edit || map) && exp && g.view.plane &&
               ((k != Kind::experiment_wall && k != Kind::experiment_scent) || g.view.plane == 1) &&
               tools.at(static_cast<std::size_t>(g.controls.experimental_tool.raw())) == k;
    }
    case Kind::cheat: return c.cheat < Cheat::add_ants || map;
    default: throw Fault("unmapped design command");
    }
}



void inspection(const Game& g) {
    auto copy = std::make_unique<Game>(g);
    cout << '[';
    bool first = true;
    for (i16 plane = 1; plane <= 3; ++plane) {
        const i16 width = plane == 1 ? i16{128} : i16{64};
        int occupied = 0;
        for (i16 y = 0; y < 64; ++y) {
            for (i16 x = 0; x < width; ++x) {
                const i16 life = get_life(g, plane, x, y);
                if (life < 0 && (x || y)) continue;
                if (life >= 0 && occupied++ >= 5 && !is_yellow_ant(life)) continue;
                if (!first) cout << ',';
                first = false;
                cout << '[' << plane.raw() << ',' << x.raw() << ',' << y.raw() << ','
                     << get_map(g, plane, x, y).raw();
                if (life >= 0) {
                    experiment::inspect(*copy, x, y, plane);
                    const auto& item = copy->schedule.inspection.value();
                    cout << ',' << life.raw() << ',' << item.list.raw() << ',' << item.index.raw()
                         << ',' << item.mode.value().raw() << ',' << item.load.raw();
                }
                cout << ']';
            }
        }
    }
    cout << ']';
}

bool overlay(const scene::Entry& e) {
    using scene::Layer;
    return e.layer == Layer::ribbon || e.layer == Layer::balloon || e.layer == Layer::cursor;
}

void image(const fs::path& dir, const render::Renderer& renderer, std::string name,
           int w, int h, const scene::DrawList& entries, render::Placement placement) {
    std::vector<render::Pixel> pixels(static_cast<std::size_t>(w*h), render::Pixel{0,0,0,0});
    renderer.draw({w,h,pixels}, entries, placement);
    std::ofstream out(dir / (name + ".rgba"), std::ios::binary);
    out.write(reinterpret_cast<const char*>(pixels.data()), static_cast<std::streamsize>(pixels.size()*4));
    out.close();
    if (!out) throw Fault("failed to write " + name);
    cout << '"' << name << "\":[" << w << ',' << h << ']';
}

void render_planes(const Game& g, const render::Renderer& renderer, const fs::path& dir) {
    auto copy = std::make_unique<Game>(g);
    copy->view.scent_layer = -1;
    // Both ribbon channels may outlive their respective views.
    cout << "\"messages\":[";
    bool first = true;
    auto ribbon = [&](const scene::Entry& entry) {
        if (entry.layer != scene::Layer::ribbon) return;
        const auto& r = std::get<scene::Resource>(entry.content);
        if (!first) cout << ',';
        first = false;
        cout << '[' << r.id.raw() << ',' << r.index.raw() << ']';
    };
    if (auto e = scene::edit_ribbon(g, {0,0,128,64})) ribbon(*e);
    for (const auto& entry : scene::yard(g, 2)) ribbon(entry);
    const auto& bounds = std::get<res::Window>(renderer.ui(0,25)).objects.at(2).bounds;
    cout << "],\"images\":{";

    constexpr std::array names{"world-surface","world-black-nest","world-red-nest"};
    for (std::size_t i = 0; i < names.size(); ++i) {
        const i16 cols = i == 0 ? i16{128} : i16{64};
        auto entries = scene::edit(*copy, i16::wrap(static_cast<int>(i)+1), {0,0,cols,64});
        std::erase_if(entries, overlay);
        scene::DrawList ground, actors;
        for (const auto& e : entries)
            (e.layer == scene::Layer::terrain ? ground : actors).push_back(e);
        const auto draw = [&](std::string suffix, const scene::DrawList& layer) {
            if (i || !suffix.empty()) cout << ',';
            image(dir, renderer, names[i] + suffix, cols.raw()*16, 1024, layer, {render::Space::edit});
        };
        draw("", entries);
        draw("-ground", ground);
        draw("-actors", actors);
    }

    // A strategic or closed Yard has no graphical redraw. Run its logical
    // presentation on a private copy only, so rain/swarm offsets come from
    // the real game and neither the observations nor later passes see draws.
    if ((g.yard.rain && !g.view.raindrops) ||
        (g.view.yard_mode > 1 && (g.black.swarm_count || g.red.swarm_count))) {
        copy->view.yard_mode = 0;
        ActionInput action{u8{0}, {false, {}, &copy->schedule.clock}};
        YardViewInput view{true, false, false, action};
        redraw_yard(*copy, view, 2);
    }
    for (i16 mode = 0; mode < 2; ++mode) {
        auto entries = scene::yard(*copy, mode);
        std::erase_if(entries, overlay);
        cout << ',';
        image(dir, renderer, mode ? "house" : "yard", bounds[2]-bounds[0], bounds[3]-bounds[1],
              entries, {render::Space::yard,1,0});
    }
    cout << '}';
}

void observe(const Game& g, const render::Renderer& renderer, const fs::path& dir, std::uint32_t step) {
    const auto& s = g.schedule;
    if (s.deadline || s.windows.empty() || s.relocating || s.prompt || s.end_chooser || g.over)
        throw Fault("design export needs an ordinary pass head");
    const Targets targets(g);
    cout << "{\"snapshot\":" << snapshot(g, step) << ",\"available\":{";
    bool first = true;
    for (const auto& entry : command_catalogue()) {
        if (!first) cout << ',';
        first = false;
        cout << '"' << entry.id << "\":" << std::boolalpha << available(g, targets, entry.command);
    }
    const auto score = score_dialog(g);
    cout << "},\"total\":" << score.total.raw() << ",\"rating\":" << score.rating.raw()
         << ",\"components\":";
    numbers(score.components);
    cout << ",\"series\":[";
    for (i16 i = 0; i < 10; ++i) {
        const auto plot = history_plot(g, i, 100);
        if (i) cout << ',';
        cout << '[' << plot.label.raw() << ',';
        numbers(plot.values);
        cout << ']';
    }
    cout << "],\"inspection\":";
    inspection(g);
    cout << ",\"behavior\":";
    numbers(control_labels(g, Window::behavior));
    cout << ",\"caste\":";
    numbers(control_labels(g, Window::caste));
    cout << ",\"behaviorPercent\":" << g.controls.activity.display_percent.raw()
         << ",\"castePercent\":" << g.controls.caste.display_percent.raw()
         << ",\"subtypes\":";
    numbers(g.controls.experiment_subtypes);
    cout << ",\"grass\":";
    numbers(g.yard.grass);
    cout << ",\"viewport\":[" << g.view.origin[0].raw() << ',' << g.view.origin[1].raw()
         << ',' << g.view.columns.raw() << ',' << g.view.rows.raw() << "],";
    render_planes(g, renderer, dir);
    cout << "}\n";
}
} // namespace

int main(int argc, char** argv) {
    try {
        if (argc != 2 && argc < 5) throw Fault("usage: design_export ASSETS [SCENARIO TEMP STEP ...]");
        const fs::path assets(argv[1]);
        const Data data(assets);
        if (argc == 2) {
            records(data.graphics);
            records(data.shared);
            for (const auto& c : command_catalogue())
                cout << "[\"command\",0,0,\"" << c.id << "\"]\n";
            for (const auto& c : excluded_commands())
                cout << "[\"excluded\",0,0,\"" << c.id << "\"]\n";
        } else {
            const auto one = res::read_font(assets,1), two = res::read_font(assets,2);
            const auto three = res::read_font(assets,3), four = res::read_font(assets,4);
            const auto bios = res::read_bios_font(assets);
            const render::Renderer renderer(data.graphics, data.shared, one, two, three, four, bios);
            const auto scenario = read_scenario(read_json(argv[2]), data);
            auto game = std::make_unique<Game>();
            data.prepare(*game);
            start(*game, scenario);
            Run run{scenario};
            for (int i = 4; i < argc; ++i) {
                const auto step = std::stoul(argv[i]);
                if (step <= run.completed || step >= scenario.steps)
                    throw Fault("expected increasing nonterminal steps");
                while (run.completed < step) {
                    if (run.pass(*game, nullptr)) throw Fault("unexpected terminal step");
                    game->audio.requests.clear();
                }
                const auto dir = fs::path(argv[3]) / argv[i];
                fs::create_directories(dir);
                observe(*game, renderer, dir, run.completed);
            }
        }
        if (!cout.flush()) throw Fault("design export output failed");
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "design_export: " << e.what() << '\n';
        return 1;
    }
}
