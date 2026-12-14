#pragma once
#include "simant/engine.hpp"
#include "simant/step.hpp"
#include "check.hpp"
#include <stdexcept>

namespace persistence_test {
using namespace simant;

inline SineTable sine() {
    SineTable s;
    for (unsigned i = 0; i < 64; ++i) s[i] = static_cast<std::int16_t>(i * 512);
    return s;
}

inline void drain(Engine& game) {
    game.take_audio();
    game.take_events();
    game.take_transitions();
}

inline void compare(Engine& a, Engine& b) {
    CHECK(a.state_hash() == b.state_hash());
    CHECK(a.individuals() == b.individuals());
    CHECK(a.take_events() == b.take_events());
    CHECK(a.take_audio() == b.take_audio());
    CHECK(a.take_transitions() == b.take_transitions());
}

inline Engine reload(Engine& game, const char* name) {
    auto bytes = game.save();
    auto result = Engine::load(bytes, sine());
    if (auto* error = std::get_if<LoadError>(&result)) {
        std::fprintf(stderr, "%s step %d load error %d\n", name,
                     game.fixture_state().clocks.iteration.raw(), static_cast<int>(*error));
        throw std::runtime_error("valid save rejected");
    }
    auto restored = std::get<Engine>(std::move(result));
    CHECK(restored.save() == bytes);
    return restored;
}

inline void boundary(const char* name, Engine a, std::optional<Command> next = {}) {
    std::printf("boundary %s\n", name);
    drain(a);
    auto b = reload(a, name);
    compare(a, b);
    if (next) {
        CHECK(a.apply(*next) == Admission::allowed);
        CHECK(b.apply(*next) == Admission::allowed);
        compare(a, b);
    }
    for (unsigned i = 0; i < 64; ++i) {
        if (auto d = a.pending()) {
            Command answer = Acknowledge{d->id};
            if (d->kind == Decision::Kind::relocation) answer = Relocate{d->id, {8, 6}};
            CHECK(a.apply(answer) == Admission::allowed);
            CHECK(b.apply(answer) == Admission::allowed);
        } else {
            CHECK(a.advance(7) == b.advance(7));
        }
        compare(a, b);
        if (a.over() && !a.pending()) break;
    }
    CHECK(a.save() == b.save());
}
}  // namespace persistence_test
