#include "simant/oracle/runner.hpp"

#include <algorithm>
#include <limits>
#include <sstream>
#include <utility>

#include "registry.hpp"
#include "simant/binding.hpp"
#include "simant/presentation.hpp"

namespace simant::oracle {
namespace {

using Value = std::int64_t;
using std::to_string;
using std::string;

string difference(const string& label, Value expected, Value actual) {
    return label + " expected " + to_string(expected) + ", actual " + to_string(actual);
}

const Binding* resolve(std::string_view name) {
    for (const auto& b : bindings())
        if (b.name == name) return &b;
    return nullptr;
}

void check_names(const Json& test, Comparison& result) {
    auto check = [&](const Json& run) {
        const auto& name = run.at("name").str();
        auto* b = resolve(name);
        string missing;
        if (!b) missing = name;
        else if (auto* field = run.find("field")) {
            if (std::ranges::find(b->fields, field->str()) == b->fields.end())
                missing = name + "." + field->str();
        }
        if (!missing.empty()) {
            if (result.divergence.empty()) result.divergence = "unbound name " + missing;
            result.unbound.insert(missing);
        }
    };
    for (auto key : {"pre", "post", "unchanged_writes"})
        for (auto& run : test.at(key).array()) check(run);
    for (auto& e : test.at("effects").array()) {
        for (auto& a : e.at("arguments").array())
            if (std::holds_alternative<Json::Object>(a.value) && a.find("name")) check(a);
        if (auto* writes = e.at("supplied").find("writes"))
            for (auto& run : writes->array()) check(run);
    }
}

struct Type {
    std::string_view name;
    Value min, max;
};
constexpr Type types[] = {{"i8", -128, 127}, {"u8", 0, 255}, {"i16", -32768, 32767},
                          {"u16", 0, 65535}, {"i32", -2147483648LL, 2147483647},
                          {"u32", 0, 4294967295LL}};

// A run advances the record index, keeping its canonical leaf path fixed.
template<class F>
void elements(const Json& runs, F visit) {
    for (auto& run : runs.array()) {
        auto& name = run.at("name").str();
        auto& b = binding(name);
        const auto& type = types[static_cast<std::size_t>(b.type)];
        if (type.name != run.at("type").str()) throw Fault("wrong element type for " + name);
        std::size_t stride = 1, offset = 0;
        if (auto* field = run.find("field")) {
            auto it = std::ranges::find(b.fields, field->str());
            if (it == b.fields.end()) throw Fault("unknown field " + name + "." + field->str());
            stride = b.fields.size();
            offset = static_cast<std::size_t>(it - b.fields.begin());
        }
        auto first = run.at("index").integer();
        auto& values = run.at("values").array();
        if (first < 0 || !std::in_range<std::size_t>(first) || values.empty() ||
            values.size() > b.count / stride ||
            static_cast<std::size_t>(first) > b.count / stride - values.size())
            throw Fault("invalid run for " + name + "[" + to_string(first) + "]");
        auto i = static_cast<std::size_t>(first) * stride + offset;
        for (auto& v : values) {
            auto n = v.integer();
            if (n < type.min || n > type.max) throw Fault("value outside " + name + " element type");
            visit(b, i, n);
            i += stride;
        }
    }
}

string location(const Binding& b, std::size_t i) {
    return string(b.name) + "[" + to_string(i) + "]";
}

// Missing optional resource words are distinct from every numeric value.
constexpr Value missing = std::numeric_limits<Value>::min();
Value sample(const Binding& b, const Game& g, std::size_t i) {
    return b.present && !b.present(g, i) ? missing : b.get(g, i);
}

struct Snapshot {
    struct Slot {
        Value before;
        bool observed, listed, may_change;
    };
    std::vector<std::size_t> offsets;
    std::vector<Slot> slots;

    Snapshot(Game& g, const Json& pre) {
        std::size_t size = 0;
        for (auto& b : bindings()) {
            offsets.push_back(size);
            size += b.count;
        }
        slots.resize(size);
        elements(pre, [&](const Binding& b, std::size_t i, Value v) {
            auto& s = slot(b, i);
            if (s.observed) throw Fault("duplicate pre " + location(b, i));
            s.observed = true;
            b.set(g, i, v);
        });
    }

