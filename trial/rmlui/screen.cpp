#include "model.hpp"
#include "output.hpp"
#include "world.hpp"
#include <chrono>

namespace ui {
using Clock = std::chrono::steady_clock;

struct Screen final : Rml::EventListener {
    Display display;
    float density;
    System system;
    Renderer renderer;
    Rml::ElementInstancerGeneric<Canvas> canvases;
    Rml::Context* context;
    Rml::ElementDocument* document;
    Model model;
    Texture world;
    std::vector<uint8_t> pixels;
    std::optional<View> manual;
    double fraction = 1, next_update = 0, tooltip_due = 0;
    bool changed = true, refresh = true, dragging = false, sizing = false, moved = false;
    Pixel mouse{}, origin{};
    int initial_width = 0;
    string tip;

    Rml::Element* get(const string& id) {
        auto* e = document->GetElementById(id);
        require(e, "Missing element " + id);
        return e;
    }
    Rml::Element* indexed(const string& cls, int index) {
        Rml::ElementList list;
        document->QuerySelectorAll(list, "." + cls);
        for (auto e : list)
            if (e->GetAttribute<int>("index", -1) == index) return e;
        throw std::runtime_error("Missing " + cls + " " + to_string(index));
    }

    Screen(Display d, Strings strings) : display(d), density(d.scale/100.f),
        renderer(d.width, d.height), model(strings) {
        Rml::SetSystemInterface(&system);
        Rml::SetRenderInterface(&renderer);
        require(Rml::Initialise(), "Cannot initialise RmlUi");
        Rml::Factory::RegisterElementInstancer("canvas", &canvases);
        require(Rml::LoadFontFace(TRIAL_FONT_REGULAR), TRIAL_FONT_REGULAR);
        require(Rml::LoadFontFace(TRIAL_FONT_BOLD), TRIAL_FONT_BOLD);
        context = Rml::CreateContext("trial", {d.width, d.height});
        require(context, "Cannot create context");
        context->SetDensityIndependentPixelRatio(density);
        context->SetDefaultScrollBehavior(Rml::ScrollBehavior::Instant, 1);
        context->EnableMouseCursor(false);
        model.bind(*context);
        string file = string(SDL_GetBasePath()) + "screen.rml";
        std::replace(file.begin(), file.end(), '\\', '/');
        document = context->LoadDocument(file);
        require(document, "Cannot load " + file);
        static_cast<Canvas*>(get("world"))->paint = [this] {
            auto area = box(get("world"));
            pixels.resize(area.w * area.h * 4);
            render(model.game, view(), fraction, pixels);
            renderer.draw(world, area, pixels, true);
        };
        static_cast<Canvas*>(get("graph"))->paint = [this] {
            model.graph.paint(renderer, box(get("graph")), density);
        };
        document->AddEventListener(Rml::EventId::Click, this);
        document->Show();
        layout();
    }
    ~Screen() { Rml::Shutdown(); }

    View view() {
        auto area = box(get("world"));
        if (!manual) return camera(model.game, area.w, area.h, display.scale);
        auto v = *manual;
        v.left += (v.width-area.w)/2;
        v.top += (v.height-area.h)/2;
        v.width = area.w;
        v.height = area.h;
        return v;
    }
    void zoom(Pixel centre, bool in) {
        auto v = view();
        int scale = std::clamp(v.zoom + (in ? 4 : -4), 4, 128);
        v.left = (v.left + centre.x)*scale/v.zoom - centre.x;
        v.top = (v.top + centre.y)*scale/v.zoom - centre.y;
        v.zoom = scale;
        manual = v;
    }
    void ProcessEvent(Rml::Event& event) override {
        auto target = event.GetTargetElement();
        auto id = target->GetId();
        int i = target->GetAttribute<int>("index", -1);
        auto& game = model.game;
        if (id == "toggle") model.expanded = !model.expanded;
        else if (id == "range") model.graph.range = (model.graph.range+1)%3;
        else if (target->IsClassSet("choice")) {
            auto& line = model.graph.lines.at(i);
            line.selected = !line.selected;
        } else if (target->IsClassSet("command")) {
            if (model.orders.at(i).enabled)
                require(game.apply(model.commands.at(i)) == Admission::allowed, "Command admission changed");
        } else if (id == "unpin") {
            game.unpin();
            manual.reset();
        } else if (id == "edge" && !sizing) get("side")->RemoveProperty("width");
        else if (id == "reset") manual.reset();
        else if (id == "plus" || id == "minus") zoom({view().width/2, view().height/2}, id == "plus");
        else if (id == "world" && !moved) {
            auto area = box(target);
            auto hit = pick(game, view(), fraction, {mouse.x-area.x, mouse.y-area.y});
            if (hit.individual && game.engine().individual(*hit.individual)) {
                game.pin(*hit.individual);
                manual.reset();
            }
        }
        refresh = changed = true;
    }

