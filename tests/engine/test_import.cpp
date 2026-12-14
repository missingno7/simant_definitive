#include "continuation.hpp"
#include "simant/import.hpp"
#include <cstdlib>
#include <filesystem>
#include <fstream>

using namespace simant;
using namespace persistence_test;

namespace {
// Offsets are sums of the preceding SaveRec widths in src/ui/save_load.c.
// Build the byte image independently of the converter.
using Bytes = std::vector<std::byte>;

void put(Bytes& file, std::size_t offset, int number) {
    auto word = static_cast<std::uint16_t>(number);
    file.at(offset) = static_cast<std::byte>(word & 255);
    file.at(offset + 1) = static_cast<std::byte>(word >> 8);
}

Bytes fixture() {
    Bytes file(48386);
    auto slot = [&](std::size_t start, std::size_t size, std::size_t i,
                    int x, int y, int mode, int type, int status) {
        for (auto v : {x, y, mode, type, status}) {
            file.at(start + i) = static_cast<std::byte>(v);
            start += size;
        }
    };
    slot(24576, 1000, 0, 10, 11, 2, 0x13, 30);
    slot(24576, 1000, 1, 10, 11, 2, 0x91, 20);
    slot(24576, 1000, 2, 35, 29, 1, 0x34, 51);
    slot(24576, 1000, 3, 37, 28, 8, 0x55, 11);
    slot(29576, 500, 0, 11, 20, 8, 5, 0);
    slot(32076, 500, 0, 30, 30, 8, 0x83, 0);
    file[34576 + 4 * 32 + 5] = std::byte{91};
    file[45136 + 11 * 16 + 8] = std::byte{7};
    put(file, 45328 + (8 * 12 + 11) * 2, 1234);
    put(file, 45740, 0xbeef);
    put(file, 45742, 0x8675);
    put(file, 45792, 11);
    put(file, 45794, 8);
    put(file, 46486, 65535);
    put(file, 46516, 65535);
    put(file, 47874, 77);
    put(file, 47964, 1);
    put(file, 47972, 1);
    put(file, 48052, -1);
    put(file, 48054, 1);
    put(file, 48056, 71);
    put(file, 48106, 100);
    put(file, 48108, 100);
    put(file, 48132, 3);
    put(file, 48134, 1);
    put(file, 48136, 1);
    put(file, 48138, 2);
    put(file, 48156, 2);
    put(file, 48162, 253);
    put(file, 48164, -1);
    put(file, 48166, 1);
    put(file, 48168, 35);
    put(file, 48170, 29);
    put(file, 48172, 90);
    put(file, 48180, 35);
    put(file, 48182, 29);
    put(file, 48188, 1);
    put(file, 48190, 1);
    put(file, 48210, 16);
    put(file, 48214, 2);
    put(file, 48220, 40);
    put(file, 48292, -2);
    put(file, 48294, -1);
    put(file, 48334, 1);
    put(file, 48338, 64);
    put(file, 48340, 30);
    put(file, 48384, -1); // presentation only
    return file;
}

Engine load(const Bytes& file) {
    auto result = import_dos(file, sine());
    if (auto* error = std::get_if<LoadError>(&result))
        std::fprintf(stderr, "DOS load error %d\n", static_cast<int>(*error));
    return std::get<Engine>(std::move(result));
}

void imports() {
    auto file = fixture();
    auto a = load(file);
    auto b = load(file);
    const auto& g = a.fixture_state();
    CHECK(g.clocks.paused && g.clocks.game_time.raw() == 0x8675beefu);
    CHECK(!g.clocks.iteration && g.clocks.cycle == 71 && g.clocks.yard_cycle == 30);
    CHECK(g.sim.state() && g.runtime.state() && g.yard.seeds[8][11] == 1234);
    CHECK(g.surface.life[10][11] == 0x13 && g.surface.life[35][29] == 255);
    CHECK(g.surface.life[37][28] == 0x55 && g.surface.ants.status[3] == 11);
    CHECK(g.black.nest.life[11][20] == 5 && g.red.nest.life[30][30] == 0x83);
    CHECK(g.yard.red[11][8] == 7 && g.surface.alarm[4][5] == 91);
    CHECK(g.controls.music && !g.controls.effects && g.controls.silly && g.controls.ideal_caste[0] == 77);
    CHECK(g.black.castes[0] == 1 && g.black.castes[1] == 2);
    CHECK(subject(g, 1, 0) == IndividualId{1} && subject(g, 2, 0) == IndividualId{4});
    CHECK(subject(g, 1, 3) == IndividualId{});
    compare(a, b);
    boundary("DOS import", a, Pause{false});
    CHECK(a.apply(Pause{false}) == Admission::allowed);
    auto native = reload(a, "DOS");
    for (int i = 0; i < 320; ++i) {
        CHECK(a.step() == native.step());
        compare(a, native);
    }
    put(file, 48132, 1000);
    put(file, 48134, 500);
    put(file, 48136, 500);
    auto full = load(file);
    CHECK(!full.fixture_state().surface.ants.type[1000]);
    boundary("DOS at capacity", full, Pause{false});

    file = fixture();
    file[27576] = std::byte{}; // lower tombstone overwrites the later ant
    put(file, 48146, 3);
    put(file, 48186, 1);
    put(file, 48200, 0);
    put(file, 48202, 0x90);
    put(file, 48204, 1);
    auto stale = load(file);
    auto& w = stale.fixture_state();
    CHECK(!w.surface.life[10][11] && w.player.move && w.player.command == 3);
    CHECK(stale.step() && !w.player.move);
    put(file, 48054, 3);
    put(file, 48184, 2);
    auto editor = load(file);
    CHECK(!editor.fixture_state().player.move);
    file = fixture();
    put(file, 48316, 1);
    put(file, 48210, 96);
    auto house = load(file);
    const auto& h = house.fixture_state();
    CHECK(h.surface.tileset_id == 1001 && h.surface.barrier == 144);
    CHECK(h.surface.life[34][29] == 254);
    for (int caste : {10, 11, 15}) {
        file = fixture();
        file[27576] = static_cast<std::byte>(8 * caste);
        file[26576] = std::byte{8};
        auto unusual = load(file);
        CHECK(unusual.fixture_state().surface.ants.type[0].raw() == 8 * caste);
    }
}

void refusals() {
    using E = LoadError;
    auto bad = [](std::size_t offset, int n, E reason) {
        auto file = fixture();
        put(file, offset, n);
        CHECK(std::get<E>(import_dos(file, sine())) == reason);
    };
    auto file = fixture();
    file.pop_back();
    CHECK(std::get<E>(import_dos(file, sine())) == E::wrong_size);
    file.resize(48387);
    CHECK(std::get<E>(import_dos(file, sine())) == E::wrong_size);
    for (int mode : {12, 18, 20, 226, 234, 255}) bad(26576, mode, E::invalid_list);
    bad(48132, -1, E::invalid_list);
    bad(48134, 501, E::invalid_list);
    bad(24579, 128, E::invalid_list);
    bad(32576, 64, E::invalid_list);
    bad(48130, 11, E::invalid_actor);
    bad(48292, 1000, E::invalid_actor);
    bad(48274, 2, E::invalid_actor);
    bad(48224, 36, E::invalid_actor);
    bad(48190, 4, E::invalid_order);
    bad(48148, 128, E::invalid_order);
    bad(48146, 5, E::invalid_order);
    bad(48200, 1000, E::invalid_order);
    bad(48338, 65, E::invalid_world);
    bad(48054, 4, E::invalid_world);
    bad(45792, 12, E::invalid_world);
}

// Saves written by the original game. They are game files and stay out of
// the repository: point SIMANT_DOS_SAVES at a directory of .ANT files.
void original_saves() {
    namespace fs = std::filesystem;
    const auto* dir = std::getenv("SIMANT_DOS_SAVES");
    if (!dir) {
        std::puts("SKIP original DOS saves: SIMANT_DOS_SAVES is not set");
        return;
    }
    int count = 0, refused = 0;
    for (const auto& entry : fs::directory_iterator(dir)) {
        if (!entry.is_regular_file()) continue;
        Bytes bytes(static_cast<std::size_t>(entry.file_size()));
        std::ifstream input(entry.path(), std::ios::binary);
        input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        CHECK(input.good());
        // A file is either refused with a typed reason or continues exactly.
        // Saves holding a body outside its map (a queen placed by the hidden
        // key at an out-of-range column) are refused as invalid_list.
        auto imported = import_dos(bytes, sine());
        if (const auto* error = std::get_if<LoadError>(&imported)) {
            std::printf("original save %s refused, error %d\n",
                        entry.path().filename().string().c_str(), static_cast<int>(*error));
            ++refused;
            continue;
        }
        std::printf("original save %s imported\n", entry.path().filename().string().c_str());
        boundary("original DOS save", std::get<Engine>(std::move(imported)), Pause{false});
        ++count;
    }
    std::printf("original saves: %d imported, %d refused\n", count, refused);
    CHECK(count > 0);
}
}  // namespace

int main() try {
    imports();
    refusals();
    original_saves();
    return simant_test::result();
} catch (const std::exception& e) {
    std::fprintf(stderr, "%s\n", e.what());
    return 1;
}