    Slot& slot(const Binding& b, std::size_t i) {
        return slots[offsets[static_cast<std::size_t>(&b - bindings().data())] + i];
    }
    void capture(const Game& g) {
        std::size_t n = 0;
        for (auto& b : bindings())
            for (std::size_t i = 0; i < b.count; ++i) slots[n++].before = sample(b, g, i);
    }

    string compare(const Game& g, const Json& test) {
        string error;
        auto compare_runs = [&](const Json& runs, bool changed) {
            elements(runs, [&](const Binding& b, std::size_t i, Value expected) {
                if (!error.empty()) return;
                auto& s = slot(b, i);
                if (s.listed) throw Fault("duplicate write " + location(b, i));
                s.listed = true;
                // Unobserved write-only destinations can differ from a fresh
                // Game even when unchanged relative to the original frame.
                s.may_change = changed || !s.observed;
                auto actual = sample(b, g, i);
                if (actual != expected)
                    error = difference("state " + location(b, i), expected, actual);
            });
        };
        compare_runs(test.at("post"), true);
        if (error.empty()) compare_runs(test.at("unchanged_writes"), false);
        if (!error.empty()) return error;

        std::size_t n = 0;
        for (auto& b : bindings()) {
            // Generator state has its own complete postcondition, rng_after.
            if (b.name == "runtime_lcg" || b.name == "simulation_lfsr_state") {
                n += b.count;
                continue;
            }
            for (std::size_t i = 0; i < b.count; ++i) {
                auto& s = slots[n++];
                if (s.may_change) continue;
                auto actual = sample(b, g, i);
                if (actual != s.before)
                    return difference("unexpected write " + location(b, i), s.before, actual);
            }
        }
        return {};
    }
};

struct Trace : DrawSink {
    std::vector<Draw> draws;
    void record(Draw draw) override { draws.push_back(draw); }

    string compare(const Json::Array& expected) const {
        for (std::size_t i = 0; i < std::max(draws.size(), expected.size()); ++i) {
            const Json* e = i < expected.size() ? &expected[i] : nullptr;
            const Draw* d = i < draws.size() ? &draws[i] : nullptr;
            if (e && d && e->at("stream").str() == std::string_view(&d->stream, 1) &&
                e->at("primitive").str() == d->primitive &&
                !e->find(d->masked ? "range" : "mask") &&
                e->find(d->masked ? "mask" : "range") &&
                e->at(d->masked ? "mask" : "range").integer() == d->parameter &&
                e->at("result").integer() == d->result.raw()) continue;
            std::ostringstream s;
            s << "draw[" << i << "] expected ";
            if (e) {
                s << e->at("stream").str() << " " << e->at("primitive").str();
                for (auto key : {"mask", "range"})
                    if (auto* v = e->find(key)) s << " " << key << "=" << v->integer();
                s << " result=" << e->at("result").integer();
            } else s << "<none>";
            s << ", actual ";
            if (d) s << d->stream << " " << d->primitive << (d->masked ? " mask=" : " range=")
                     << d->parameter << " result=" << d->result.raw();
            else s << "<none>";
            return s.str();
        }
        return {};
    }
};

string describe(const EffectArg& arg) {
    if (arg.kind == EffectArg::Kind::number) return to_string(arg.value);
    if (arg.kind == EffectArg::Kind::output) return "out " + string(arg.name);
    return string(arg.name) + "[" + to_string(arg.value) + "]";
}

string describe(const Json& arg) {
    if (std::holds_alternative<Value>(arg.value)) return to_string(arg.integer());
    if (auto* out = arg.find("out")) return "out " + out->str();
    return arg.at("name").str() + "[" + to_string(arg.at("index").integer()) + "]";
}

struct Effects : EffectSink {
    Game& game;
    const Json::Array& calls;
    std::size_t next = 0;
    string error;

    Effects(Game& g, const Json::Array& expected) : game(g), calls(expected) {}

