#include "simant/control_commands.hpp"
#include "simant/mixer.hpp"
#include "simant/oracle/json.hpp"
#include "simant/oracle/scenario.hpp"
#include "simant/oracle/snapshot.hpp"

#include <cstdlib>
#include <iostream>
#include <random>

namespace {
using namespace simant;
using Kind = AudioRequest::Kind;
using Op = Command::Kind;

enum class Output { none, dac, instant, long_asset, random, no_music, no_effects, mute, toggle };

struct Observation {
    std::uint64_t digest;
    u16 sim;
    u32 runtime, tick;
    bool operator==(const Observation&) const = default;
};

Observation observe(const Game& g, std::uint32_t pass) {
    // Same FNV-1a input as soak, independently per pass, including idle passes.
    std::uint64_t digest = 14695981039346656037ULL;
    for (char c : oracle::snapshot(g, pass) + '\n')
        digest = (digest ^ static_cast<unsigned char>(c)) * 1099511628211ULL;
    return {digest, g.sim.state(), g.runtime.state(), g.schedule.clock.tick};
}

// This consumer receives only values. A duration report has nowhere to go
// except its own expiry calculation, even when it uses its own RNG.
struct Stub {
    Output output;
    std::minstd_rand rng{919};
    std::uint64_t expires{};
    unsigned assets{};

    std::uint64_t length() {
        if (output == Output::instant) return 0;
        if (output == Output::long_asset) return 1ULL << 40;
        return rng();
    }

    void dispatch(AudioRequest r) {
        if (r.kind == Kind::stop_music) expires = 0;
        if (r.kind == Kind::music || r.kind == Kind::queue_music || r.kind == Kind::effect) {
            expires = r.tick.raw() + length();
            if (output == Output::instant && expires != r.tick.raw()) throw Fault("late instant asset");
            if (output == Output::long_asset && expires <= UINT32_MAX) throw Fault("short long asset");
            ++assets;
        }
    }
};

struct Dac {
    audio::Mixer mixer;
    u32 tick;
    bool started{}, muted{}, heard{};
    unsigned changes{};

    void advance(u32 now) {
        if (now - tick > 16384) throw Fault("audio test: invalid interval");
        while (tick != now) {
            const auto pcm = mixer.render_tick();
            if (!heard) for (auto sample : pcm) heard |= sample != 128;
            ++tick;
        }
    }

