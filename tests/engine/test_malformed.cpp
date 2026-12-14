#include "continuation.hpp"
#include <algorithm>
#include <span>

using namespace simant;
using namespace persistence_test;

namespace {
void reject(std::span<const std::byte> bytes, LoadError expected) {
    auto result = Engine::load(bytes, sine());
    CHECK(std::get_if<LoadError>(&result) && std::get<LoadError>(result) == expected);
}

void malformed() {
    Engine e(GameType::quick, {2, 12345, 305419896}, sine());
    bool refused = false;
    try { e.save(); }
    catch (const std::logic_error&) { refused = true; }
    CHECK(refused);
    drain(e);
    auto bytes = e.save();
    auto other = sine();
    ++other[0];
    CHECK(std::get<LoadError>(Engine::load(bytes, other)) == LoadError::different_content);
    for (std::size_t n = 0; n < bytes.size(); ++n)
        reject(std::span(bytes).first(n), LoadError::wrong_size);
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        bytes[i] ^= std::byte{0x81};
        auto error = LoadError::bad_checksum;
        if (i < 4) error = LoadError::bad_magic;
        else if (i < 6) error = LoadError::unsupported_version;
        else if (i < 10) error = LoadError::wrong_size;
        else if (i < 18) error = LoadError::different_content;
        reject(bytes, error);
        bytes[i] ^= std::byte{0x81};
    }
    std::printf("%zu bytes, %zu truncations, %zu mutations\n", bytes.size(), bytes.size(), bytes.size());
    // Last four bytes of an idle v1 save are has-pending, action, navigation.
    // Recompute the digest so corrupt discriminators reach the bounded reader.
    auto invalid_presence = [&](std::byte presence, LoadError expected) {
        auto malformed = bytes;
        malformed[malformed.size() - 4] = presence;
        std::uint64_t digest = 14695981039346656037ull;
        for (auto v : std::span(malformed).subspan(26))
            digest = (digest ^ std::to_integer<unsigned>(v)) * 1099511628211ull;
        for (unsigned i = 0; i < 8; ++i, digest >>= 8) malformed[18 + i] = static_cast<std::byte>(digest & 255);
        reject(malformed, expected);
    };
    invalid_presence(std::byte{2}, LoadError::invalid_encoding);
    invalid_presence(std::byte{1}, LoadError::wrong_size);
    bytes.push_back(std::byte{});
    reject(bytes, LoadError::wrong_size);

