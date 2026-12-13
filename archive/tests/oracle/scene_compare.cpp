// Native peer of scene_compare.py. Emit the initial world once. Each request
// patches that world independently and supplies only inputs to both redraws.
#include <array>
#include <iostream>
#include <sstream>
#include <string>

#include "simant/binding.hpp"
#include "simant/scene.hpp"
#include "simant/surface_ants.hpp"
#include "simant/world_generation.hpp"
#include "simant/presentation.hpp"
#include "simant/yard.hpp"

using namespace simant;
using namespace simant::scene;

static void snapshot(const Game& g) {
    constexpr char digits[] = "0123456789abcdef";
    std::string hex;
    for (const auto& b : bindings()) {
        const int width = 1 << (static_cast<int>(b.type) / 2);
        for (std::size_t i = 0; i < b.count; ++i) {
            auto v = static_cast<std::uint32_t>(b.get(g, i));
            for (int j = 0; j < width; ++j, v >>= 8) {
                hex += digits[(v >> 4) & 15];
                hex += digits[v & 15];
            }
        }
    }
    std::cout << hex << std::endl;
}

static void emit(const Resource& a) {
    std::cout << a.database << ' ' << +a.kind.raw() << ' ' << a.id.raw() << ' ' << a.index.raw();
}
static void emit(Colour a) { std::cout << +a.index.raw(); }
static void emit(Line a) { std::cout << a.dx.raw() << ' ' << a.dy.raw() << ' ' << a.colour.raw(); }
static void emit(Outline a) { std::cout << a.columns.raw() << ' ' << a.rows.raw(); }
static void emit(Patch a) { std::cout << a.first.raw() << ' ' << a.second.raw(); }
static void emit(Bar a) { std::cout << a.width.raw() << ' ' << a.height.raw() << ' ' << a.colour.raw(); }

static void draw(Game& g, const std::string& kind, ActionInput& action) {
    const auto& v = g.view;
    Rect rect{v.origin[0], v.origin[1], v.columns, v.rows};
    DrawList list;
    if (kind == "edit") {
        edit_update_draw(g, action.edit);
        list = edit(g, v.plane, rect);
    } else if (kind == "map") {
        draw_transfer_map(g, {false, true, false, action});
        list = map(g, v.mode, rect);
    } else if (kind == "yard" || kind == "hover") {
        YardViewInput view{true, false, false, action};
        redraw_yard(g, view, 3);
        list = yard(g, v.yard_mode, kind == "hover" ? std::optional{g.yard.selected} : std::nullopt);
    } else {
        throw Fault("unknown scene");
    }
    for (const auto& d : list) {
        const auto& p = d.at;
        std::cout << static_cast<int>(d.layer) << ' ' << p.x.raw() << ' ' << p.y.raw()
                  << ' ' << p.dx.raw() << ' ' << p.dy.raw() << ' ';
        std::visit([](const auto& content) { emit(content); }, d.content);
        if (kind == "yard" || kind == "hover") std::cout << ' ' << d.priority.raw();
        std::cout << '\n';
    }
    std::cout << "- " << g.sim.state().raw() << std::endl;
}

int main() try {
    std::ios::sync_with_stdio(false);
    for (const auto& b : bindings())
        std::cout << b.name << ' ' << static_cast<int>(b.type) << ' ' << b.count << '\n';
    std::cout << "-" << std::endl;
    Game initial;
    auto& q = initial.view.balloons;
    int n = 0;
    for (auto* list : {&initial.view.prompts, &q.spider.messages, &q.black.messages, &q.red.messages,
                       &q.eggs.messages, &q.queens.messages, &q.resting.messages, &initial.view.advice}) {
        int length;
        if (!(std::cin >> length)) throw Fault("missing list length");
        *list = {u32::wrap(0x93000000u + n++ * 0x100000u), i16::wrap(length)};
    }
    for (auto& sample : initial.sine) {
        int value;
        if (!(std::cin >> value)) throw Fault("missing sine sample");
        sample = i16::wrap(value);
    }
    initial.view.display_mode = 8;
    initial.view.columns = 20;
    initial.view.rows = 13;
    initial.runtime = RuntimeRng(424242);
    Game world;
    std::string line;
    while (std::getline(std::cin >> std::ws, line)) {
        std::istringstream in(line);
        std::string op, key;
        in >> op;
        std::array<i32, 1024> ticks;
        for (std::size_t i = 0; i < ticks.size(); ++i) ticks[i] = i32::wrap(1000 + i);
        ActionInput action{u8{0}, {true, ticks}};
        if (op == "world" || op == "house") {
            int type, steps;
            if (!(in >> type >> steps)) throw Fault("missing world input");
            world = initial;
            new_game(world, i16::wrap(type));
            if (op == "house") rand_world(world, 0x75af, 32, 32, 0, 0);
            action.edit.open = false;
            YardInput yard_input{action};
            for (int i = 0; i < steps; ++i) do_ant_sim(world, yard_input);
            snapshot(world);
        } else {
            Game g = world;
            while (in >> key) {
                std::size_t index;
                std::int64_t value;
                if (!(in >> index >> value)) throw Fault("missing binding value");
                binding(key).set(g, index, value);
            }
            draw(g, op, action);
        }
    }
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
