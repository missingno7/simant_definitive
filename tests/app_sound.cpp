#include "../core/src/session_internal.hpp"
#include "check.hpp"
#include "sound.hpp"
#include "simant/game_commands.hpp"
#include "simant/oracle/scenario.hpp"

#include <cstdlib>
#include <tuple>

using namespace simant;

// Supply the same dismissal either in one reply or in small chunks like
// the live event loop. Record the stream rather than sleeping on a device.
struct Waits final : SessionInput {
    Game& game;
    app::Sound* sound;
    u16 limit;
    std::vector<int> animations;

    Waits(Game& g, app::Sound* output, u16 cap) : game(g), sound(output), limit(cap) {}

    u16 notice(const Request& p) override {
        const auto ticks = std::min(p.ticks, limit);
        const auto before = game.schedule.clock.tick;
        if (sound) {
            sound->submit(game);
            for (u16 i = 0; i < ticks; ++i) sound->wait(game, 1, true);
        }
        CHECK(game.schedule.clock.tick == before);
        return ticks;
    }

    u16 animation(const Request& p, const Progress& advance) override {
        if (p.illustration.key == 9200 || p.illustration.key == 12000 || p.illustration.key == 16200)
            animations.push_back(static_cast<int>(p.illustration.key.raw()));
        const auto ticks = std::min(p.ticks, limit);
        if (sound) {
            sound->submit(game);
            const auto before = game.schedule.clock.tick;
            const auto first = game.audio.requests.size();
            for (u16 i = 3; i <= ticks; i += 3) {
                advance(i);
                sound->submit(game);
                CHECK(game.schedule.clock.tick == before + i);
            }
            // Secondary effects must already be issued while the card is up.
            if (p.illustration.key == 9200 || p.illustration.key == 12000) {
                i16 id = 45;
                if (p.illustration.key == 9200) id = 37;
                auto later = std::span(game.audio.requests).subspan(first);
                CHECK(std::ranges::any_of(later, [&](const AudioRequest& r) {
                    return r.api == "myBeginSound" && r.args[0] == id;
                }));
            }
        }
        return ticks;
    }

    u16 end_dialog(const Request& request, u16 ticks, const Progress& advance) override {
        animations.push_back(-1);
        CHECK(request.kind == RequestKind::result && request.ticks == ticks);
        return animation(request, advance);
    }
    Command relocate(const Game&, const Request&) override { throw Fault("unexpected relocation"); }
};

static auto recording(const char* assets, bool incremental, u16 limit) {
    auto storage = std::make_unique<Game>();
    auto& g = *storage;
    oracle::Data(assets).prepare(g);
    app::Sound sound(assets, g);
    SessionSeeds seeds{12345, 305419896, {}};
    for (i16 i = 0; i < 3; ++i) seeds.startup_ticks[i] = i+2;
    start_quick(g, seeds);
    const std::string path = "dialog-test.wav";
    sound.open(g, path);
    Waits waits(g, incremental ? &sound : nullptr, limit);
    g.input = &waits;
    const auto start = g.schedule.clock.tick;
    effect(g, "myBeginSound", {42, 0, 126});
    run_picture_window(g, 270, 9110, 0);
    ActionInput eating{u8{0}, {true, {}, &g.schedule.clock}, Window::edit};
    eating_dialog(g, eating);
    for (int cause : {1, 2}) {
        ActionInput input{u8{0}, {true, {}, &g.schedule.clock}, Window::edit};
        yellow_death(g, i16::wrap(cause), input);
    }
    Command payoff{Command::Kind::cheat};
    payoff.cheat = Cheat::payoff_animation;
    apply_command(g, payoff);
    open_end_dialog(g);
    continue_end_dialog(g, 1800);
    CHECK(waits.animations == std::vector<int>({12000, 9200, 16200, -1}));
    sound.finish_pass(g);
    g.audio.requests.clear();
    sound.shutdown(g);
    std::ifstream file(path, std::ios::binary);
    std::string wav(std::istreambuf_iterator<char>{file}, {});
    file.close();
    std::filesystem::remove(path);
    CHECK(wav.size() > 44);
    return std::tuple{g.schedule.clock.tick - start, g.sim.state(), g.runtime.state(), std::move(wav)};
}

int main() try {
    const auto* assets = std::getenv("SIMANT_ASSETS");
    if (!assets) return 77;
    for (int cap : {38, 1800}) {
        auto limit = u16::wrap(cap);
        auto paced = recording(assets, true, limit);
        auto single = recording(assets, false, limit);
        if (paced != single) {
            const auto& a = std::get<3>(paced);
            const auto& b = std::get<3>(single);
            std::fprintf(stderr,"cap %d, ticks %u/%u, lengths %zu/%zu, first diff %td\n",
                cap,std::get<0>(paced).raw(),std::get<0>(single).raw(),a.size(),b.size(),
                std::ranges::mismatch(a,b).in1-a.begin());
        }
        CHECK(paced == single);
    }
    return simant_test::result();
} catch (const std::exception& e) {
    std::fprintf(stderr, "%s\n", e.what());
    return 1;
}
