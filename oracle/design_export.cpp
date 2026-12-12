// Private bridge for tools/design_kit.py. One decoded resource or pass-head
// observation per JSON line. Large rendered buffers go straight to disk.
#include "simant/life_tiles.hpp"
#include "simant/catalogue.hpp"
#include "simant/observe.hpp"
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

// The kit lists operations before choosing parameters. Test concrete
// representatives at the ordinary pass head using the same gates as replay.
bool offered(const Game& g, Command c) {
    const auto view = logical_view(g);
    const auto front = view.open_views.front();
    auto allowed = [&] { return availability(g, c).allowed(); };
    switch (c.kind) {
    case Kind::load: case Kind::save: return true; // host owns the slot
    case Kind::cancel_new_game: case Kind::cancel_popup: return false;
    case Kind::window_focus_or_dismiss: c.window = front; break;
    case Kind::help: c.window = front; break;
    case Kind::plane: c.value = 1; break;
    case Kind::map_mode: c.value = 4; break;
    case Kind::health_warning: case Kind::colony_health_warning: c.value = 1; break;
    case Kind::behavior_weights: case Kind::caste_weights: c.weights[0] = 65535; break;
    case Kind::recruit: c.value = 1000; break;
    case Kind::info_follow_link: case Kind::info_popup:
        if (front != Window::info) return false;
        for (const auto& link : information(g).links)
            if (link.command.kind == c.kind && availability(g, link.command).allowed()) return true;
        return false;
    case Kind::yard_place_queen: case Kind::yard_transfer_patch:
        for (c.value = 0; c.value < 12; ++c.value)
            for (c.y = 0; c.y < 16; ++c.y)
                if (allowed()) return true;
        return false;
    case Kind::center_tile: case Kind::walk: case Kind::dig: case Kind::pick_up: case Kind::drop:
    case Kind::attack: case Kind::request_food: case Kind::exchange: case Kind::spider_walk:
    case Kind::spider_target: case Kind::experiment_inspect: case Kind::experiment_wall:
    case Kind::experiment_dig: case Kind::experiment_add_ant: case Kind::experiment_add_food:
    case Kind::experiment_scent: case Kind::experiment_kill:
        c.plane = view.plane;
        for (c.value = view.origin[0]; c.value < view.origin[0] + view.columns; ++c.value)
            for (c.y = view.origin[1]; c.y < view.origin[1] + view.rows; ++c.y)
                if (allowed()) return true;
        return false;
    default: break;
    }
    return allowed();
}

// The private kit wire format includes raw terrain, Life and content
// references alongside the semantic data. Keep these out of the frontend.
auto index_of(const Text& text) { return text.ref.key.raw() & 65535; }
auto list_of(const Text& text) { return text.ref.key.raw() >> 16; }

void inspection(const Game& g) {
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
                    const auto item = inspect_cell(g, plane, x, y).description.value();
                    cout << ',' << life.raw() << ',' << list_of(item.identity) << ',' << index_of(item.identity)
                         << ',' << index_of(item.activity.value()) << ',' << index_of(item.load);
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
    // Both ribbon channels may outlive their respective views.
    cout << "\"messages\":[";
    bool first = true;
    const auto notes = notifications(g);
    for (const auto* channel : {&notes.local, &notes.overview}) {
        if (!*channel) continue;
        if (!first) cout << ',';
        first = false;
        cout << '[' << list_of(**channel) << ',' << index_of(**channel) << ']';
    }
    const auto& bounds = std::get<res::Window>(renderer.ui(0,25)).objects.at(2).bounds;
    cout << "],\"images\":{";

    constexpr std::array names{"world-surface","world-black-nest","world-red-nest"};
    for (std::size_t i = 0; i < names.size(); ++i) {
        const i16 cols = i == 0 ? i16{128} : i16{64};
        auto entries = scene::edit(g, i16::wrap(static_cast<int>(i)+1), {0,0,cols,64}, false);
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

    for (i16 mode = 0; mode < 2; ++mode) {
        auto entries = scene::yard_overview(g, mode).entries;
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
    const auto view = logical_view(g);
    cout << "{\"snapshot\":" << snapshot(g, step) << ",\"available\":{";
    bool first = true;
    for (const auto& entry : command_catalogue()) {
        if (!first) cout << ',';
        first = false;
        cout << '"' << entry.id << "\":" << std::boolalpha << offered(g, entry.command);
    }
    const auto score = standing(g).score;
    cout << "},\"total\":" << score.total.raw() << ",\"rating\":" << score.rating.raw()
         << ",\"components\":";
    numbers(score.components);
    cout << ",\"series\":[";
    for (i16 i = 0; i < 10; ++i) {
        const auto plot = history_series(g, static_cast<Series>(i.raw()));
        if (i) cout << ',';
        cout << '[' << index_of(plot.label) << ',';
        numbers(plot.samples);
        cout << ']';
    }
    cout << "],\"inspection\":";
    inspection(g);
    cout << ",\"behavior\":";
    const auto behavior = allocation(g, AllocationKind::behavior);
    const auto caste = allocation(g, AllocationKind::caste);
    numbers(behavior.displayed);
    cout << ",\"caste\":";
    numbers(caste.displayed);
    cout << ",\"behaviorPercent\":" << int(behavior.percent)
         << ",\"castePercent\":" << int(caste.percent)
         << ",\"subtypes\":";
    numbers(tools(g).subtypes);
    cout << ",\"grass\":";
    numbers(g.yard.grass);
    cout << ",\"viewport\":[" << view.origin[0].raw() << ',' << view.origin[1].raw()
         << ',' << view.columns.raw() << ',' << view.rows.raw() << "],";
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
