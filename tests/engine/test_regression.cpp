#include "simant/engine.hpp"
#include "simant/step.hpp"
#include <cstdio>
#include <cstdlib>
#include <iterator>

#include "check.hpp"
#include "script.hpp"

using namespace simant;

namespace {
// Product Engine::state_hash() at 9c7f244, after causal verification of the
// rules, rehashed without the 23 constant rule flags in the same build.
// Terminal checkpoints also include the pending result. The retained hash
// matched all 200 pre-decision checkpoints in the same build.
// Removing unused display and layout fields was checked by hashing both
// the filtered old walk and the new walk in one build at all 200 points.
// The same dual walk checked both digest and native payload at all 200
// points before dropping display, migration and diagnostic state (D23).
// Columns are after generation, 1, 128, 1024 and 4096 completed steps.
// An earlier game over freezes the terminal state for the remaining columns.
constexpr unsigned checkpoints[] = {0, 1, 128, 1024, 4096};

constexpr std::uint64_t expected[][std::size(checkpoints)] = {
    // Quick
    {0xfacbf836a5317743ull, 0x30ca1fde00cc8670ull, 0x97ecf206252fdb62ull, 0xde8ea0f3ff0a7f39ull, 0x1b7c62f21985e676ull},
    {0xdf79e3613f4f887eull, 0x13e690379acf9203ull, 0x38dfaf0cccc108e0ull, 0x6cbd3d339aa3815dull, 0xed8e39e6dc06d007ull},
    {0x28dd605b61714c80ull, 0xba7786a5367233eaull, 0xa8767534df8c411bull, 0x3e1120c8a5632ae7ull, 0xf3eabb8e248fcb5dull},
    {0x08783859cac04562ull, 0x236dcf85ebbe8077ull, 0xeae53f700c6482f8ull, 0x5db47bd9703ed05cull, 0x31698af20a1c3424ull},
    {0x6774b99550e2bb96ull, 0xb0bb1ed8ccb83855ull, 0x7e1576a15c96681dull, 0xc12836240e15b137ull, 0x860513af8376c624ull},
    {0x942d5692827126f0ull, 0x682438c4cbcdfceeull, 0x32295e5d714fb753ull, 0x470d0432e4875169ull, 0x8f7a132e6500cdb2ull},
    {0xc41d1f49775478f1ull, 0x056c2b360d2a923aull, 0x4477684b51fbf862ull, 0x1fd133651d57482full, 0xecaaccc77ba68491ull},
    {0x80f365e66d5a3c37ull, 0x72b75e4517e8b1a9ull, 0xfb12eb24f9cfff9cull, 0xcebc7642ed82f98cull, 0x66b0d4a794462793ull},
    {0xfab3a66f5729fb0bull, 0xd9abad0784339732ull, 0xd0fca55d9da6c042ull, 0xd940755174d7113dull, 0x675e07ede7ea4b12ull},
    {0xf674cbd100f68b7cull, 0xd5ae6056c27c2025ull, 0x10dc56dca298340full, 0x3898833fd4c1dbeeull, 0x3c4231cbf6d7b7c4ull},
    {0xc24b8aa808c2a1e2ull, 0xd0e23ebf042f807aull, 0xa9f2e13af9d3541bull, 0x7cce5af05988b757ull, 0x5fe539bdd584cc23ull},
    {0xcc792327885cceb9ull, 0x2012638745ec112cull, 0x5eb0c7c9974cfda6ull, 0x3bf8fb16a2a0624aull, 0x286160fe0a726a6cull},
    {0x712d54a928409870ull, 0x2c8f3c48008d873bull, 0x883120327234f38full, 0x4afa7d6787d9d393ull, 0x86a2097c35d4884dull},
    {0x4c7c2d46afe680beull, 0x61f21f73e14b19ecull, 0x353ee87afabdf4d8ull, 0x16cb30515aabf1eaull, 0x80573978ea6d4d91ull},
    {0x1883a1ad7c641bc4ull, 0xff2214ca7d82cd4dull, 0x72acfa87f800d4c9ull, 0xb52e8b503baddd44ull, 0xe8b5d51d76e97132ull},
    {0x3db4368d75f9e2d6ull, 0x7c589587c5bde7d4ull, 0xecd344069e119a63ull, 0x1f14049e14ab1e1dull, 0x5a2aded808158dc7ull},
    {0xafafb62f09e07f87ull, 0xaae873d4d08f5a97ull, 0x28841d4fdfc38831ull, 0x5b488f6590127511ull, 0xbabfabd5f28382b3ull},
    {0x4822277beaa352e4ull, 0x6d75bf1904eedd42ull, 0x6bebf6c9504608baull, 0x216dd46b9f510d22ull, 0x9b4f0af158246d3full},
    {0xa42ef1025a189250ull, 0x3aa31e75ca86cc05ull, 0x7789bca7520ebd84ull, 0xec9e75863b505c16ull, 0x18b561ababc2d47full},
    {0x49bfe66304a3dfa7ull, 0x032f8c8286faf021ull, 0x5bef934c99b1f3deull, 0x951052bc9a52d476ull, 0x47cfe8d52dd5fa2full},
    // Full
    {0x8cd4278004f37863ull, 0x0a743968d7304556ull, 0x63542c629ea12f4aull, 0x5f03846cd04e244aull, 0x5dc9a3575e5a99e4ull},
    {0x9bc4565a10099b27ull, 0x022db58b3686ab64ull, 0xb71775e34af30139ull, 0xd7b6936b1bbacfc9ull, 0x4275436857d3bd3cull},
    {0xfe48c9f7c42928c3ull, 0xb885b357296b33a2ull, 0x01f839fad0adcf03ull, 0x4227965d522ea879ull, 0x4227965d522ea879ull},
    {0x78845388aec95b21ull, 0x6f534d0765ff03fcull, 0xc8ea884c98639c61ull, 0xf7af9456648e7f16ull, 0x89ed03dd666821b8ull},
    {0x7cafb3a4ed637babull, 0x4dec9154202d4c14ull, 0x0a9a1fe25c7d44b6ull, 0xf122a20593f75111ull, 0xeb455469d8243243ull},
    {0x53da31979b12e898ull, 0xb4f1cd278545fdbeull, 0x406eaa7c6754fd25ull, 0xbc991f0ded58c94cull, 0x00502d67f135446bull},
    {0xbe35985d37128353ull, 0x2016df02a686b541ull, 0x800f9b99f7e58856ull, 0x70f6ea42b48e87b9ull, 0xdfdc3c351544c09dull},
    {0x93e2467248461577ull, 0x820fe397c036c0daull, 0x7d81f2c3d3ce6c87ull, 0x4fe14a8283f53329ull, 0xf755e296e0a009c6ull},
    {0xcca878bf63402ba5ull, 0x99a8a0e3b5e73ce5ull, 0xf30755179b40a6d9ull, 0x013659e236a3b295ull, 0xede7295633f0c780ull},
    {0x8c1c89452d1ee08aull, 0xee3bcbe5cf841e97ull, 0x5d938cfac05daf10ull, 0x8c523a6c316f7669ull, 0xbe9563dbf5244d6cull},
    {0xafa24694fe48328aull, 0x0205cbe30f0464f7ull, 0x2217fb0c8858e347ull, 0xe7037414f4cc0f30ull, 0xe7037414f4cc0f30ull},
    {0x50650231e70632aeull, 0xfce5e5b8935ed46dull, 0xf9942ef6f022888cull, 0x577f3902d1634dc8ull, 0x46f32f3e2d7a296dull},
    {0x510cd3e812234877ull, 0xe2b820a6f139127aull, 0xf4a5525d3b4f5142ull, 0x8cb2ac212c2a53e9ull, 0x8cb2ac212c2a53e9ull},
    {0x03f37545dfeeca64ull, 0x84de62fa273f585cull, 0xaff28fd4e243a4fcull, 0x01f795fb29f07e95ull, 0xbb8e6158d987f739ull},
    {0x9d4c755af9c61fb1ull, 0x0b988d4500e61706ull, 0x06a3dc3f96b99edbull, 0x243edee81011b599ull, 0x732312b322650269ull},
    {0x8ef0769b7b27ce64ull, 0x559e350c6d929177ull, 0x5b97987968c56fafull, 0xec523da352f13a61ull, 0xc94f93676772d8e9ull},
    {0x4365535ee091ee15ull, 0x135d1f1b768d627dull, 0x4b0bb6fa0031cb74ull, 0xd6b609d01c5c17a5ull, 0x91a9ba360e37564eull},
    {0xb1b5c307e04c8a34ull, 0x0ec2f4943b9cce15ull, 0xe1df86dfebd87558ull, 0x5ecadab740bed772ull, 0xb355844d9f35a73eull},
    {0xfcef445e9cd4800eull, 0xf7d5daad2a823bbdull, 0x306ae878e2142b79ull, 0x281d32422283948eull, 0x860cff0536f29f05ull},
    {0xa60bab1c6f614c13ull, 0xf884066dec5e9c25ull, 0x969c8723b69424ffull, 0xbbf4cf6c7371e28full, 0x53be16769760369aull},
};

void replay(i16 type, unsigned index, const std::uint64_t (&hashes)[std::size(checkpoints)],
            const SineTable& sine) {
    const auto seed = u32::wrap(2654435761u * index);
    Engine engine(static_cast<GameType>(type.raw()), {seed.raw(), u16(seed).raw(), seed.raw()}, sine);
    auto& g = engine.fixture_state();
    unsigned n = 0;
    for (std::size_t column = 0; column < std::size(checkpoints); ++column) {
        const auto target = checkpoints[column];
        while (n < target && !g.over) {
            play(g, n);
            if (!engine.step()) throw Fault("unexpected idle regression step");
            ++n;
            g.audio.clear();
            engine.take_transitions();
        }
        const auto actual = engine.state_hash();
        auto checkpoint = engine;
        checkpoint.take_events();
        checkpoint.take_audio();
        checkpoint.take_transitions();
        auto loaded = Engine::load(checkpoint.save(), sine);
        if (const auto* error = std::get_if<LoadError>(&loaded)) {
            std::fprintf(stderr, "mode %d seed %u step %u load error %d\n",
                         type.raw(), seed.raw(), n, static_cast<int>(*error));
            CHECK(false);
        } else {
            CHECK(std::get<Engine>(loaded).state_hash() == actual);
            CHECK(std::get<Engine>(loaded).individuals() == engine.individuals());
        }
        if (actual != hashes[column]) {
            std::fprintf(stderr, "%s seed %u step %u expected %016llx got %016llx\n",
                         type == game_type::quick ? "Quick" : "Full", seed.raw(), n, hashes[column], actual);
            CHECK(actual == hashes[column]);
        }
    }
}
}  // namespace

int main() {
    const auto* assets = std::getenv("SIMANT_ASSETS");
    if (!assets) {
        std::fputs("Set SIMANT_ASSETS for regression\n", stderr);
        return 77;
    }
    const auto sine = read_sine(assets);
    static_assert(std::size(expected) == 40);
    unsigned row = 0;
    for (auto type : {game_type::quick, game_type::full})
        for (unsigned i = 1; i <= 20; ++i)
            replay(type, i, expected[row++], sine);
    return simant_test::result();
}