    // Checksum-correct encodings exercise the reader and semantic checks independently.
    int count = 0;
    auto bad = [&](LoadError expected, auto change) {
        auto copy = e;
        change(copy.fixture_state());
        reject(copy.save(), expected);
        ++count;
    };
    using E = LoadError;
    bad(E::invalid_list, [](auto& g) { g.surface.ants.end = 1001; });
    bad(E::invalid_list, [](auto& g) { g.red.nest.ants.end = -1; });
    bad(E::invalid_list, [](auto& g) { g.black.nest.ants.x[500] = 64; });
    bad(E::invalid_list, [](auto& g) { g.red.nest.ants.mode[0] = 20; });
    bad(E::invalid_list, [](auto& g) {
        auto& a = g.surface.ants;
        a.x[0] = a.y[0] = 0;
        a.type[0] = 0x68;
        a.mode[0] = 9;
    });
    bad(E::invalid_world, [](auto& g) { g.controls.global_key = 141; });
    bad(E::invalid_world, [](auto& g) { g.controls.experiment_repeat = 2; });
    bad(E::invalid_world, [](auto& g) { g.type = 4; });
    bad(E::invalid_world, [](auto& g) { g.surface.rain_y[98] = 64; });
    bad(E::invalid_world, [](auto& g) { g.yard.patch[0] = 12; });
    bad(E::invalid_world, [](auto& g) { g.history.start = 64; });
    bad(E::invalid_world, [](auto& g) { g.black.nest.holes[5] = 128; });
    bad(E::invalid_world, [](auto& g) { g.red.strategy = 6; });
    bad(E::invalid_world, [](auto& g) { g.controls.caste.preset = 4; });
    bad(E::invalid_world, [](auto& g) { g.exercise.action = static_cast<LessonGoal>(255); });
    bad(E::invalid_actor, [](auto& g) { g.creatures.pillar_direction = 4; });
    bad(E::invalid_actor, [](auto& g) { g.creatures.lions.end = 11; });
    bad(E::invalid_actor, [](auto& g) { g.creatures.spider.target = 1000; });
    bad(E::invalid_actor, [](auto& g) { g.creatures.spider.reverse = 2; });
    bad(E::invalid_actor, [](auto& g) { g.creatures.spider.user_x = 128; });
    bad(E::invalid_actor, [](auto& g) { g.yard.node_number = 37; });
    bad(E::invalid_actor, [](auto& g) { g.yard.node_count = 100; });
    bad(E::invalid_order, [](auto& g) { g.player.move = 1; g.player.command = 3; g.player.target_index = -1; });
    bad(E::invalid_order, [](auto& g) { g.player.mode = 2; });
    bad(E::invalid_order, [](auto& g) { g.player.type = 256; });
    bad(E::invalid_order, [](auto& g) { g.player.food_kind = 4; });
    bad(E::invalid_order, [](auto& g) { g.player.direction = 8; });
    bad(E::invalid_order, [](auto& g) { g.player.command = 5; });
    bad(E::invalid_order, [](auto& g) { g.player.target_plane = 2; g.player.target_index = 500; });
    bad(E::invalid_identity, [](auto& g) { g.identities.rows[identity::spider][0].body.cell.x = 1; });
    bad(E::invalid_identity, [](auto& g) { g.identities.next = 1; });
    bad(E::invalid_identity, [](auto& g) { g.identities.rows[0].resize(2); });
    bad(E::invalid_identity, [](auto& g) { g.identities.rows[0][0].body.id = subject(g, 9); });
    bad(E::invalid_identity, [](auto& g) { g.identities.rows[0][0].body.direction = static_cast<Heading>(8); });
    bad(E::invalid_identity, [](auto& g) { g.identities.rows[0][0].body.carrier = subject(g, 9); });
    bad(E::invalid_decision, [](auto& g) { g.pending.emplace(); });
    bad(E::invalid_decision, [](auto& g) {
        g.over = 1;
        g.pending = Pending{{Decision::Kind::result, ++g.decisions, {}, patch_at(g), {}, Side::red}};
        g.pending->slot = 1;
    });
    bad(E::invalid_decision, [](auto& g) {
        g.over = 1;
        g.pending = Pending{{Decision::Kind::result, ++g.decisions, {}, patch_at(g), {}, Side::red}};
        g.pending->decision.subject = static_cast<IndividualId>(g.identities.next);
    });
    bad(E::invalid_decision, [](auto& g) {
        g.type = 2;
        g.yard.black_colonies = 2;
        g.yard.black[g.yard.patch[0]][g.yard.patch[1]] = 0;
        g.pending = Pending{{Decision::Kind::relocation, ++g.decisions, {}, patch_at(g), DeathCause::antlion},
                            Pending::Resume::lion};
        g.pending->slot = 10;
    });
    std::printf("%d semantic rejections\n", count);
}
}  // namespace

int main() {
    Engine game(GameType::quick, {2, 12345, 305419896}, sine());
    for (auto action : {SpecialAction::black_queen_stock, SpecialAction::red_queen_stock})
        for (int i = 0; i < 3277; ++i) CHECK(game.apply(Special{action}) == Admission::allowed);
    CHECK(game.state().black.stored_queens == -32766 && game.state().red.stored_queens == -32766);
    drain(game);
    auto loaded = Engine::load(game.save(), sine());
    CHECK(std::holds_alternative<Engine>(loaded) && std::get<Engine>(loaded).save() == game.save());
    // FinishBirth adjusts the last census even if no corresponding
    // young queen was counted. Preserve the signed words between counts.
    auto& colony = game.fixture_state().black;
    colony.castes[4] = -1;
    colony.adults = 2002;
    colony.castes[1] = 2002;
    auto restored = reload(game, "lagging census");
    CHECK(restored.fixture_state().black.castes == colony.castes);
    CHECK(restored.fixture_state().black.adults == colony.adults);
    malformed();
    return simant_test::result();
}