    void resize(int width) {
        int dp = int(std::round(width/(4*density))) * 4;
        int limit = std::max(308, std::min(560, int(display.width/density)-328));
        get("side")->SetProperty("width", to_string(std::clamp(dp, 308, limit))+"dp");
    }
    void motion(Pixel p) {
        context->ProcessMouseMove(p.x, p.y, 0);
        if (sizing) resize(initial_width+origin.x-p.x);
        if (dragging && (moved || std::hypot(p.x-origin.x, p.y-origin.y) > 3*density)) {
            auto v = view();
            auto prev = moved ? mouse : origin;
            v.left += prev.x-p.x;
            v.top += prev.y-p.y;
            manual = v;
            moved = true;
        }
        mouse = p;
    }
    // SDL events already use surface pixels. The RmlUi context performs dp conversion.
    void input(const SDL_Event& ev) {
        using namespace Rml::Input;
        changed = true;
        if (ev.type == SDL_EVENT_MOUSE_MOTION) motion({int(ev.motion.x), int(ev.motion.y)});
        else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN && ev.button.button == SDL_BUTTON_LEFT) {
            motion({int(ev.button.x), int(ev.button.y)});
            origin = mouse;
            moved = false;
            dragging = context->GetHoverElement() == get("world");
            sizing = context->GetHoverElement() == get("edge");
            initial_width = box(get("side")).w;
            context->ProcessMouseButtonDown(0, 0);
        } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_UP && ev.button.button == SDL_BUTTON_LEFT) {
            motion({int(ev.button.x), int(ev.button.y)});
            context->ProcessMouseButtonUp(0, 0);
            dragging = sizing = false;
        } else if (ev.type == SDL_EVENT_MOUSE_WHEEL) {
            auto area = box(get("world"));
            if (context->GetHoverElement() == get("world"))
                zoom({mouse.x-area.x, mouse.y-area.y}, ev.wheel.y > 0);
            else context->ProcessMouseWheel({-ev.wheel.x, -ev.wheel.y}, 0);
        } else if (ev.type == SDL_EVENT_KEY_DOWN || ev.type == SDL_EVENT_KEY_UP) {
            KeyIdentifier k;
            switch (ev.key.key) {
            case SDLK_LEFT:
            case SDLK_RIGHT:
                if (ev.type == SDL_EVENT_KEY_DOWN && context->GetFocusElement() == get("edge"))
                    resize(box(get("side")).w + int((ev.key.key == SDLK_LEFT ? 16 : -16)*density));
                return;
            case SDLK_TAB: k = KI_TAB; break;
            case SDLK_SPACE: k = KI_SPACE; break;
            case SDLK_RETURN: k = KI_RETURN; break;
            default: return;
            }
            int mod = ev.key.mod & SDL_KMOD_SHIFT ? KM_SHIFT : 0;
            if (ev.type == SDL_EVENT_KEY_DOWN) context->ProcessKeyDown(k, mod);
            else context->ProcessKeyUp(k, mod);
        }
    }

    void tooltip(double now) {
        auto* hover = context->GetHoverElement();
        auto* label = get("tip");
        string title = hover ? hover->GetAttribute<string>("title", "") : "";
        if (title != tip) {
            label->SetProperty("display", "none");
            document->UpdateDocument();
            tip = title;
            tooltip_due = now + .45;
        }
        if (tip.empty()) return;
        if (now < tooltip_due) {
            context->RequestNextUpdate(tooltip_due-now);
            return;
        }
        if (label->IsVisible()) return;
        label->SetInnerRML(tip);
        auto a = box(hover);
        bool command = hover->IsClassSet("command");
        int right = display.width - (command ? a.x-int(12*density) : a.x+a.w);
        int y = command ? std::clamp(a.y, 0, display.height-int(44*density)) : a.y+a.h+int(8*density);
        label->SetProperty("right", to_string(right)+"px");
        label->SetProperty("top", to_string(y)+"px");
        label->SetProperty("display", "block");
        document->UpdateDocument();
    }
    void layout() {
        if (refresh) model.refresh();
        refresh = false;
        string name = model.tr(manual ? manual->plane :
            model.pinned ? model.game.pinned()->last.cell.plane : Plane::surface);
        if (name != model.plane) {
            model.plane = name;
            model.handle.DirtyVariable("plane");
        }
        double now = system.GetElapsedTime();
        context->Update();
        tooltip(now);
        next_update = now + context->GetNextUpdateDelay();
        require(!system.errors, "RmlUi diagnostics during layout");
    }

    Frame frame(double f) {
        auto start = Clock::now();
        bool repaint = changed || refresh || fraction != f || system.GetElapsedTime() >= next_update;
        fraction = f;
        renderer.uploads = 0;
        if (repaint) layout();
        auto laid_out = Clock::now();
        if (repaint) {
            require(context->Render(), "RmlUi render failed");
            check(SDL_RenderPresent(renderer.renderer));
            require(!system.errors, "RmlUi diagnostics during painting");
            changed = false;
        }
        auto end = Clock::now();
        using Ms = std::chrono::duration<double, std::milli>;
        return {Ms(laid_out-start).count(), Ms(end-laid_out).count(), Ms(end-start).count(), renderer.uploads, repaint};
    }

    void send(Key key) {
        SDL_Event event{};
        event.key.key = key == Key::space ? SDLK_SPACE : key == Key::enter ? SDLK_RETURN : SDLK_TAB;
        event.key.mod = key == Key::shift_tab ? SDL_KMOD_SHIFT : SDL_KMOD_NONE;
        for (auto type : {SDL_EVENT_KEY_DOWN, SDL_EVENT_KEY_UP}) {
            event.type = type;
            input(event);
        }
        layout();
    }
    void send(Mouse action) {
        SDL_Rect area{0, 0, display.width, display.height};
        switch (action.region) {
        case Region::worker: {
            auto v = view();
            auto p = project(v, worker(model.game).cell);
            auto w = box(get("world"));
            area = {w.x+p.x-v.zoom/2, w.y+p.y-v.zoom/2, v.zoom, v.zoom};
            break;
        }
        case Region::statistics_toggle: area = box(get("toggle")); break;
        case Region::black_food: area = box(indexed("choice", 2)); break;
        case Region::attack: area = box(indexed("command", 0)); break;
        case Region::inspector_edge: area = box(get("edge")); break;
        case Region::window: break;
        }
        int x = area.x + int(area.w*action.x), y = area.y + int(area.h*action.y);
        SDL_Event event{};
        if (action.event == Pointer::move) {
            event.type = SDL_EVENT_MOUSE_MOTION;
            event.motion.x = float(x);
            event.motion.y = float(y);
        } else {
            event.type = action.event == Pointer::press ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
            event.button.button = SDL_BUTTON_LEFT;
            event.button.x = float(x);
            event.button.y = float(y);
        }
        input(event);
        layout();
    }
    void replay(Moment m, const Script& plan) {
        for (auto& action : plan.actions) {
            if (auto* run = std::get_if<RunTo>(&action)) {
                if (model.game.step() == selection_step)
                    require(model.pinned && model.game.pinned()->last.id == worker(model.game).id, "Picked wrong individual");
                model.game.run_to(run->step);
                refresh = true;
                layout();
            } else if (auto* pointer = std::get_if<Mouse>(&action)) send(*pointer);
            else send(std::get<Key>(action));
        }
        // Let RCSS transitions and the hover delay expire without sleeping.
        system.offset += .6;
        layout();
        system.offset += .2;
        frame(shot_fraction);
        require(model.game.step() == step_of(m), "Wrong game step");
        if (m == Moment::start) {
            require(!model.pinned && !model.expanded, "Expected empty inspector and collapsed statistics");
            return;
        }
        require(model.pinned && model.game.pinned()->gone == (m == Moment::gone), "Pin lost");
        require(model.expanded, "Statistics not open");
        for (auto key : series)
            require(model.graph.lines[int(key)].selected == (int(key) <= 2), "Wrong series selection");
        require(model.events.size() == 8 && get("events")->GetScrollHeight() > get("events")->GetClientHeight(),
                "Transition list is not scrollable");
        if (m == Moment::focus) require(get("range")->IsPseudoClassSet("focus-visible"), "Wrong Tab order");
        if (m == Moment::refused) require(get("tip")->IsVisible() && tip == model.orders[0].detail, "Missing Attack tooltip");
        if (m == Moment::long_text) require(box(get("side")).w == int(308*density), "Resize failed");
    }
};