    void consume(std::span<const AudioRequest> requests, u32 now, Output output, std::uint32_t pass) {
        if (!started) {
            if (requests.empty()) throw Fault("audio test: missing intro");
            tick = requests.front().tick;
            started = true;
        }
        const bool quiet = output == Output::mute || (output == Output::toggle && (pass / 9) % 2);
        if (quiet && !muted) mixer.dispatch({Kind::stop_music, 0, tick});
        if (muted != quiet) ++changes;
        muted = quiet;
        for (const auto& r : requests) {
            advance(r.tick);
            if (quiet || (r.kind == Kind::effect ? output == Output::no_effects : output == Output::no_music))
                continue;
            mixer.dispatch(r);
        }
        advance(now);
        mixer.finish_pass();
    }
};

void random_input(Game& g, std::minstd_rand& rng) {
    const auto value = rng();
    switch (rng() % 8) {
    case 0: submit(g, {Op::pause}); break;
    case 1: submit(g, {Op::speed, i16::wrap(value % 4)}); break;
    case 2: submit(g, {Op::option_toggle, i16::wrap(1 + value % 2)}); break;
    case 3: submit(g, {Op::plane, i16::wrap(1 + value % 3)}); break;
    case 4: submit(g, {Op::recruit, value % 2 ? i16{5} : i16{10}}); break;
    case 5: submit(g, {Op::release, i16::wrap(value % 2)}); break;
    case 6: submit(g, {Op::silly}); break;
    default: break;
    }
}

void compare(const oracle::Data& data, const audio::Bank& bank,
             const std::filesystem::path& captures, std::string_view name) {
    const bool soak = name == "random";
    std::vector<Observation> reference;
    for (auto output : {Output::none, Output::dac, Output::instant, Output::long_asset,
                        Output::random, Output::no_music, Output::no_effects, Output::mute, Output::toggle}) {
        oracle::Scenario script;
        if (soak) {
            script.seeds = {12345, 305419896, {}};
            for (i16 i = 0; i < 3; ++i) script.seeds.startup_ticks[i] = i + 2;
        } else script = oracle::read_scenario(oracle::read_json(captures / name / "scenario.json"), data);
        auto storage = std::make_unique<Game>();
        auto& g = *storage;
        data.prepare(g);
        oracle::start(g, script);
        oracle::Run run{script};
        std::minstd_rand inputs{30300};
        Stub stub{output};
        std::optional<Dac> dac;
        const bool use_stub = output == Output::instant || output == Output::long_asset || output == Output::random;
        if (output != Output::none && !use_stub) dac.emplace(Dac{audio::Mixer(bank), {}});
        std::uint32_t pass = 0;
        for (;;) {
            if (soak) random_input(g, inputs);
            const bool last = run.pass(g, nullptr);
            ++pass;
            if (output == Output::none) g.audio.clear();
            else {
                const auto requests = take_audio_requests(g);
                if (dac) dac->consume(requests, g.schedule.clock.tick, output, pass);
                else for (const auto& r : requests) stub.dispatch(r);
            }
            const auto state = observe(g, pass);
            if (output == Output::none) reference.push_back(state);
            else if (pass > reference.size() || reference[pass - 1] != state)
                throw Fault(std::string(name) + " divergence on pass " + std::to_string(pass) +
                            " output " + std::to_string(static_cast<int>(output)));
            if (soak ? pass == 256 : last) break;
            if (last) throw Fault("unexpected random game end");
        }
        if (pass != reference.size()) throw Fault("different pass count");
        if (output == Output::dac && !dac->heard) throw Fault("silent DAC");
        if (output == Output::mute && dac->heard) throw Fault("unexpected sound while muted");
        if (output == Output::toggle && dac->changes < 2) throw Fault("missing mid-game toggles");
        if (use_stub && !stub.assets) throw Fault("stub never received audio");
        if (output == Output::random && stub.rng == std::minstd_rand{919}) throw Fault("unused backend RNG");
    }
    std::cout << name << ": " << reference.size() << " identical passes across nine outputs\n";
}

// Also exercise the actual saved options. Pair each toggle around a whole
// pass so the complete snapshot (including both option words) must match.
// The ant-lion case reaches predator death, AnimYellowFight and YellowBirth.
void menu_switches(const oracle::Data& data, const std::filesystem::path& captures) {
    const auto script = oracle::read_scenario(oracle::read_json(captures / "player-ant-lion/scenario.json"), data);
    auto normal = std::make_unique<Game>();
    data.prepare(*normal);
    oracle::start(*normal, script);
    auto muted = std::make_unique<Game>(*normal);
    oracle::Run a{script}, b{script};
    for (std::uint32_t pass = 1;; ++pass) {
        const auto toggle = [&] {
            toggle_option(*muted, option::music);
            toggle_option(*muted, option::sound_effects);
        };
        toggle();
        const bool last = a.pass(*normal, nullptr);
        if (b.pass(*muted, nullptr) != last) throw Fault("mute changed game end");
        toggle();
        if (observe(*normal, pass) != observe(*muted, pass))
            throw Fault("saved options changed ant-lion pass " + std::to_string(pass));
        normal->audio.clear();
        muted->audio.clear();
        if (last) break;
    }
}
}  // namespace

int main() try {
    const auto* assets = std::getenv("SIMANT_ASSETS");
    const auto* captures = std::getenv("SIMANT_SCENARIOS");
    if (!assets || !captures) return 77;
    const simant::oracle::Data data(assets);
    const simant::audio::Bank bank(simant::resources::read_database(assets, "SOUND"));
    for (auto name : {"quick-views", "player-ant-lion", "full-loss", "random"})
        compare(data, bank, captures, name);
    menu_switches(data, captures);
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
