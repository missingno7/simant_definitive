#include "game.hpp"
#include <iostream>
#include <set>

using namespace frontend;
namespace {
void require(bool condition, const String& message) {
    if (!condition) throw std::runtime_error(message);
}
bool encloses(Rect a, Rect b) {
    return b.x >= a.x && b.y >= a.y && b.x + b.w <= a.x + a.w && b.y + b.h <= a.y + a.h;
}
void layout(const Ui& ui) {
    Rect window{0, 0, ui.width, ui.height};
    auto& labels = ui.labels();
    require(!labels.empty(), "Missing text");
    for (auto& a : labels) {
        require(encloses(window, a.rect), "Clipped text " + a.text + " at " + std::to_string(a.rect.x) + "," +
                                              std::to_string(a.rect.y) + " focus " + ui.focus);
        for (auto& b : labels)
            if (&a != &b && a.layer == b.layer)
                require(!SDL_HasRectIntersection(&a.rect, &b.rect),
                        "Overlapping text " + a.text + " / " + b.text);
    }
    for (auto& a : ui.widgets()) {
        require(!a.label.empty() && encloses(window, a.rect) && a.rect.w > 0 && a.rect.h > 0,
                "Invalid widget " + a.id);
        if (!a.interactive) continue;
        for (auto& b : ui.widgets())
            if (&a != &b && b.interactive)
                require(!SDL_HasRectIntersection(&a.rect, &b.rect),
                        "Overlapping widgets " + a.id + " / " + b.id);
        for (auto& label : labels) {
            if (label.layer != labels.back().layer || !SDL_HasRectIntersection(&a.rect, &label.rect))
                continue;
            require(encloses(a.rect, label.rect), "Escaped widget " + a.id + " / " + label.text);
        }
    }
}

void navigation(Game& app) {
    std::set<String> remaining;
    for (auto& w : app.ui.widgets())
        if (w.interactive && !w.disabled) remaining.insert(w.id);
    require(!remaining.empty(), "No controls");
    auto count = remaining.size();
    for (size_t i = 0; i < count; ++i) {
        app.input({Action::next});
        app.frame();
        auto w = app.ui.find(app.ui.focus);
        require(w && w->focused && remaining.erase(w->id), "Tab cycle at " + app.ui.focus);
    }
    auto last = app.ui.focus;
    app.input({Action::previous});
    require(count == 1 || last != app.ui.focus, "Reverse Tab stuck");
    app.frame();
}

void click(Game& app, const String& id) {
    auto w = app.ui.find(id);
    require(w && w->interactive && !w->disabled, "Missing control " + id);
    Point pos = middle(w->rect);
    app.input({Action::press, pos});
    app.input({Action::release, pos});
    app.frame();
}

// Exercise the shared Clay layout and shaped text independently of overlapping
// child windows. The desktop paints its labels directly via Game::text.
void exercise(Game& app) {
    auto& ui = app.ui;
    ui.begin();
    CLAY (ui.column(grow, fit, 8, 12)) {
        ui.text(ui.tr("title"));
        ui.button({"quick", ui.tr("quick")});
        ui.button({"experimental", ui.tr("experimental")});
        ui.slider("scale", ui.tr("scale"), 2, 1, 4);
    }
    ui.end();
    ui.paint();
    layout(ui);
    int value{};
    auto slider = ui.find("scale");
    require(slider && ui.input({Action::scroll, middle(slider->rect), -1}, value) == "scale" &&
            value == 1, "Scale slider");
    ui.input({Action::hover, middle(ui.find("quick")->rect)}, value);
    require(ui.hot == "quick", "Pointer hit");
    ui.focus.clear();
    app.frame();
    navigation(app);
    click(app, "quick");
    require(ui.find("surface") && ui.find("behavior") && ui.find("caste"), "Missing desktop controls");
    navigation(app);
    click(app, "surface");
    require(app.world.plane == Plane::surface, "Surface switch");
    auto zoom = app.world.goal;
    app.input({Action::scroll, middle(app.world.area), 1});
    app.animate(600);
    app.frame();
    require(app.world.goal == zoom + 1 && app.world.scale == app.world.goal, "Edit zoom");
    app.input({Action::shortcut, {}, 0, "Ctrl+N"});
    app.frame();
    require(!ui.find("surface")->interactive, "Modal did not block ribbon");
    navigation(app);
    require(app.layer == Game::Layer::scenario && ui.find("full")->interactive, "New opens chooser directly");
    // New opens the chooser directly. Load asks after simulation progress.
    click(app, "cancel");
    app.step(1);
    app.input({Action::shortcut, {}, 0, "Ctrl+L"});
    app.frame();
    navigation(app);
    click(app, "no");
    click(app, "cancel");
    app.input({Action::shortcut, {}, 0, "Ctrl+N"});
    app.frame();
    navigation(app);
    click(app, "full");
    app.input({Action::shortcut, {}, 0, "Q"});
    app.step(2);
    app.frame();
    require(app.world.plane == Plane::black_nest, "Queen crossing");
    app.input({Action::hover, app.world.project({Plane::black_nest, 34, 5})});
    app.input({Action::shortcut, {}, 0, "G"});
    app.step(8);
    app.frame();
    app.input({Action::shortcut, {}, 0, "F"});
    require(app.engine().state().player.nest_started, "Colony founding");
}

struct Display {
    int w, h, scale;
};
template <class Test> auto run(const Assets& assets, Display d, bool cs, Test test) {
    std::cout << d.w << "x" << d.h << " " << d.scale << " " << (cs ? "cs" : "en") << std::endl;
    Surface surface(SDL_CreateSurface(d.w, d.h, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    check(bool(surface));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
    check(bool(renderer));
    Game app(renderer.get(), assets, {3, 12345, 305419896});
    app.resize(d.w, d.h, 1, d.scale);
    app.ui.tr.czech = cs;
    app.frame();
    return test(app);
}

auto replay(Game& app, int cadence) {
    click(app, "quick");
    click(app, "surface");
    auto elapsed = [&](int ms) {
        while (ms > 0) {
            int chunk = std::min(ms, cadence);
            app.advance(chunk);
            app.animate(chunk);
            app.frame();
            ms -= chunk;
        }
    };
    auto key = [&](String s) {
        app.input({Action::shortcut, {}, 0, s});
        app.frame();
    };
    app.world.show({Plane::surface, 55, 54});
    app.input({Action::hover, app.world.project({Plane::surface, 55, 54})});
    key("W");
    elapsed(6600);
    require(app.engine().state().step == 40, "Walk schedule");
    key("E");
    elapsed(165);
    auto s = app.engine().state();
    require(s.step == 41 && app.engine().individual(s.player.body)->load == Load::food, "Food pickup");
    key("1");
    elapsed(500);
    return app.engine().save();
}

void suite(String mode) {
    Assets assets;
    Display displays[]{{1280, 720, 100}, {1920, 1080, 100}, {1920, 1080, 150}, {3840, 2160, 200}};
    if (mode == "layout") {
        for (auto d : displays)
            for (bool cs : {false, true})
                run(assets, d, cs, exercise);
    } else {
        auto a = run(assets, displays[0], false, [](Game& app) { return replay(app, 17); });
        auto b = run(assets, displays[2], true, [](Game& app) { return replay(app, 221); });
        require(a == b, "Game or credit differs with frame cadence");
    }
}
} // namespace

int main(int argc, char** argv) try {
    if (!SDL_getenv("SIMANT_ASSETS")) return 77;
    check(SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE));
    check(SDL_Init(SDL_INIT_VIDEO));
    check(TTF_Init());
    require(argc == 2, "Expected test name");
    suite(argv[1]);
    TTF_Quit();
    SDL_Quit();
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
