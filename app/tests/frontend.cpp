#include "app.hpp"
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

void navigation(App& app) {
    std::set<String> remaining;
    for (auto& w : app.ui.widgets())
        if (w.interactive) remaining.insert(w.id);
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

void click(App& app, const String& id) {
    auto w = app.ui.find(id);
    require(w && w->interactive && !w->disabled, "Missing control " + id);
    Point pos = middle(w->rect);
    app.input({Action::press, pos});
    app.input({Action::release, pos});
    app.frame();
    layout(app.ui);
}

void exercise(App& app) {
    auto send = [&](Input in) {
        app.input(in);
        app.frame();
        layout(app.ui);
    };
    layout(app.ui);
    navigation(app);
    click(app, "quick");
    auto uploads = app.world.uploads;
    require(!app.frame(), "Idle repaint");
    navigation(app);
    require(app.world.uploads == uploads, "Uploaded unchanged art during navigation");
    auto alarm = app.ui.find("alarm");
    require(alarm && alarm->disabled, "Underground alarm enabled");
    send({Action::hover, middle(alarm->rect)});
    app.animate(450);
    app.frame();
    require(app.ui.find("tip"), "Missing refusal tooltip");
    layout(app.ui);
    click(app, "menu");
    navigation(app);
    int scale = app.ui.scale;
    int zoom = app.world.zoom;
    auto slider = app.ui.find("scale");
    require(slider != nullptr, "Missing scale");
    send({Action::scroll, middle(slider->rect), -1});
    require(app.ui.scale == scale - 25 && app.world.zoom == zoom, "Interface scale changed world zoom");
    send({Action::scroll, middle(app.ui.find("scale")->rect), 1});
    auto lang = app.ui.tr.czech;
    click(app, lang ? "en" : "cs");
    require(app.ui.tr.czech != lang, "Language switch");
    click(app, lang ? "cs" : "en");
    click(app, "resume");
    click(app, "surface");
    send({Action::right});
    send({Action::down});
    send({Action::activate});
    require(app.ui.find("context"), "Keyboard aim lost focus");
    send({Action::cancel});
    click(app, "pause");
    navigation(app);
    click(app, "pause");
    click(app, "redNest");
    send({Action::context, app.world.project({Plane::red_nest, 32, 8})});
    navigation(app);
    send({Action::cancel});
    click(app, "surface");
    auto menu = [&](int x, int y) {
        app.world.show({Plane::surface, x, y});
        send({Action::context, app.world.project({Plane::surface, x, y})});
        navigation(app);
    };
    menu(55, 54);
    click(app, "walkOrder");
    app.step(40);
    app.frame();
    menu(79, 15);
    require(app.ui.find("attackOrder"), "Missing attack order");
    send({Action::cancel});
    menu(55, 54);
    click(app, "pickOrder");
    app.step(1);
    app.frame();
    menu(24, 32);
    click(app, "enterOrder");
    app.step(31);
    app.frame();
    click(app, "five");
    app.step(10000);
    app.frame();
    require(app.engine().pending() && app.ui.find("decision"), "Expected result");
    layout(app.ui);
    navigation(app);
    click(app, "return");
    click(app, "full");
    app.step(1);
    app.frame();
    layout(app.ui);
    navigation(app);
    click(app, "open");
    app.step(2);
    app.frame();
    require(app.world.plane == Plane::black_nest, "Queen crossing");
    send({Action::context, app.world.project({Plane::black_nest, 34, 5})});
    click(app, "digOrder");
    app.step(8);
    app.frame();
    navigation(app);
    click(app, "found");
    require(app.engine().state().player.nest_started, "Colony founding");
    click(app, "menu");
    click(app, "end");
    navigation(app);
    click(app, "return");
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
    App app(renderer.get(), assets, {3, 12345, 305419896});
    app.resize(d.w, d.h, 1, d.scale);
    app.ui.tr.czech = cs;
    app.frame();
    return test(app);
}

auto replay(App& app, int cadence) {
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
    app.input({Action::hover, middle(app.world.area)});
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
        auto a = run(assets, displays[0], false, [](App& app) { return replay(app, 17); });
        auto b = run(assets, displays[2], true, [](App& app) { return replay(app, 221); });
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
