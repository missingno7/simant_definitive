#include "app.hpp"

namespace frontend {
Assets::Assets() {
    auto root = SDL_getenv("SIMANT_ASSETS");
    if (!root || !*root)
        throw std::runtime_error("Set SIMANT_ASSETS to the original SHARED and HCEGANT directory");
    auto directory = std::filesystem::path(std::u8string(root, root + SDL_strlen(root)));
    auto shared = resources::read_database(directory, "SHARED");
    graphics = resources::read_database(directory, "HCEGANT");
    sine = resources::decode_sine(shared);
    content = resources::decode_content(shared, graphics);
}

// The only non-ASCII Mac Roman bytes in these original message and rating lists.
// See design_kit.py's text decoder and SHARED lists 10048 and 1900.
static String originalText(const String& bytes) {
    String result;
    for (char c : bytes) {
        if (Uint8(c) < 128)
            result += c;
        else if (Uint8(c) == 0xd5)
            result += "’";
        else if (Uint8(c) == 0xaa)
            result += "™";
        else
            throw std::runtime_error("Unhandled game text byte " + std::to_string(Uint8(c)));
    }
    return result;
}

String Assets::lineAt(int key, int index) const {
    auto it = content->lists.find(key);
    if (it == content->lists.end() || size_t(index) >= it->second.size())
        throw std::runtime_error("Missing game string " + std::to_string(key) + "/" + std::to_string(index));
    return originalText(it->second[size_t(index)]);
}

App::App(SDL_Renderer* r, const Assets& data, EngineSeeds initial, bool randomSeeds)
    : ui(r), world(data.graphics), assets(data), game(GameType::quick, initial, data.sine), seeds(initial),
      randomize(randomSeeds) {
    refresh();
}

void App::setScale(int setting) {
    scaleSetting = setting;
    ui.scale = std::min(maxScale, setting ? setting : defaultScale);
    dirty = true;
}

void App::resize(int w, int h, float density, int percent) {
    ui.width = w;
    ui.height = h;
    maxScale = std::min({w * 100 / 1280, h * 100 / 720, 250}) / 25 * 25;
    if (maxScale < 75) throw std::runtime_error("Minimum drawable size is 960 x 540");
    int resolution = h >= 2000 ? 200 : h >= 1700 ? 150 : h >= 1300 ? 125 : 100;
    defaultScale = std::max(resolution, int(density * 4 + .5f) * 25);
    setScale(percent ? percent : scaleSetting);
    close();
    if (!started) {
        world.resize({0, 0, w, h});
        world.show({Plane::surface, 64, 32});
    }
}

void App::notify(String s) {
    message = std::move(s);
    messageMs = 2800;
    dirty = true;
}

void App::refresh() {
    auto old = actor;
    state = game.state();
    if (state.decision) resultText.clear();
    actor = game.individual(state.player.body);
    for (auto& e : game.take_events()) {
        if (auto a = std::get_if<Advice>(&e.data))
            advice = a->message == AdviceKey::clear ? "" : assets.lineAt(1020, int(a->message));
        if (auto p = std::get_if<Prompt>(&e.data)) notify(assets.lineAt(1010, int(p->message)));
        if (auto n = std::get_if<Notice>(&e.data)) notify(assets.lineAt(1010, 23 + int(n->message)));
        if (auto o = std::get_if<OrderEnded>(&e.data))
            if (o->outcome == OrderOutcome::refused || o->outcome == OrderOutcome::blocked ||
                o->outcome == OrderOutcome::target_gone)
                notify(ui.tr("refused"));
        if (auto picture = std::get_if<Picture>(&e.data)) {
            String s;
            auto list = assets.content->lists.find(int(picture->text));
            if (list == assets.content->lists.end())
                throw std::runtime_error("Missing picture text " + std::to_string(int(picture->text)));
            for (const auto& lineText : list->second) {
                if (!s.empty()) s += " ";
                s += originalText(lineText);
            }
            if (state.decision)
                resultText = s;
            else
                notify(s);
        }
    }
    game.take_audio();
    game.take_transitions();
    world.invalidate();
    if (state.decision) {
        settings = false;
        close();
        page = 0;
        ui.focus.clear();
    }
    if (started && actor && (!old || old->cell.plane != actor->cell.plane || old->id != actor->id)) {
        close();
        focusPlayer();
    } else if (actor && world.following && !target)
        world.show(actor->cell, true);
    dirty = true;
}

void App::apply(Command command) {
    auto admission = game.can(command);
    if (admission == Admission::allowed && game.apply(command) != admission)
        throw std::logic_error("Command admission changed during dispatch");
    if (admission == Admission::allowed)
        refresh();
    else
        notify(reason(admission));
}

void App::start(GameType type) {
    started = true;
    advice.clear();
    resultText.clear();
    messageMs = credit = 0;
    ui.focus.clear();
    world.zoom = std::clamp((ui.width + 220) / 440, 2, 8);
    if (randomize) seeds = {SDL_rand_bits(), uint16_t(SDL_rand_bits()), SDL_rand_bits()};
    apply(NewGame{type, seeds});
    focusPlayer();
}

void App::step(unsigned count) {
    if (!started || settings) return;
    while (count-- && !game.pending() && !game.over()) {
        bool completed = game.step();
        if (completed || game.pending()) refresh();
        if (!completed) break;
    }
}

void App::advance(int ms) {
    if (!started || settings || state.decision || game.over()) return;
    // 54.63 logical ticks/s gives 6.07 steps/s at Normal. Keep fractions across frames.
    credit += ms * 5463;
    unsigned ticks = unsigned(credit / 100000);
    credit %= 100000;
    unsigned interval = speed == "slow" ? 21 : speed == "normal" ? Engine::normal : speed == "fast" ? 4 : 1;
    if (ticks && (game.advance(ticks, interval) || game.pending())) refresh();
}

void App::animate(int ms) {
    dirty |= ui.animate(ms);
    if (settings && panelTime < 160) {
        panelTime = std::min(160, panelTime + ms);
        dirty = true;
    }
    if (messageMs > 0 && (messageMs -= ms) <= 0) dirty = true;
    if (!started || settings || state.decision || target || captured || ui.keyboard ||
        !contains(world.area, pointer) || ui.hit(pointer))
        return;
    int margin = ui.px(10);
    int dx = int(pointer.x >= world.area.w - margin) - int(pointer.x < margin);
    int dy = int(pointer.y >= world.area.y + world.area.h - margin) - int(pointer.y < world.area.y + margin);
    if (dx || dy) {
        world.pan(dx * ms / 2, dy * ms / 2);
        dirty = true;
    }
}

bool App::frame() {
    if (!dirty) return false;
    ui.begin();
    if (started)
        play();
    else
        title();
    ui.tooltip();
    ui.end();
    ui.paint();
    dirty = false;
    return true;
}

void App::focusPlayer() {
    if (actor) world.show(actor->cell, true);
}

void App::view(Plane plane) {
    close();
    if (actor && actor->cell.plane == plane)
        focusPlayer();
    else {
        Location at{plane, 32, 8};
        if (plane == Plane::surface) {
            at = {plane, 64, 32};
            auto side = world.plane == Plane::red_nest ? Side::red : Side::black;
            auto surface = game.plane(plane).value();
            for (auto& cell : surface.cells)
                if (cell.entrance && cell.entrance->colony == side) {
                    at = cell.at;
                    break;
                }
        }
        world.show(at);
    }
}

void App::close() {
    target.reset();
    cursor.reset();
    actions.clear();
    captured = dragging = false;
    ui.down.clear();
    ui.hot.clear();
    dirty = true;
}
} // namespace frontend
