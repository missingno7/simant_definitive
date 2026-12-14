// Recreate deliberately with test_save_v1 --write in tests/engine.
// Synthetic sine samples keep this fixture independent of game assets.
#include "simant/engine.hpp"
#include "check.hpp"
#include <fstream>
#include <string_view>

using namespace simant;

int main(int argc, char** argv) {
    SineTable sine{};
    for (unsigned i = 0; i < sine.size(); ++i) sine[i] = static_cast<std::int16_t>(i * 512);
    Engine game(GameType::quick, {2, 12345, 305419896}, sine);
    CHECK(game.apply(SetPreset{AllocationKind::caste, 1}) == Admission::allowed);
    CHECK(game.apply(Special{SpecialAction::red_queen_stock}) == Admission::allowed);
    CHECK(game.advance(301) == 33);
    CHECK(game.apply(Dig{{Plane::black_nest, 17, 47}}) == Admission::allowed);
    game.take_events();
    game.take_transitions();
    game.take_audio();
    auto bytes = game.save();
    const auto size = static_cast<std::streamsize>(bytes.size());
    if (argc == 2 && std::string_view(argv[1]) == "--write" && !simant_test::result()) {
        std::ofstream out("save-v1.bin", std::ios::binary);
        out.write(reinterpret_cast<const char*>(bytes.data()), size);
        out.close();
        return out ? 0 : 1;
    }
    std::ifstream in("save-v1.bin", std::ios::binary);
    std::vector<std::byte> frozen(bytes.size());
    CHECK(in.read(reinterpret_cast<char*>(frozen.data()), size) && in.peek() == EOF);
    CHECK(frozen == bytes);
    auto loaded = Engine::load(frozen, sine);
    CHECK(std::holds_alternative<Engine>(loaded) && std::get<Engine>(loaded).state_hash() == game.state_hash());
    return simant_test::result();
}