void capture() {
    for (auto d : shots) for (auto m : moments) {
        auto plan = script(m, d);
        Screen screen(d, plan.strings);
        screen.replay(m, plan);
        auto* s = screen.renderer.surface;
        require(s->pitch == d.width*4, "Unexpected surface stride");
        auto path = shot_path(SHOT_DIR, m, d);
        write_png(path, d.width, d.height, {static_cast<uint8_t*>(s->pixels), size_t(s->pitch*s->h)});
        std::cout << path.filename().string() << std::endl;
    }
}
void check_input() {
    for (auto size : {shots[0], shots[1], shots[3]}) for (int scale : {100, 125, 150, 200}) {
        Display d{size.width, size.height, scale};
        std::cout << d.width << " at " << scale << "%\n";
        for (auto moment : {Moment::long_text, Moment::refused, Moment::focus}) {
            auto plan = script(moment, d);
            Screen screen(d, plan.strings);
            screen.replay(moment, plan);
            auto world = box(screen.get("world"));
            auto side = box(screen.get("side"));
            require(world.w == side.x && world.h > 0 && side.x+side.w == d.width, "Panel bounds");
            if (moment != Moment::focus) continue;
            screen.send(Key::shift_tab);
            require(screen.context->GetFocusElement() == screen.indexed("choice", 9), "Reverse focus");
            screen.send(Key::tab);
            screen.send(Key::enter);
            require(screen.model.graph.samples[0].size() == 32, "Last 32");
            screen.send(Key::space);
            require(screen.model.graph.samples[0].size() == 16, "Last 16");
            if (d != shots[0]) continue;
            screen.send(Key::tab);
            require(screen.context->GetFocusElement() == screen.get("edge"), "Missing resize focus");
            SDL_Event key{};
            key.type = SDL_EVENT_KEY_DOWN;
            key.key.key = SDLK_LEFT;
            screen.input(key);
            screen.layout();
            require(box(screen.get("side")).w == side.w+16, "Keyboard resize");
            screen.send(Key::enter);
            require(box(screen.get("side")).w == side.w, "Keyboard width reset");
            auto events = box(screen.get("events"));
            auto move = [&](int x, int y) {
                screen.send({Pointer::move, Region::window, double(x)/d.width, double(y)/d.height});
            };
            SDL_Event wheel{};
            wheel.type = SDL_EVENT_MOUSE_WHEEL;
            wheel.wheel.y = -1;
            move(events.x+20, events.y+20);
            screen.input(wheel);
            screen.layout();
            require(screen.get("events")->GetScrollTop() > 0, "Wheel did not scroll");
            move(100, 100);
            int zoom = screen.view().zoom;
            screen.input(wheel);
            require(screen.view().zoom < zoom, "World wheel");
            auto before = screen.view();
            screen.send({Pointer::press, Region::window, .2, .2});
            move(320, 144);
            screen.send({Pointer::release, Region::window, .25, .2});
            require(screen.view().left == before.left-64, "World drag");
            auto click = [&](Rml::Element* element) {
                auto a = box(element);
                for (auto event : {Pointer::move, Pointer::press, Pointer::release})
                    screen.send({event, Region::window, (a.x+.5*a.w)/d.width, (a.y+.5*a.h)/d.height});
            };
            click(screen.indexed("command", 2));
            require(screen.model.game.pinned()->last.controlled, "Exchange");
            click(screen.get("unpin"));
            require(!screen.model.game.pinned(), "Unpin");
            click(screen.get("toggle"));
            require(!screen.model.expanded, "Collapse");
        }
    }
}

void benchmark() {
    Measurements results;
    for (size_t c = 0; c < std::size(cases); ++c) {
        auto [d, advancing] = cases[c];
        auto plan = script(Moment::pinned, d);
        Screen screen(d, plan.strings);
        screen.replay(Moment::pinned, plan);
        for (int i = 0; i < frame_count; ++i) {
            if (advancing && i%frames_per_step == 0) {
                screen.model.game.advance();
                screen.refresh = true;
            }
            results[c].push_back(screen.frame(advancing ? (i%frames_per_step+1.)/frames_per_step : shot_fraction));
        }
    }
    write_bench(SHOT_DIR, results);
}
} // namespace ui

int run_trial(bool measure, bool test) try {
    ui::check(SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE));
    ui::check(SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software", SDL_HINT_OVERRIDE));
    ui::check(SDL_Init(SDL_INIT_VIDEO));
    if (test) ui::check_input();
    else if (measure) ui::benchmark();
    else ui::capture();
    SDL_Quit();
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    SDL_Quit();
    return 1;
}