    EffectReply call(std::string_view callee, std::span<const EffectArg> args) override {
        const auto i = next++;
        auto fail = [&](const string& reason) {
            if (error.empty()) error = "effect[" + to_string(i) + "] " + reason;
            return EffectReply{};
        };
        if (i >= calls.size()) return fail("expected <none>, actual " + string(callee));
        auto& e = calls[i];
        const auto& expected = e.at("callee").str();
        if (callee != expected)
            return fail("effect not reported: expected " + expected + ", actual " + string(callee));
        auto& a = e.at("arguments").array();
        if (a.size() != args.size())
            return fail(expected + " argument count expected " + to_string(a.size()) +
                        ", actual " + to_string(args.size()));
        for (std::size_t j = 0; j < a.size(); ++j) {
            auto want = describe(a[j]), got = describe(args[j]);
            if (want != got) return fail(expected + " argument[" + to_string(j) + "] expected " +
                                         want + ", actual " + got);
        }

        EffectReply response;
        auto& supplied = e.at("supplied");
        if ((callee == "TickCount" || callee == "mySoundIsDone") && !supplied.find("return"))
            return fail(expected + " missing return");
        if ((callee == "BlockMove" || callee == "gr_BitMapSize" || callee == "win_GetObjRect") &&
            !supplied.find("out")) return fail(expected + " missing out");
        if (callee == "OverlayTileSet" && !supplied.find("writes"))
            return fail(expected + " missing writes");
        for (auto& [key, data] : supplied.object()) {
            if (key == "return") response.result = data.integer();
            else if (key == "out") {
                for (auto& value : data.array()) response.out.push_back(value.integer());
            } else if (key == "writes") {
                elements(data, [&](const Binding& b, std::size_t index, Value value) {
                    b.set(game, index, value);
                });
            } else throw Fault("unknown supplied data " + key + " for " + expected);
        }
        if (callee == "BlockMove") {
            // Validate the source at the boundary before supplying any bytes.
            const auto& b = binding(args[0].name);
            for (std::size_t j = 0; j < response.out.size(); ++j) {
                auto k = static_cast<std::size_t>(args[0].value) + j;
                auto actual = b.get(game, k);
                if (response.out[j] != actual)
                    return fail(difference("BlockMove source " + location(b, k), response.out[j], actual));
            }
        }
        return response;
    }

