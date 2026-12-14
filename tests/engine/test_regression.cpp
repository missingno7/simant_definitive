#include "access.hpp"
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
// Columns are after generation, 1, 128, 1024 and 4096 completed steps.
// An earlier game over freezes the terminal state for the remaining columns.
constexpr unsigned checkpoints[] = {0, 1, 128, 1024, 4096};

constexpr std::uint64_t expected[][std::size(checkpoints)] = {
    // Quick
    {0xa25cdb2104838828ull, 0xeeb47cde2c0266c4ull, 0xf6a275836af2aa98ull, 0xe6d489ff373aac5dull, 0x230109cf6e29c22eull},
    {0xb8748fdda1cfc72dull, 0x63d484e9aee0a263ull, 0x02689a51d5273676ull, 0x023d9740105c6601ull, 0xb4c13ffd83c8cb2bull},
    {0xd5b5cd6c7121d34bull, 0xb5103d871691b7e4ull, 0x5eba12b38af4a6b7ull, 0x80f8ba5f5e6f58e3ull, 0xdf4b77080f8c9a53ull},
    {0x312b94d12b5676fbull, 0xe93c85931d1356bbull, 0x9ac63e0f65a5376eull, 0x7898ee413c8faec0ull, 0xaf35d72c4952dc1eull},
    {0xbbb5cb6c0a1694e7ull, 0xb9522f12cb44fe83ull, 0x5ce4c75c2af9dde3ull, 0xdb9e9100167f20b7ull, 0x674daca368d34a0eull},
    {0x9e3f2b3cedbc3bbfull, 0x3967722fb44d092aull, 0xf0c0c73abc602dcbull, 0x6920d841e9a36e33ull, 0xa4980a29d2aafd64ull},
    {0x57cc03ca674cc6b0ull, 0x93ae2d03f0549c38ull, 0xa9d527e93833db54ull, 0xb0d27e06688565cfull, 0xe3ac2dc05ee16f0full},
    {0xa031aa215bbf6e16ull, 0x603839fdf897f6c1ull, 0x583a8f02ec20d0f8ull, 0x2146a1fdf8400436ull, 0x33d1db6d803bacfdull},
    {0xe4e53d2b8cb389d0ull, 0x995c5c52196701b0ull, 0xa43b73aebf4344faull, 0x74e87b8f3d437ac3ull, 0x5d297266529652feull},
    {0x182d95cf537faf95ull, 0xaa4525a75469190full, 0x83d47ccd1869515full, 0x93768346fd32b6d6ull, 0x7ee0f784747c055eull},
    {0x833298115d6b5231ull, 0xa51c6899d01a96c0ull, 0x8a8ec8e53d5a07fbull, 0xe29ba055479ddd7dull, 0x2d7b1a69a830547dull},
    {0x59a1ff289a2219ccull, 0x7fc65016fbc3ed3cull, 0x05ba69b2298c7fe4ull, 0xb8d830d143605b4eull, 0x4a9b42d5f8609b7cull},
    {0xc8b1b7ee6ad5cc37ull, 0x73843e33b956a95dull, 0x1c6ebf18896fe96bull, 0x3fd6dff774012fbbull, 0x1a228582aed84715ull},
    {0x5b74a8d06649b35dull, 0x16409e92634d6754ull, 0xfc52f2f9380f64ecull, 0xd4cfc5e0c4a17512ull, 0xfcc957ddbd00c18bull},
    {0x5fcc84b3b278a6a7ull, 0x41c9ef1d0d141ed9ull, 0xfe14c7f9c37c5601ull, 0xa724ff51166cfb56ull, 0x93d135d699ca4dc2ull},
    {0xa42ea2163a97d6afull, 0x226e374f1254b012ull, 0x584770f2410fc929ull, 0xb29ff9826345c26full, 0xa5230e753befcc31ull},
    {0x3d9890a34c385748ull, 0x248fd71cd0e8094dull, 0xc47a23521b823fb1ull, 0xf753cea1c52cf8c3ull, 0xdb8c1ddbbb21771dull},
    {0x0c2cb8b776a86a4full, 0x3c76a1083a02e838ull, 0xf55e1d123ea17c2eull, 0x9c32ad97bdc638e0ull, 0x83dccb80b7b6a57full},
    {0x0c206308251c9ac1ull, 0x57691745f560e395ull, 0xcda0975aaf766c62ull, 0xb63ee38fa9f3dc64ull, 0x6a74c3d9baa9cc47ull},
    {0x2846b3bc9d8458caull, 0xb92faff0ec872a13ull, 0xa3e4dfcc4f7550b8ull, 0x9dadd46989d8ba60ull, 0x853d6fe4b5c86bd9ull},
    // Full
    {0xc276b935165668dcull, 0xf42d5c0a378c7b4eull, 0x22a940d7bbaa78c2ull, 0xaf00be5d37da56d8ull, 0x8143dd598bc85a86ull},
    {0x5eef69dda60bd280ull, 0xa480830baad8fe0cull, 0x2cbb0e48b246948full, 0x12951367f3839605ull, 0xc135693258c1dba4ull},
    {0x98b3f74968cd4d98ull, 0x014ac9f73e5c61d4ull, 0x21b55997e7a3ae25ull, 0x35f4685a1082b08bull, 0x35f4685a1082b08bull},
    {0x544d32ca80d952a2ull, 0x4ce6457c1f57ed6cull, 0x4378e0bf710487ddull, 0xe6ea19d8a9932372ull, 0x76f35b5f847cfa86ull},
    {0x66b0ded286413e70ull, 0x4c06be58d2d5149cull, 0x1137c584239b1f30ull, 0xab94670bd7ac026bull, 0x56749d19c90d59a9ull},
    {0x833eafe6bfaa6609ull, 0x7560b00867ba1f7cull, 0x6ec1a0af61801895ull, 0xa8e0ec8ad351150cull, 0x3f854feef48d0fefull},
    {0x04136cd3b6b1bfc4ull, 0xec58c587c466ca7bull, 0xe13823c63cfe23acull, 0x1d3b323d36b49de1ull, 0x9b56ae6a0500b859ull},
    {0x40093dc34370952aull, 0xd89514d9bb4b64f0ull, 0x261eaf12ed01c4f9ull, 0xd98c890791e7e861ull, 0x95863b096d69dc24ull},
    {0xc4e9f3d10c02fdfaull, 0x42ef5ad7f112f511ull, 0xec1be9a818ba690full, 0x7c1aa3da424ca491ull, 0x257ae0107fe1276cull},
    {0xa690148e3451f04bull, 0xe5d1f24e8fd82ec5ull, 0x36fe9526d0d9403eull, 0xe4e705a794235505ull, 0x44075e0738969196ull},
    {0xf9a540ffe1652281ull, 0xf343f760d77fdd57ull, 0x2f6dce1452d3522dull, 0xcd44e1ec2e4fc250ull, 0xcd44e1ec2e4fc250ull},
    {0x0f752c9f6294783bull, 0x01d902486d602d0bull, 0xf0daecd7ac2fbcb4ull, 0xdddcfe274cebc8d8ull, 0xd27a37717a560615ull},
    {0xc66395ce2291399aull, 0x87be00387523effeull, 0x595918c8606b7ddcull, 0xea9e458eb9a35bd7ull, 0xea9e458eb9a35bd7ull},
    {0x0d93b6cf0f793d67ull, 0x3820d5fcb8fca99eull, 0x6b844fa3ca8424f2ull, 0x2877ee7eb231858dull, 0xae80eb205a87511bull},
    {0x827962939afff5e2ull, 0x3a2da8a95dc92ad6ull, 0xd2afd626497baf65ull, 0x665338f173b776efull, 0xc342fcdbd50b8e0full},
    {0xf6cdc5589eea8253ull, 0xa0f79d9ad149494dull, 0x640a69ab0d9b8479ull, 0xe210b7928694d505ull, 0x31236c2df2c78cd3ull},
    {0x34c01de2908bac32ull, 0xab1f880e3ba0a15dull, 0x5fdb6e6d85a15b4eull, 0xd27a4db660eb84fbull, 0x04ad39bbecfe7d28ull},
    {0x64261d76dde457c3ull, 0x0411eb5c6d6b874bull, 0x49e7803932a46a8cull, 0x6fe2ca68081f0af8ull, 0xa8d241adb25c000aull},
    {0x9b655120792d1eafull, 0x3861323612afac83ull, 0x414173b44422b96bull, 0x9869acb9b00701f4ull, 0xd036519390cd72d9ull},
    {0x40a162df9aac6192ull, 0x3c32ce7aa5e65e3full, 0x2344d3308871c4bdull, 0xa244fd3279ebf5c9ull, 0x97a016a54625eecaull},
};

void replay(i16 type, unsigned index, const std::uint64_t (&hashes)[std::size(checkpoints)],
            const SineTable& sine) {
    const auto seed = u32::wrap(2654435761u * index);
    Engine engine(static_cast<GameType>(type.raw()), {seed.raw(), u16(seed).raw(), seed.raw()}, sine);
    auto& g = EngineTestAccess::state(engine);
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