    string compare() const {
        if (!error.empty()) return error;
        if (next < calls.size())
            return "effect[" + to_string(next) + "] effect not reported: expected " +
                   calls[next].at("callee").str() + ", actual <none>";
        // Compare all DOS calls, including muted calls, no-ops and polls.
        // Independently check the audible projection onto semantic requests.
        std::size_t audio = 0;
        std::vector<AudioRequest> audible;
        const auto& requests = game.audio_trace->calls;
        for (const auto& entry : calls) {
            const auto& api = entry.at("callee").str();
            if (api != "myBeginSound" && api != "myBeginSoundReverse" && api != "myBeginSong" &&
                api != "StopSong" && api != "mySoundIsDone" && api != "mySongIsDone" &&
                api != "TryAntTheme" && api != "MakeBark" && api != "myServiceSong" &&
                api != "myBeginSoundSection" && api != "myBeginSoundList" && api != "MusicInit" &&
                !api.starts_with("snd_")) continue;
            const auto& args = entry.at("arguments").array();
            if (audio == requests.size() || requests[audio].api != api ||
                requests[audio].count != args.size()) return "audio dispatch mismatch for " + api;
            const auto& request = requests[audio++];
            for (std::size_t j = 0; j < args.size(); ++j)
                if (request.args[j].raw() != args[j].integer())
                    return difference("audio " + api, args[j].integer(), request.args[j].raw());
            using Kind = AudioRequest::Kind;
            if ((api == "myBeginSound" || api == "myBeginSoundReverse") && request.effects)
                audible.push_back({Kind::effect, i16::wrap(args.at(0).integer()), request.tick});
            if (api == "myBeginSong" && request.music)
                audible.push_back({Kind::music, i16::wrap(args.at(0).integer()), request.tick});
            if (api == "StopSong") audible.push_back({Kind::stop_music, 0, request.tick});
            if (api == "snd_start_effect_one_if_music" && request.music)
                audible.push_back({Kind::effect, 1, request.tick});
        }
        if (audible != game.audio) return "semantic audio requests differ from captured dispatches";
        if (audio != requests.size()) return "unexpected audio dispatch " + string(requests[audio].api);
        return {};
    }
};

Value unsigned_value(const Json& j, int bits) {
    auto n = j.integer();
    if (n < 0 || n >= (Value{1} << bits)) throw Fault("input outside u" + to_string(bits));
    return n;
}

string execute(Adapter adapter, const Json& test) {
    Game g;
    Snapshot snapshot(g, test.at("pre"));
    auto& seed = test.at("rng_before");
    g.sim.seed(u16::wrap(unsigned_value(seed.at("S"), 16)));
    g.runtime = RuntimeRng(u32::wrap(unsigned_value(seed.at("R"), 32)));
    Call call{g, test.at("arguments").array(), {}};
    if (auto* inputs = test.find("inputs")) {
        std::set<std::string_view> seen;
        for (auto& sample : inputs->array()) {
            auto& name = sample.at("name").str();
            if (!seen.insert(name).second) throw Fault("duplicate platform input " + name);
            if (name == "bios_keyboard_flags" && sample.at("width").integer() == 8)
                call.modifiers = u8::wrap(unsigned_value(sample.at("value"), 8));
            else if (name == "bios_tick_count" && sample.at("width").integer() == 32)
                call.platform_count = u32::wrap(unsigned_value(sample.at("value"), 32));
            else throw Fault("unsupported platform input " + name);
        }
    }
    Trace trace;
    Effects effects(g, test.at("effects").array());
    AudioTrace audio;
    g.audio_trace = &audio;
    g.effects = &effects;
    g.sim.trace(&trace);
    g.runtime.trace(&trace);
    snapshot.capture(g);

    Result actual;
    string fault;
    try {
        actual = adapter(call);
    } catch (const std::exception& e) {
        fault = e.what();
    }

    if (auto diff = trace.compare(test.at("draws").array()); !diff.empty()) return diff;
    if (auto diff = effects.compare(); !diff.empty()) return diff;
    if (!fault.empty()) return "call failed: " + fault;
    const auto& type = test.at("return_type").str();
    const auto& value = test.at("return");
    if (type != actual.type) return "return type expected " + type + ", actual " + string(actual.type);
    if (type == "void") {
        if (!value.null()) return "return expected " + to_string(value.integer()) + ", actual void";
    } else if (value.integer() != actual.value)
        return difference("return", value.integer(), actual.value);
    const auto& outputs = test.at("outputs").object();
    for (auto& [name, expected] : outputs) {
        auto it = call.outputs.find(name);
        if (it == call.outputs.end()) return "output " + name + " missing";
        if (expected.integer() != it->second.raw())
            return difference("output " + name, expected.integer(), it->second.raw());
    }
    for (auto& [name, n] : call.outputs)
        if (!outputs.contains(name)) return "unexpected output " + name + "=" + to_string(n.raw());

    if (auto diff = snapshot.compare(g, test); !diff.empty()) return diff;
    const auto& after = test.at("rng_after");
    if (after.at("S").integer() != g.sim.state().raw())
        return difference("rng_after.S", after.at("S").integer(), g.sim.state().raw());
    if (after.at("R").integer() != g.runtime.state().raw())
        return difference("rng_after.R", after.at("R").integer(), g.runtime.state().raw());
    return {};
}

}  // namespace

bool implemented(std::string_view function) { return lookup(function) != nullptr; }

Comparison run_case(std::string_view function, const Json& test) {
    Comparison result;
    try {
        auto adapter = lookup(function);
        if (!adapter) throw Fault("not implemented: " + string(function));
        if (!test.at("portable").boolean()) throw Fault("non-portable case");
        check_names(test, result);
        if (result.unbound.empty()) result.divergence = execute(adapter, test);
    } catch (const std::exception& e) {
        result.divergence = e.what();
    }
    return result;
}

}  // namespace simant::oracle
